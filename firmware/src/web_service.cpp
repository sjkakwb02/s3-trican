#include "web_service.hpp"
#include "board.hpp"
#include "cJSON.h"
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "mbedtls/sha256.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace trican {
namespace {
CanService *can = nullptr;
Credentials secrets{};
uint32_t boot_id;
esp_timer_handle_t reboot_timer;
struct JsonDelete {
    void operator()(cJSON *object) const { cJSON_Delete(object); }
};
using Json = std::unique_ptr<cJSON, JsonDelete>;

esp_err_t reply(httpd_req_t *request, cJSON *object) {
    if (!object)
        return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    char *text = cJSON_PrintUnformatted(object);
    if (!text)
        return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    httpd_resp_set_type(request, "application/json");
    httpd_resp_set_hdr(request, "Cache-Control", "no-store");
    httpd_resp_set_hdr(request, "X-Content-Type-Options", "nosniff");
    const esp_err_t result = httpd_resp_sendstr(request, text);
    cJSON_free(text);
    return result;
}
esp_err_t error(httpd_req_t *request, const char *status, const char *message) {
    httpd_resp_set_status(request, status);
    Json root(cJSON_CreateObject());
    if (root)
        cJSON_AddStringToObject(root.get(), "error", message);
    return reply(request, root.get());
}
bool authorized(httpd_req_t *request) {
    char actual[64]{};
    char expected[64]{};
    std::snprintf(expected, sizeof(expected), "Bearer %s", secrets.token);
    if (httpd_req_get_hdr_value_str(request, "Authorization", actual, sizeof(actual)) != ESP_OK)
        return false;
    unsigned difference = 0;
    for (size_t i = 0; i < sizeof(actual); ++i)
        difference |= actual[i] ^ expected[i];
    return difference == 0;
}
void add_u64(cJSON *object, const char *name, uint64_t value) {
    char text[24];
    std::snprintf(text, sizeof(text), "%llu", static_cast<unsigned long long>(value));
    cJSON_AddStringToObject(object, name, text);
}
cJSON *config_json(const Snapshot &snapshot) {
    cJSON *channels = cJSON_CreateArray();
    if (!channels)
        return nullptr;
    for (unsigned bus = 0; bus < channel_count; ++bus) {
        cJSON *item = cJSON_CreateObject();
        if (!item) {
            cJSON_Delete(channels);
            return nullptr;
        }
        cJSON_AddNumberToObject(item, "bus", bus);
        cJSON_AddBoolToObject(item, "enabled", snapshot.config[bus].enabled);
        cJSON_AddNumberToObject(item, "bitrate", snapshot.config[bus].bitrate);
        cJSON_AddBoolToObject(item, "active", snapshot.channels[bus].active);
        cJSON_AddStringToObject(item, "mode", "listen_only");
        add_u64(item, "received", snapshot.channels[bus].received);
        cJSON_AddNumberToObject(item, "rx_overruns", snapshot.channels[bus].rx_overruns);
        cJSON_AddNumberToObject(item, "io_errors", snapshot.channels[bus].io_errors);
        cJSON_AddNumberToObject(item, "invalid_frames", snapshot.channels[bus].invalid_frames);
        cJSON_AddNumberToObject(item, "controller_errors",
                                snapshot.channels[bus].controller_errors);
        cJSON_AddNumberToObject(item, "last_error", snapshot.channels[bus].last_error);
        cJSON_AddItemToArray(channels, item);
    }
    return channels;
}
esp_err_t status(httpd_req_t *request) {
    if (!authorized(request))
        return error(request, "401 Unauthorized", "Invalid API token");
    Snapshot snapshot;
    can->snapshot(snapshot);
    Json root(cJSON_CreateObject());
    if (root) {
        cJSON_AddNumberToObject(root.get(), "api_version", 1);
        cJSON_AddStringToObject(root.get(), "board", board::model);
        cJSON_AddStringToObject(root.get(), "version", esp_app_get_description()->version);
        cJSON_AddNumberToObject(root.get(), "boot_id", boot_id);
        cJSON_AddBoolToObject(root.get(), "tx_supported", false);
        cJSON_AddBoolToObject(root.get(), "tx_blocked", true);
        const auto parking = can->parking_snapshot();
        cJSON *guard = cJSON_AddObjectToObject(root.get(), "parking_guard");
        if (!guard)
            return error(request, "500 Internal Server Error", "Out of memory");
        cJSON_AddStringToObject(guard, "profile", parking_profile);
        cJSON_AddNumberToObject(guard, "source_bus", parking.source_bus);
        cJSON_AddNumberToObject(guard, "raw_state", parking.raw_state);
        cJSON_AddBoolToObject(guard, "fresh", parking.fresh);
        cJSON_AddBoolToObject(guard, "pause_requested", parking.pause_requested);
        cJSON_AddBoolToObject(guard, "mapping_validated", parking.mapping_validated);
        cJSON_AddBoolToObject(guard, "checksum_verified", parking.checksum_verified);
        cJSON_AddStringToObject(guard, "reason", parking_reason_name(parking.reason));
        cJSON_AddNumberToObject(guard, "age_ms", parking.age_ms);
        add_u64(guard, "observations", parking.observations);
        add_u64(guard, "rejected", parking.rejected);
        add_u64(guard, "duplicate_counters", parking.duplicate_counters);
        cJSON_AddBoolToObject(root.get(), "paused", snapshot.paused);
        cJSON_AddNumberToObject(root.get(), "uptime_ms", esp_timer_get_time() / 1000);
        cJSON_AddNumberToObject(root.get(), "free_heap", esp_get_free_heap_size());
        add_u64(root.get(), "newest_sequence", snapshot.newest_sequence);
        add_u64(root.get(), "ring_overwritten", snapshot.overwritten);
        cJSON *channels = config_json(snapshot);
        if (!channels)
            return error(request, "500 Internal Server Error", "Out of memory");
        cJSON_AddItemToObject(root.get(), "channels", channels);
    }
    return reply(request, root.get());
}
esp_err_t receive_body(httpd_req_t *request, char *buffer, size_t capacity) {
    if (request->content_len == 0 || request->content_len >= capacity)
        return ESP_ERR_INVALID_SIZE;
    size_t received = 0;
    unsigned timeouts = 0;
    while (received < request->content_len) {
        const int count =
            httpd_req_recv(request, buffer + received, request->content_len - received);
        if (count == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 3)
            continue;
        if (count <= 0)
            return ESP_FAIL;
        received += count;
    }
    if (std::memchr(buffer, 0, received))
        return ESP_ERR_INVALID_ARG;
    buffer[received] = 0;
    return ESP_OK;
}
esp_err_t configure(httpd_req_t *request) {
    if (!authorized(request))
        return error(request, "401 Unauthorized", "Invalid API token");
    char body[1024];
    if (receive_body(request, body, sizeof(body)) != ESP_OK)
        return error(request, "400 Bad Request", "Invalid or incomplete body (maximum 1023 bytes)");
    Json root(cJSON_ParseWithOpts(body, nullptr, true));
    if (!root || !cJSON_IsObject(root.get()) || cJSON_GetArraySize(root.get()) != 1)
        return error(request, "400 Bad Request", "Expected only the channels property");
    cJSON *array = cJSON_GetObjectItemCaseSensitive(root.get(), "channels");
    if (!cJSON_IsArray(array) || cJSON_GetArraySize(array) != 3)
        return error(request, "400 Bad Request", "Exactly three channels are required");
    Config config{};
    bool seen[3]{};
    cJSON *item;
    cJSON_ArrayForEach(item, array) {
        cJSON *bus = cJSON_GetObjectItemCaseSensitive(item, "bus");
        cJSON *enabled = cJSON_GetObjectItemCaseSensitive(item, "enabled");
        cJSON *rate = cJSON_GetObjectItemCaseSensitive(item, "bitrate");
        if (!cJSON_IsObject(item) || cJSON_GetArraySize(item) != 3 || !cJSON_IsNumber(bus) ||
            bus->valuedouble < 0 || bus->valuedouble > 2 || bus->valuedouble != bus->valueint ||
            !cJSON_IsBool(enabled) || !cJSON_IsNumber(rate) ||
            rate->valuedouble != rate->valueint || !valid_bitrate(rate->valueint) ||
            seen[bus->valueint])
            return error(request, "400 Bad Request",
                         "Invalid channel, duplicate bus or unsupported bitrate");
        const unsigned index = bus->valueint;
        seen[index] = true;
        config[index] = {cJSON_IsTrue(enabled) != 0, static_cast<uint32_t>(rate->valueint)};
    }
    // Persist intent first. Fail without changing active channels on NVS errors.
    if (save_config(config) != ESP_OK)
        return error(request, "500 Internal Server Error", "Could not persist configuration");
    can->apply(config);
    return status(request); // active/last_error expose per-controller initialization results.
}
esp_err_t configure_parking(httpd_req_t *request) {
    if (!authorized(request))
        return error(request, "401 Unauthorized", "Invalid API token");
    char body[128];
    if (receive_body(request, body, sizeof(body)) != ESP_OK)
        return error(request, "400 Bad Request", "Invalid parking profile body");
    Json root(cJSON_ParseWithOpts(body, nullptr, true));
    cJSON *bus = cJSON_GetObjectItemCaseSensitive(root.get(), "source_bus");
    if (!cJSON_IsObject(root.get()) || cJSON_GetArraySize(root.get()) != 1 ||
        !cJSON_IsNumber(bus) || bus->valuedouble != bus->valueint || bus->valuedouble < -1 ||
        bus->valuedouble > 2)
        return error(request, "400 Bad Request", "Expected source_bus: -1, 0, 1 or 2");
    if (save_parking_source(bus->valueint) != ESP_OK)
        return error(request, "500 Internal Server Error", "Could not persist parking source");
    can->configure_parking_guard(bus->valueint);
    return status(request);
}
esp_err_t frames(httpd_req_t *request) {
    if (!authorized(request))
        return error(request, "401 Unauthorized", "Invalid API token");
    char query[80]{}, cursor[24]{"0"};
    if (httpd_req_get_url_query_len(request) >= sizeof(query))
        return error(request, "400 Bad Request", "Query too long");
    if (httpd_req_get_url_query_str(request, query, sizeof(query)) == ESP_OK &&
        httpd_query_key_value(query, "after", cursor, sizeof(cursor)) != ESP_OK)
        return error(request, "400 Bad Request", "Expected after cursor");
    if (!cursor[0] || std::strspn(cursor, "0123456789") != std::strlen(cursor))
        return error(request, "400 Bad Request", "Invalid cursor");
    errno = 0;
    const uint64_t after = std::strtoull(cursor, nullptr, 10);
    if (errno == ERANGE)
        return error(request, "400 Bad Request", "Cursor overflow");
    auto buffer = std::unique_ptr<Frame[]>(new (std::nothrow) Frame[64]);
    if (!buffer)
        return error(request, "500 Internal Server Error", "Out of memory");
    uint64_t missed;
    const unsigned count = can->frames(after, buffer.get(), 64, missed);
    Json root(cJSON_CreateObject());
    cJSON *array = cJSON_CreateArray();
    if (!root || !array) {
        cJSON_Delete(array);
        return error(request, "500 Internal Server Error", "Out of memory");
    }
    cJSON_AddItemToObject(root.get(), "frames", array);
    cJSON_AddNumberToObject(root.get(), "boot_id", boot_id);
    add_u64(root.get(), "missed", missed);
    add_u64(root.get(), "next_after", count ? buffer[count - 1].sequence : after);
    for (unsigned i = 0; i < count; ++i) {
        const Frame &frame = buffer[i];
        cJSON *item = cJSON_CreateObject();
        if (!item)
            return error(request, "500 Internal Server Error", "Out of memory");
        cJSON_AddItemToArray(array, item);
        add_u64(item, "sequence", frame.sequence);
        add_u64(item, "timestamp_us", frame.timestamp_us);
        cJSON_AddNumberToObject(item, "bus", frame.bus);
        cJSON_AddNumberToObject(item, "id", frame.id);
        cJSON_AddBoolToObject(item, "extended", frame.extended);
        cJSON_AddBoolToObject(item, "remote", frame.remote);
        cJSON_AddNumberToObject(item, "dlc", frame.length);
        char hex[17]{};
        if (!frame.remote)
            for (unsigned j = 0; j < frame.length; ++j)
                std::snprintf(hex + j * 2, 3, "%02X", frame.data[j]);
        cJSON_AddStringToObject(item, "data", hex);
    }
    return reply(request, root.get());
}
bool decode_hash(const char *text, uint8_t *hash) {
    if (std::strlen(text) != 64)
        return false;
    for (unsigned i = 0; i < 32; ++i) {
        unsigned value = 0;
        for (unsigned j = 0; j < 2; ++j) {
            const char c = text[i * 2 + j];
            const int digit = c >= '0' && c <= '9'   ? c - '0'
                              : c >= 'a' && c <= 'f' ? c - 'a' + 10
                              : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                                     : -1;
            if (digit < 0)
                return false;
            value = (value << 4) | digit;
        }
        hash[i] = value;
    }
    return true;
}
esp_err_t update(httpd_req_t *request) {
    if (!authorized(request))
        return error(request, "401 Unauthorized", "Invalid API token");
    char board_header[48]{}, sha_header[65]{};
    uint8_t expected[32]{};
    if (httpd_req_get_hdr_value_str(request, "X-Board-Model", board_header, sizeof(board_header)) !=
            ESP_OK ||
        std::strcmp(board_header, board::model) != 0 ||
        httpd_req_get_hdr_value_str(request, "X-Firmware-SHA256", sha_header, sizeof(sha_header)) !=
            ESP_OK ||
        !decode_hash(sha_header, expected))
        return error(request, "400 Bad Request", "Valid board and SHA256 headers required");
    const esp_partition_t *partition = esp_ota_get_next_update_partition(nullptr);
    if (!partition || request->content_len < 1024 || request->content_len > partition->size)
        return error(request, "400 Bad Request", "Image does not fit OTA slot");
    esp_ota_handle_t handle = 0;
    can->pause(true);
    esp_err_t result = esp_ota_begin(partition, request->content_len, &handle);
    bool open = result == ESP_OK;
    mbedtls_sha256_context hash;
    mbedtls_sha256_init(&hash);
    if (result == ESP_OK && mbedtls_sha256_starts(&hash, 0) != 0)
        result = ESP_FAIL;
    uint8_t chunk[2048];
    size_t remaining = request->content_len;
    const int64_t deadline = esp_timer_get_time() + 120'000'000;
    while (result == ESP_OK && remaining) {
        if (esp_timer_get_time() >= deadline) {
            result = ESP_ERR_TIMEOUT;
            break;
        }
        const int count = httpd_req_recv(request, reinterpret_cast<char *>(chunk),
                                         remaining < sizeof(chunk) ? remaining : sizeof(chunk));
        if (count == HTTPD_SOCK_ERR_TIMEOUT)
            continue;
        if (count <= 0) {
            result = ESP_FAIL;
            break;
        }
        result = esp_ota_write(handle, chunk, count);
        if (result == ESP_OK && mbedtls_sha256_update(&hash, chunk, count) != 0)
            result = ESP_FAIL;
        remaining -= count;
    }
    uint8_t actual[32]{};
    if (result == ESP_OK && mbedtls_sha256_finish(&hash, actual) != 0)
        result = ESP_FAIL;
    mbedtls_sha256_free(&hash);
    if (result == ESP_OK && std::memcmp(expected, actual, 32) != 0)
        result = ESP_ERR_INVALID_CRC;
    if (result == ESP_OK) {
        result = esp_ota_end(handle); // Checks ESP image integrity and target compatibility.
        open = false; // esp_ota_end frees the handle even when image validation fails.
    }
    if (open)
        esp_ota_abort(handle);
    if (result == ESP_OK) {
        esp_app_desc_t description{};
        result = esp_ota_get_partition_description(partition, &description);
        if (result == ESP_OK &&
            std::strncmp(description.project_name, board::model, sizeof(description.project_name)))
            result = ESP_ERR_INVALID_VERSION;
    }
    if (result == ESP_OK)
        result = esp_ota_set_boot_partition(partition);
    if (result != ESP_OK) {
        can->pause(false);
        error(request, "400 Bad Request", "OTA rejected; previous boot partition retained");
        return ESP_FAIL; // Close connection when an upload was incomplete.
    }
    const esp_err_t response = httpd_resp_sendstr(request, "OTA accepted; rebooting");
    ESP_ERROR_CHECK(esp_timer_start_once(reboot_timer, 1500000));
    return response;
}
constexpr char page[] = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width"><title>S3TriCAN</title>
<style>body{font:16px system-ui;max-width:760px;margin:2rem auto;padding:0 1rem}input,select,button{padding:.6rem;margin:.3rem}pre{white-space:pre-wrap}fieldset{margin:1rem 0}</style>
<h1>S3TriCAN</h1><p>Three-channel CAN research / 三路 CAN 研究 · Listen only / 仅监听</p>
<label>API token <input id="token" type="password" autocomplete="off"></label>
<button id="refresh">Refresh / 刷新</button><pre id="status">Connect with the token printed on USB.</pre>
<fieldset><legend>Capture configuration / 监听配置</legend><div id="channels"></div>
<button id="save">Apply / 应用</button></fieldset>
<fieldset><legend>Passive parking observation / 被动泊车状态</legend>
<p>Experimental DBC profile; vehicle mapping unvalidated. No vehicle control. / 实验性状态解析，未验证车型映射，不控制车辆。</p>
<select id="parkingbus"><option value="-1">Unconfigured / 未配置</option><option value="0">CAN0</option><option value="1">CAN1</option><option value="2">CAN2</option></select>
<button id="parkingsave">Select observation source / 选择观测来源</button></fieldset>
<fieldset><legend>Local OTA / 本地升级</legend><p>Use the application .bin and SHA256 from its trusted release manifest. / 选择应用固件并填写可信发布清单中的 SHA256。</p>
<input id="image" type="file" accept=".bin"><input id="sha" placeholder="SHA256 (64 hex characters)" size="40">
<button id="update">Upload / 升级</button></fieldset><pre id="message"></pre>
<script>
const $=id=>document.getElementById(id);
for(let bus=0;bus<3;bus++){const row=document.createElement('div');row.innerHTML=`<label><input type="checkbox" id="e${bus}">CAN${bus}</label><select id="r${bus}">${[125000,250000,500000,1000000].map(r=>`<option>${r}</option>`).join('')}</select>`;$('channels').appendChild(row);}
function headers(){return {'Authorization':'Bearer '+$('token').value};}
async function call(path,options={}){const response=await fetch(path,{...options,headers:{...headers(),...options.headers}});const text=await response.text();if(!response.ok)throw Error(text);return text;}
async function run(fn){try{$('message').textContent='Working…';await fn();$('message').textContent='OK';}catch(e){$('message').textContent=e.message;}}
$('refresh').onclick=()=>run(async()=>{const data=JSON.parse(await call('/api/v1/status'));$('status').textContent=JSON.stringify(data,null,2);for(const c of data.channels){$('e'+c.bus).checked=c.enabled;$('r'+c.bus).value=c.bitrate;}$('parkingbus').value=data.parking_guard.source_bus;});
$('parkingsave').onclick=()=>run(async()=>{$('status').textContent=await call('/api/v1/parking-guard',{method:'PUT',headers:{'Content-Type':'application/json'},body:JSON.stringify({source_bus:Number($('parkingbus').value)})});});
$('save').onclick=()=>run(async()=>{const channels=[0,1,2].map(bus=>({bus,enabled:$('e'+bus).checked,bitrate:Number($('r'+bus).value)}));$('status').textContent=await call('/api/v1/config',{method:'PUT',headers:{'Content-Type':'application/json'},body:JSON.stringify({channels})});});
$('update').onclick=()=>run(async()=>{const image=$('image').files[0];if(!image||!image.name.endsWith('.bin')||!/^[a-fA-F0-9]{64}$/.test($('sha').value))throw Error('Select a .bin and a valid SHA256');$('status').textContent=await call('/api/v1/ota',{method:'POST',headers:{'Content-Type':'application/octet-stream','X-Board-Model':'s3-trican-rev-a','X-Firmware-SHA256':$('sha').value},body:image});});
</script></html>)HTML";
esp_err_t index(httpd_req_t *request) {
    httpd_resp_set_type(request, "text/html; charset=utf-8");
    httpd_resp_set_hdr(request, "Cache-Control", "no-store");
    httpd_resp_set_hdr(request, "X-Frame-Options", "DENY");
    return httpd_resp_send(request, page, sizeof(page) - 1);
}
} // namespace
esp_err_t start_web_service(CanService &service, const Credentials &credentials) {
    can = &service;
    secrets = credentials;
    boot_id = esp_random();
    esp_timer_create_args_t timer{};
    timer.callback = [](void *) { esp_restart(); };
    timer.name = "ota_restart";
    esp_err_t result = esp_timer_create(&timer, &reboot_timer);
    if (result != ESP_OK)
        return result;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.max_open_sockets = 3;
    config.recv_wait_timeout = 5;
    config.send_wait_timeout = 5;
    config.lru_purge_enable = true;
    config.core_id = 0;
    httpd_handle_t server = nullptr;
    result = httpd_start(&server, &config);
    if (result != ESP_OK)
        return result;
    struct Route {
        const char *uri;
        httpd_method_t method;
        esp_err_t (*handler)(httpd_req_t *);
    };
    const Route routes[]{{"/", HTTP_GET, index},
                         {"/api/v1/status", HTTP_GET, status},
                         {"/api/v1/config", HTTP_PUT, configure},
                         {"/api/v1/parking-guard", HTTP_PUT, configure_parking},
                         {"/api/v1/frames", HTTP_GET, frames},
                         {"/api/v1/ota", HTTP_POST, update}};
    for (const auto &route : routes) {
        httpd_uri_t uri{};
        uri.uri = route.uri;
        uri.method = route.method;
        uri.handler = route.handler;
        result = httpd_register_uri_handler(server, &uri);
        if (result != ESP_OK) {
            httpd_stop(server);
            return result;
        }
    }
    return ESP_OK;
}
} // namespace trican
