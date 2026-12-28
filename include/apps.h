#pragma once

#include <Arduino.h>

struct AppInfo {
  const char* name;
  const char* summary;
  const char* icon;
  uint16_t accent;
};

static const AppInfo settingsApp = {"Settings", "Device preferences", "S", 0xA11E};
static const AppInfo networkCategory = {
    "Network", "Local network tools", "N", 0xFB9F};
static const AppInfo moduleAppHost = {
    "Module", "SD card application", "M", 0xA11E};

static const AppInfo networkApps[] = {
    {"IP Scanner", "Find devices", "IP", 0xA11E},
    {"Port Scanner", "Inspect ports", "P", 0xFB9F},
};

static constexpr size_t networkAppCount =
    sizeof(networkApps) / sizeof(networkApps[0]);
