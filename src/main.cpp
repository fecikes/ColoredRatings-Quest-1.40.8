#include "main.hpp"

#include "config.hpp"
#include "hooks.hpp"
#include "settings.hpp"

modloader::ModInfo modInfo{MOD_ID, VERSION, 0};

// Called at the early stages of game loading
MOD_EXTERN_FUNC void setup(CModInfo *info) noexcept {
  info->id = MOD_ID;
  info->version = VERSION;
  info->version_long = 0;
  modInfo.assign(*info);

  Paper::Logger::RegisterFileContextId(CR_TAG);

  INFO("ColoredRatings {} setup done", VERSION);
}

// Called later on in the game loading - a good time to install function hooks
MOD_EXTERN_FUNC void late_load() noexcept {
  il2cpp_functions::Init();

  CR::LoadConfig();

  INFO("Installing hooks...");
  CR::InstallHooks();
  INFO("Installed all hooks!");

  CR::RegisterSettingsMenu();
}
