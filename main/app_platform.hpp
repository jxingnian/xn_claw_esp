#pragma once

#include "app_context.hpp"

class AppPlatform {
   public:
    bool init(AppContext& context, std::string& error_message);
};
