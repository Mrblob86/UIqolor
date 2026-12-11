#include "main.hpp"

#include "UIqolor.hpp"

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};

// Called early in game loading.
extern "C" __attribute__((visibility("default"))) void setup(CModInfo* info) noexcept {
    *info = modInfo.to_c();
    PaperLogger.info("Completed setup!");
}

// Called later in game loading; the right time to install hooks.
extern "C" __attribute__((visibility("default"))) void late_load() noexcept {
    il2cpp_functions::Init();

    PaperLogger.info("Installing hooks...");
    UIqolor::Init();
    PaperLogger.info("Installed all hooks!");
}
