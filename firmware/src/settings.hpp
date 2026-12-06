#pragma once
#include "model.hpp"
#include "nvs.h"
#include <cstring>

namespace trican {
// Explicit wire layout, independent of C++ padding and bool size.
inline esp_err_t save_config(const Config &config) {
    uint8_t bytes[16]{1};
    for (unsigned i = 0; i < channel_count; ++i) {
        const unsigned offset = 1 + i * 5;
        bytes[offset] = config[i].enabled ? 1 : 0;
        for (unsigned j = 0; j < 4; ++j)
            bytes[offset + j + 1] = config[i].bitrate >> (8 * j);
    }
    nvs_handle_t handle;
    esp_err_t result = nvs_open("trican", NVS_READWRITE, &handle);
    if (result != ESP_OK)
        return result;
    result = nvs_set_blob(handle, "channels", bytes, sizeof(bytes));
    if (result == ESP_OK)
        result = nvs_commit(handle);
    nvs_close(handle);
    return result;
}
inline esp_err_t load_config(Config &config) {
    nvs_handle_t handle;
    esp_err_t result = nvs_open("trican", NVS_READONLY, &handle);
    if (result == ESP_ERR_NVS_NOT_FOUND)
        return ESP_OK;
    if (result != ESP_OK)
        return result;
    uint8_t bytes[16]{};
    size_t length = sizeof(bytes);
    result = nvs_get_blob(handle, "channels", bytes, &length);
    nvs_close(handle);
    if (result == ESP_ERR_NVS_NOT_FOUND)
        return ESP_OK;
    if (result != ESP_OK)
        return result;
    if (length != sizeof(bytes) || bytes[0] != 1)
        return ESP_ERR_INVALID_VERSION;
    Config candidate{};
    for (unsigned i = 0; i < channel_count; ++i) {
        const unsigned offset = 1 + i * 5;
        if (bytes[offset] > 1)
            return ESP_ERR_INVALID_ARG;
        candidate[i].enabled = bytes[offset] != 0;
        candidate[i].bitrate = 0;
        for (unsigned j = 0; j < 4; ++j)
            candidate[i].bitrate |= static_cast<uint32_t>(bytes[offset + j + 1]) << (8 * j);
        if (!valid_bitrate(candidate[i].bitrate))
            return ESP_ERR_INVALID_ARG;
    }
    config = candidate;
    return ESP_OK;
}
inline esp_err_t save_parking_source(int bus) {
    if (bus < -1 || bus >= static_cast<int>(channel_count))
        return ESP_ERR_INVALID_ARG;
    const uint8_t bytes[]{1, static_cast<uint8_t>(bus < 0 ? 255 : bus)};
    nvs_handle_t handle;
    esp_err_t result = nvs_open("trican", NVS_READWRITE, &handle);
    if (result != ESP_OK)
        return result;
    result = nvs_set_blob(handle, "parking_source", bytes, sizeof(bytes));
    if (result == ESP_OK)
        result = nvs_commit(handle);
    nvs_close(handle);
    return result;
}
inline esp_err_t load_parking_source(int &bus) {
    bus = -1;
    nvs_handle_t handle;
    esp_err_t result = nvs_open("trican", NVS_READONLY, &handle);
    if (result == ESP_ERR_NVS_NOT_FOUND)
        return ESP_OK;
    if (result != ESP_OK)
        return result;
    uint8_t bytes[2]{};
    size_t size = sizeof(bytes);
    result = nvs_get_blob(handle, "parking_source", bytes, &size);
    nvs_close(handle);
    if (result == ESP_ERR_NVS_NOT_FOUND)
        return ESP_OK;
    if (result != ESP_OK)
        return result;
    if (size != sizeof(bytes) || bytes[0] != 1 || (bytes[1] > 2 && bytes[1] != 255))
        return ESP_ERR_INVALID_ARG;
    bus = bytes[1] == 255 ? -1 : bytes[1];
    return ESP_OK;
}
struct Credentials {
    char password[17]{};
    char token[49]{};
};
esp_err_t load_credentials(Credentials &credentials);
} // namespace trican
