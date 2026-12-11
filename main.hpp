#pragma once

// Standard Quest mod header: modloader info, beatsaber-hook, and a logger.
#include "scotland2/shared/loader.hpp"

#include "beatsaber-hook/shared/config/config-utils.hpp"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "beatsaber-hook/shared/utils/logging.hpp"

#include "paper2_scotland2/shared/logger.hpp"

constexpr auto PaperLogger = Paper::ConstLoggerContext(MOD_ID "_" VERSION);
