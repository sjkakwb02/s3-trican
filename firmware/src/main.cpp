#include "board.hpp"
#include "bootloader_random.h"
#include "can_service.hpp"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "settings.hpp"
#include "web_service.hpp"
#include <cstdio>
#include <cstring>

namespace trican {
esp_err_t load_credentials(Credentials &credentials) {
    nvs_handle_t handle;
    esp_err_t result = nvs_open("trican", NVS_READWRITE, &handle);
    if (result != ESP_OK)
        return result;
    size_t size = sizeof(credentials);
    result = nvs_get_blob(handle, "credentials", &credentials, &size);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        const char alphabet[] = "0123456789abcdef";
        uint8_t random[32];
        esp_fill_random(random, sizeof(random));
        for (unsigned i = 0; i < 8; ++i) {
            credentials.password[i * 2] = alphabet[random[i] >> 4];
            credentials.password[i * 2 + 1] = alphabet[random[i] & 15];
        }
        for (unsigned i = 0; i < 24; ++i) {
            credentials.token[i * 2] = alphabet[random[i + 8] >> 4];
            credentials.token[i * 2 + 1] = alphabet[random[i + 8] & 15];
        }
        result = nvs_set_blob(handle, "credentials", &credentials, sizeof(credentials));
        if (result == ESP_OK)
            result = nvs_commit(handle);
    } else if (result == ESP_OK &&
               (size != sizeof(credentials) || credentials.password[16] || credentials.token[48] ||
                std::strlen(credentials.password) != 16 || std::strlen(credentials.token) != 48)) {
        result = ESP_ERR_INVALID_STATE;
    }
    nvs_close(handle);
    return result;
}
} // namespace trican
namespace {
trican::CanService can_service;
esp_err_t start_wifi(const trican::Credentials &credentials, char *ssid, size_t size) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (!esp_netif_create_default_wifi_ap())
        return ESP_ERR_NO_MEM;
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    uint8_t mac[6];
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP));
    std::snprintf(ssid, size, "S3TriCAN-%02X%02X%02X", mac[3], mac[4], mac[5]);
    wifi_config_t wifi{};
    std::memcpy(wifi.ap.ssid, ssid, std::strlen(ssid));
    wifi.ap.ssid_len = std::strlen(ssid);
    std::memcpy(wifi.ap.password, credentials.password, 16);
    wifi.ap.channel = 1;
    wifi.ap.max_connection = 2;
    wifi.ap.authmode = WIFI_AUTH_WPA2_PSK;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi));
    return esp_wifi_start();
}
} // namespace
extern "C" void app_main() {
    // Do not erase NVS automatically: that would silently discard pairing credentials.
    ESP_ERROR_CHECK(nvs_flash_init());
    trican::Credentials credentials{};
    // Hardware entropy source while RF/ADC are not in use.
    bootloader_random_enable();
    ESP_ERROR_CHECK(trican::load_credentials(credentials));
    bootloader_random_disable();
    trican::Config config{};
    esp_err_t result = trican::load_config(config);
    if (result != ESP_OK) {
        ESP_LOGE("config", "Invalid persisted config (%s); all channels disabled",
                 esp_err_to_name(result));
        config = {};
    }
    ESP_ERROR_CHECK(can_service.initialize());
    can_service.apply(config);
    int parking_bus = -1;
    result = trican::load_parking_source(parking_bus);
    if (result != ESP_OK)
        ESP_LOGE("config", "Parking source invalid; passive profile unconfigured");
    can_service.configure_parking_guard(parking_bus);
    char ssid[32]{};
    ESP_ERROR_CHECK(start_wifi(credentials, ssid, sizeof(ssid)));
    ESP_ERROR_CHECK(trican::start_web_service(can_service, credentials));
    // Local USB console only. Never include secrets in the status API or browser logs.
    std::printf("\nSSID: %s\nWi-Fi password: %s\nAPI token: %s\nURL: http://192.168.4.1\n", ssid,
                credentials.password, credentials.token);
    // Health gate proves the service survived startup; it is not a CAN hardware test.
    vTaskDelay(pdMS_TO_TICKS(30000));
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) {
        ESP_ERROR_CHECK(esp_ota_mark_app_valid_cancel_rollback());
    }
    vTaskDelete(nullptr);
}
