#pragma once
#include "can_service.hpp"
#include "settings.hpp"

namespace trican {
esp_err_t start_web_service(CanService &service, const Credentials &credentials);
}
