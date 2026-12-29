#include <Arduino.h>
#include <ArduinoJson.h>
#include <diskio.h>
#include <ff.h>
#include <Preferences.h>
#include <SD.h>
#include <SPI.h>
#include <sd_diskio.h>
#include <Update.h>
#include <WiFi.h>
#include "apps.h"
#include "display.h"
#include "module_runtime.h"

CYD displayDevice;
lgfx::LGFX_Sprite screenshotCanvas(&displayDevice);

namespace {

lgfx::LovyanGFX* drawingTarget = &displayDevice;
#define lcd (*drawingTarget)

constexpr uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue) {
  return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
}

constexpr uint16_t COLOR_BACKGROUND = rgb565(0, 6, 23);
constexpr uint16_t COLOR_SURFACE = rgb565(7, 13, 31);
constexpr uint16_t COLOR_BORDER = rgb565(52, 36, 89);
constexpr uint16_t COLOR_TEXT = rgb565(235, 243, 255);
constexpr uint16_t COLOR_MUTED = rgb565(127, 149, 184);
constexpr uint16_t COLOR_PINK = rgb565(250, 115, 250);
constexpr uint16_t COLOR_CYAN = rgb565(0, 216, 255);
constexpr uint16_t COLOR_PURPLE = rgb565(160, 32, 240);
constexpr uint16_t COLOR_GRID = rgb565(3, 10, 28);
constexpr uint16_t COLOR_WARNING = COLOR_PINK;
constexpr uint16_t CATEGORY_ACCENTS[ModuleRuntime::MAX_MODULES] = {
    rgb565(0, 216, 255),    rgb565(72, 214, 130),  rgb565(255, 150, 72),
    rgb565(255, 94, 130),   rgb565(96, 144, 255),  rgb565(245, 220, 77),
    rgb565(43, 203, 187),   rgb565(206, 138, 255), rgb565(165, 217, 74),
    rgb565(238, 119, 85),   rgb565(84, 180, 232),  rgb565(237, 120, 203),
};

constexpr char APP_VERSION[] = "0.1.1";
constexpr int16_t SCREEN_WIDTH = 240;
constexpr int16_t SCREEN_HEIGHT = 320;
constexpr int16_t WINDOW_X = 6;
constexpr int16_t WINDOW_Y = 6;
constexpr int16_t WINDOW_WIDTH = 228;
constexpr int16_t WINDOW_HEIGHT = 266;
constexpr int16_t TASKBAR_Y = 280;
constexpr int16_t START_BUTTON_X = 6;
constexpr int16_t START_BUTTON_Y = 285;
constexpr int16_t START_BUTTON_WIDTH = 84;
constexpr int16_t START_BUTTON_HEIGHT = 28;
constexpr int16_t CARD_X = 14;
constexpr int16_t CARD_WIDTH = 212;
constexpr int16_t MENU_WIDTH = WINDOW_WIDTH;
constexpr int16_t MENU_HEADER_HEIGHT = 24;
constexpr int16_t ROOT_MENU_HEIGHT = 192;
constexpr int16_t ROOT_MENU_Y = 88;
constexpr int16_t ROOT_SETTINGS_Y = 120;
constexpr int16_t ROOT_SETTINGS_HEIGHT = 32;
constexpr int16_t ROOT_CATEGORY_TOP = 154;
constexpr int16_t ROOT_CATEGORY_HEIGHT = 32;
constexpr int16_t ROOT_CATEGORY_GAP = 2;
constexpr int16_t ROOT_CATEGORY_PAGER_Y = 258;
constexpr int16_t ROOT_CATEGORY_PAGER_HEIGHT = 18;
constexpr size_t ROOT_CATEGORIES_PER_PAGE = 3;
constexpr int16_t BACK_BUTTON_X = 16;
constexpr int16_t BACK_BUTTON_Y = 14;
constexpr int16_t BACK_BUTTON_WIDTH = 68;
constexpr int16_t BACK_BUTTON_HEIGHT = 24;
constexpr int16_t SETTINGS_BRIGHTNESS_Y = 72;
constexpr int16_t SETTINGS_BRIGHTNESS_HEIGHT = 48;
constexpr int16_t BRIGHTNESS_SLIDER_X = CARD_X + 12;
constexpr int16_t BRIGHTNESS_SLIDER_Y = SETTINGS_BRIGHTNESS_Y + 34;
constexpr int16_t BRIGHTNESS_SLIDER_WIDTH = CARD_WIDTH - 24;
constexpr int16_t SD_WARNING_Y = 190;
constexpr int16_t SD_WARNING_HEIGHT = 48;
constexpr int16_t SD_FORMAT_DIALOG_Y = 70;
constexpr int16_t SD_FORMAT_DIALOG_HEIGHT = 198;
constexpr int16_t SETTINGS_WIFI_Y = 166;
constexpr int16_t SETTINGS_WIFI_HEIGHT = 38;
constexpr int16_t SETTINGS_POWER_Y = 124;
constexpr int16_t SETTINGS_POWER_HEIGHT = 38;
constexpr int16_t SETTINGS_SD_Y = 208;
constexpr int16_t SETTINGS_SD_HEIGHT = 38;
constexpr int16_t SETTINGS_TOUCH_Y = 76;
constexpr int16_t SETTINGS_TOUCH_HEIGHT = 38;
constexpr int16_t SETTINGS_SYSTEM_Y = 120;
constexpr int16_t SETTINGS_SYSTEM_HEIGHT = 38;
constexpr int16_t SETTINGS_RESET_Y = 164;
constexpr int16_t SETTINGS_RESET_HEIGHT = 38;
constexpr int16_t SETTINGS_FIRMWARE_Y = 208;
constexpr int16_t SETTINGS_FIRMWARE_HEIGHT = 38;
constexpr int16_t SETTINGS_PAGE_BUTTON_Y = 248;
constexpr int16_t SETTINGS_PAGE_BUTTON_HEIGHT = 18;
constexpr int16_t POWER_DROPDOWN_X = 30;
constexpr int16_t POWER_DROPDOWN_Y = 80;
constexpr int16_t POWER_DROPDOWN_WIDTH = 180;
constexpr int16_t POWER_DROPDOWN_HEIGHT = 176;
constexpr int16_t POWER_DROPDOWN_ITEMS_Y = 108;
constexpr int16_t POWER_DROPDOWN_ITEM_HEIGHT = 26;
constexpr int16_t POWER_DROPDOWN_ITEM_GAP = 2;
constexpr int16_t CATEGORY_MENU_Y = 96;
constexpr int16_t CATEGORY_MENU_HEIGHT = 184;
constexpr int16_t CATEGORY_MENU_BACK_Y = 130;
constexpr int16_t CATEGORY_MENU_ROW_Y = 164;
constexpr int16_t CATEGORY_MENU_ROW_HEIGHT = 34;
constexpr int16_t CATEGORY_MENU_ROW_GAP = 4;
constexpr size_t CATEGORY_APPS_PER_PAGE = 2;
constexpr int16_t CATEGORY_MENU_PAGER_Y = 244;
constexpr int16_t CATEGORY_MENU_PAGER_HEIGHT = 28;
constexpr int16_t SCREENSHOT_BUTTON_SIZE = 24;
constexpr uint32_t SCREENSHOT_DOUBLE_TAP_MS = 650;
constexpr int16_t WIFI_STATUS_Y = 72;
constexpr int16_t WIFI_STATUS_HEIGHT = 30;
constexpr int16_t WIFI_NETWORKS_Y = 108;
constexpr int16_t WIFI_NETWORK_ROW_HEIGHT = 29;
constexpr int16_t WIFI_NETWORK_ROW_GAP = 4;
constexpr size_t WIFI_NETWORKS_PER_PAGE = 4;
constexpr int16_t WIFI_CONTROLS_Y = 244;
constexpr int16_t WIFI_PASSWORD_KEYS_Y = 136;
constexpr int16_t WIFI_KEY_WIDTH = 22;
constexpr int16_t WIFI_KEY_HEIGHT = 23;
constexpr int16_t WIFI_KEY_GAP = 1;

constexpr char CALIBRATION_NAMESPACE[] = "vibeos";
constexpr char LEGACY_CALIBRATION_NAMESPACE[] = "vibelauncher";
constexpr char CALIBRATION_KEY[] = "touch";
constexpr char BRIGHTNESS_KEY[] = "brightness";
constexpr char POWER_SLEEP_KEY[] = "powerSleep";
constexpr char SCREEN_DIM_KEY[] = "screenDim";
constexpr char WIFI_CREDENTIALS_KEY[] = "wifi";
constexpr char SYSTEM_SETTINGS_PATH[] = "/.vibeos/system/settings.json";
constexpr char SYSTEM_SETTINGS_TEMP_PATH[] =
    "/.vibeos/system/settings.tmp";
constexpr char SYSTEM_SETTINGS_BACKUP_PATH[] =
    "/.vibeos/system/settings.bak";
constexpr char TOUCH_CALIBRATION_PATH[] = "/.vibeos/system/touch.cal";
constexpr char TOUCH_CALIBRATION_TEMP_PATH[] =
    "/.vibeos/system/touch.tmp";
constexpr char TOUCH_CALIBRATION_BACKUP_PATH[] =
    "/.vibeos/system/touch.bak";
constexpr char SCREENSHOTS_DIRECTORY[] = "/Screenshots";
constexpr char FIRMWARE_UPDATES_DIRECTORY[] = "/Updates";
constexpr int8_t SD_CS_PIN = 5;
constexpr int8_t SD_SCK_PIN = 18;
constexpr int8_t SD_MISO_PIN = 19;
constexpr int8_t SD_MOSI_PIN = 23;
constexpr uint32_t SD_SPI_FREQUENCY = 4000000;
constexpr uint8_t DEFAULT_BRIGHTNESS = 200;
constexpr uint16_t DEFAULT_SLEEP_TIMEOUT_MINUTES = 5;
constexpr uint16_t DEFAULT_DIM_TIMEOUT_MINUTES = 1;
constexpr uint8_t MIN_BRIGHTNESS = 25;
constexpr uint8_t MAX_BRIGHTNESS = 255;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 20000;

Preferences preferences;
ModuleRuntime moduleRuntime;

struct WifiCredentials {
  char ssid[33];
  char password[64];
};

enum class Screen {
  Home,
  App,
};

enum class SettingsPage {
  Main,
  WifiManagement,
  WifiNetworks,
  WifiPassword,
  PowerSettings,
  FirmwareUpdate,
  SdInfo,
  SystemInfo,
  RestoreDefaults,
};

Screen currentScreen = Screen::Home;
SettingsPage settingsPage = SettingsPage::Main;
const AppInfo* activeApp = nullptr;
bool touchWasDown = false;
bool calibrationSaveFailed = false;
bool settingsStorageFailed = false;
bool sdCardAvailable = false;
bool sdCardEjected = false;
bool sdFormatFailed = false;
bool sdFormatPromptPending = false;
bool restoreDefaultsFailed = false;
bool bootScreenDrawn = false;
uint8_t bootProgressWidth = 0;
char bootStatus[40] = {};
uint8_t displayBrightness = DEFAULT_BRIGHTNESS;
uint16_t sleepTimeoutMinutes = DEFAULT_SLEEP_TIMEOUT_MINUTES;
uint16_t dimTimeoutMinutes = DEFAULT_DIM_TIMEOUT_MINUTES;
uint32_t lastActivityAt = 0;
bool displaySleeping = false;
bool displayDimmed = false;
enum class PowerDropdown {
  None,
  Sleep,
  Dim,
};
PowerDropdown powerDropdown = PowerDropdown::None;
uint8_t settingsMenuPage = 0;
bool wifiNetworksFromManagement = false;
bool brightnessSliderActive = false;
bool brightnessSliderChanged = false;
bool startMenuOpen = false;
bool categoryMenuOpen = false;
char selectedCategory[16] = {};
size_t categoryMenuPage = 0;
size_t rootCategoryPage = 0;
bool screenshotTapPending = false;
uint32_t screenshotTapAt = 0;
bool firmwareUpdateConfirmPending = false;
bool firmwareUpdateFailed = false;
char firmwareUpdateMessage[96] = {};
uint32_t firmwareUpdateBytes = 0;
WifiCredentials savedWifi = {};
char candidateSsid[sizeof(WifiCredentials::ssid)] = {};
char candidatePassword[sizeof(WifiCredentials::password)] = {};
char wifiMessage[40] = "Choose a network";
bool hasSavedWifi = false;
bool wifiConnectPending = false;
bool taskbarWasConnected = false;
uint32_t wifiConnectStartedAt = 0;
int16_t scannedNetworkCount = 0;
size_t wifiNetworkPage = 0;
bool symbolKeyboard = false;
bool passwordUppercase = false;

bool saveTouchCalibration(const uint16_t* parameters);
void drawSdFormatPrompt();
void drawSdFormatStatus(const char* title, const char* message);
void drawStartMenuFrame(int16_t y, int16_t height, const char* title);

void copyText(char* destination, size_t destinationSize, const char* source) {
  if (destinationSize == 0) {
    return;
  }
  strncpy(destination, source, destinationSize - 1);
  destination[destinationSize - 1] = '\0';
}

struct FirmwareVersion {
  uint32_t major;
  uint32_t minor;
  uint32_t patch;
};

bool readFirmwareVersionPart(const char*& cursor, uint32_t& part) {
  if (*cursor < '0' || *cursor > '9') {
    return false;
  }

  part = 0;
  do {
    const uint32_t digit = static_cast<uint32_t>(*cursor - '0');
    if (part > (UINT32_MAX - digit) / 10) {
      return false;
    }
    part = part * 10 + digit;
    ++cursor;
  } while (*cursor >= '0' && *cursor <= '9');
  return true;
}

bool parseStableFirmwareVersion(const char* name, FirmwareVersion& version) {
  constexpr char PREFIX[] = "update-v";
  constexpr char SUFFIX[] = "-stable.bin";
  if (strncmp(name, PREFIX, sizeof(PREFIX) - 1) != 0) {
    return false;
  }

  const char* cursor = name + sizeof(PREFIX) - 1;
  return readFirmwareVersionPart(cursor, version.major) && *cursor++ == '.' &&
         readFirmwareVersionPart(cursor, version.minor) && *cursor++ == '.' &&
         readFirmwareVersionPart(cursor, version.patch) &&
         strcmp(cursor, SUFFIX) == 0;
}

int compareFirmwareVersions(const FirmwareVersion& left,
                            const FirmwareVersion& right) {
  if (left.major != right.major) {
    return left.major > right.major ? 1 : -1;
  }
  if (left.minor != right.minor) {
    return left.minor > right.minor ? 1 : -1;
  }
  if (left.patch != right.patch) {
    return left.patch > right.patch ? 1 : -1;
  }
  return 0;
}

bool isFirmwareImageName(const char* name) {
  constexpr char PREFIX[] = "update";
  constexpr char SUFFIX[] = ".bin";
  const size_t nameLength = strlen(name);
  return nameLength >= sizeof(PREFIX) - 1 + sizeof(SUFFIX) - 1 &&
         strncmp(name, PREFIX, sizeof(PREFIX) - 1) == 0 &&
         strcmp(name + nameLength - (sizeof(SUFFIX) - 1), SUFFIX) == 0;
}

File openFirmwareImage() {
  Serial.printf("Scanning %s for update*.bin firmware images.\n",
                FIRMWARE_UPDATES_DIRECTORY);
  File directory = SD.open(FIRMWARE_UPDATES_DIRECTORY, FILE_READ);
  if (!directory || !directory.isDirectory()) {
    Serial.println("Firmware update directory could not be opened.");
    directory.close();
    return File();
  }

  char latestVersionedName[256] = {};
  FirmwareVersion latestVersion = {};
  bool hasVersionedImage = false;
  char fallbackName[256] = {};
  bool hasFallbackImage = false;

  File entry = directory.openNextFile();
  while (entry) {
    const bool isDirectory = entry.isDirectory();
    const size_t entrySize = entry.size();
    const char* entryPath = entry.name();
    Serial.printf("Firmware update entry: %s (%s, %lu bytes)\n", entryPath,
                  isDirectory ? "directory" : "file",
                  static_cast<unsigned long>(entrySize));
    if (!isDirectory && entrySize > 0) {
      const char* name = strrchr(entryPath, '/');
      name = name == nullptr ? entryPath : name + 1;
      if (isFirmwareImageName(name)) {
        FirmwareVersion version = {};
        if (parseStableFirmwareVersion(name, version)) {
          const int comparison =
              hasVersionedImage
                  ? compareFirmwareVersions(version, latestVersion)
                  : 1;
          if (comparison > 0 ||
              (comparison == 0 &&
               strcmp(name, latestVersionedName) > 0)) {
            copyText(latestVersionedName, sizeof(latestVersionedName), name);
            latestVersion = version;
            hasVersionedImage = true;
          }
        } else if (!hasFallbackImage || strcmp(name, fallbackName) > 0) {
          copyText(fallbackName, sizeof(fallbackName), name);
          hasFallbackImage = true;
        }
      }
    }
    entry.close();
    entry = directory.openNextFile();
  }
  directory.close();

  const char* selectedName =
      hasVersionedImage ? latestVersionedName : fallbackName;
  if (!hasVersionedImage && !hasFallbackImage) {
    Serial.println("No non-empty update*.bin firmware image found.");
    return File();
  }
  char imagePath[272];
  snprintf(imagePath, sizeof(imagePath), "%s/%s",
           FIRMWARE_UPDATES_DIRECTORY, selectedName);
  Serial.printf("Selected firmware image: %s\n", imagePath);
  File image = SD.open(imagePath, FILE_READ);
  if (!image || image.isDirectory() || image.size() == 0) {
    Serial.println("Selected firmware image could not be opened or is empty.");
    image.close();
  }
  return image;
}

bool initializeSdCard() {
  SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  if (!SD.begin(SD_CS_PIN, SPI, SD_SPI_FREQUENCY)) {
    SD.end();
    const uint8_t physicalDrive =
        sdcard_init(SD_CS_PIN, &SPI, SD_SPI_FREQUENCY);
    if (physicalDrive == 0xFF) {
      Serial.println("SD mount failed; unable to register the card interface.");
      return false;
    }

    const DSTATUS cardStatus = disk_initialize(physicalDrive);
    if (cardStatus & STA_NOINIT) {
      Serial.printf("SD card interface initialization failed (status 0x%02X).\n",
                    static_cast<unsigned>(cardStatus));
    } else {
      Serial.printf(
          "SD card detected (type %u, sectors %lu), but filesystem mount failed.\n",
          static_cast<unsigned>(sdcard_type(physicalDrive)),
          static_cast<unsigned long>(sdcard_num_sectors(physicalDrive)));
    }
    sdcard_uninit(physicalDrive);
    return false;
  }

  if (SD.cardType() == CARD_NONE) {
    Serial.println("No SD card detected.");
    SD.end();
    return false;
  }
  return true;
}

bool formatSdCard() {
  SD.end();
  SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  const uint8_t physicalDrive =
      sdcard_init(SD_CS_PIN, &SPI, SD_SPI_FREQUENCY);
  if (physicalDrive == 0xFF) {
    Serial.println("Unable to initialize the SD card for formatting.");
    return false;
  }

  const DSTATUS cardStatus = disk_initialize(physicalDrive);
  if (cardStatus & STA_NOINIT) {
    Serial.printf("SD card initialization failed (drive %u, status 0x%02X).\n",
                  static_cast<unsigned>(physicalDrive),
                  static_cast<unsigned>(cardStatus));
    sdcard_uninit(physicalDrive);
    return false;
  }

  BYTE* workBuffer = static_cast<BYTE*>(malloc(FF_MAX_SS));
  if (workBuffer == nullptr) {
    Serial.println("Unable to allocate the SD formatting buffer.");
    sdcard_uninit(physicalDrive);
    return false;
  }

  char drivePath[3] = {static_cast<char>('0' + physicalDrive), ':', '\0'};
  const MKFS_PARM formatOptions = {FM_ANY, 0, 0, 0, 0};
  const FRESULT formatResult =
      f_mkfs(drivePath, &formatOptions, workBuffer, FF_MAX_SS);
  free(workBuffer);
  const uint8_t uninitResult = sdcard_uninit(physicalDrive);
  if (formatResult != FR_OK) {
    Serial.printf("SD card format failed (FatFs error %u).\n",
                  static_cast<unsigned>(formatResult));
    return false;
  }
  if (uninitResult != 0) {
    Serial.println("Unable to release the SD card after formatting.");
    return false;
  }

  if (!SD.begin(SD_CS_PIN, SPI, SD_SPI_FREQUENCY)) {
    Serial.println("Unable to mount the formatted SD card.");
    SD.end();
    return false;
  }
  if (SD.cardType() == CARD_NONE) {
    Serial.println("No SD card detected after formatting.");
    SD.end();
    return false;
  }
  return true;
}

bool replaceSdFile(const char* temporaryPath, const char* targetPath,
                   const char* backupPath) {
  if (SD.exists(backupPath) && !SD.remove(backupPath)) {
    Serial.printf("Unable to remove stale settings backup: %s\n", backupPath);
    return false;
  }

  const bool hadOriginal = SD.exists(targetPath);
  if (hadOriginal && !SD.rename(targetPath, backupPath)) {
    Serial.printf("Unable to back up SD settings file: %s\n", targetPath);
    return false;
  }
  if (!SD.rename(temporaryPath, targetPath)) {
    Serial.printf("Unable to install SD settings file: %s\n", targetPath);
    if (hadOriginal && !SD.rename(backupPath, targetPath)) {
      Serial.printf("Unable to restore SD settings backup: %s\n", targetPath);
    }
    return false;
  }
  if (hadOriginal && SD.exists(backupPath) && !SD.remove(backupPath)) {
    Serial.printf("Unable to remove old settings backup: %s\n", backupPath);
  }
  return true;
}

bool removeSdFileIfPresent(const char* path) {
  return !SD.exists(path) || SD.remove(path);
}

bool removeSystemConfigurationFiles() {
  const char* paths[] = {
      SYSTEM_SETTINGS_PATH,
      SYSTEM_SETTINGS_TEMP_PATH,
      SYSTEM_SETTINGS_BACKUP_PATH,
      TOUCH_CALIBRATION_PATH,
      TOUCH_CALIBRATION_TEMP_PATH,
      TOUCH_CALIBRATION_BACKUP_PATH,
  };
  bool removedAll = true;
  for (const char* path : paths) {
    if (!removeSdFileIfPresent(path)) {
      Serial.printf("Unable to remove SD system file: %s\n", path);
      removedAll = false;
    }
  }
  return removedAll;
}

bool isValidPowerTimeout(uint16_t timeout) {
  return timeout == 1 || timeout == 5 || timeout == 15 || timeout == 30 ||
         timeout == 60;
}

bool readLegacySettings() {
  if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open settings storage.");
    return false;
  }

  if (preferences.isKey(BRIGHTNESS_KEY)) {
    displayBrightness = preferences.getUChar(BRIGHTNESS_KEY, DEFAULT_BRIGHTNESS);
    if (displayBrightness < MIN_BRIGHTNESS ||
        displayBrightness > MAX_BRIGHTNESS) {
      displayBrightness = MIN_BRIGHTNESS;
    }
  }
  sleepTimeoutMinutes =
      preferences.getUShort(POWER_SLEEP_KEY, DEFAULT_SLEEP_TIMEOUT_MINUTES);
  if (!isValidPowerTimeout(sleepTimeoutMinutes)) {
    sleepTimeoutMinutes = DEFAULT_SLEEP_TIMEOUT_MINUTES;
  }
  dimTimeoutMinutes =
      preferences.getUShort(SCREEN_DIM_KEY, DEFAULT_DIM_TIMEOUT_MINUTES);
  if (!isValidPowerTimeout(dimTimeoutMinutes)) {
    dimTimeoutMinutes = DEFAULT_DIM_TIMEOUT_MINUTES;
  }
  preferences.end();
  return true;
}

bool clearLegacySystemSettings() {
  if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open legacy settings storage for cleanup.");
    return false;
  }
  const char* keys[] = {BRIGHTNESS_KEY, POWER_SLEEP_KEY, SCREEN_DIM_KEY};
  bool removedAll = true;
  for (const char* key : keys) {
    if (preferences.isKey(key) && !preferences.remove(key)) {
      removedAll = false;
    }
  }
  preferences.end();
  if (!removedAll) {
    Serial.println("Unable to remove migrated settings from flash storage.");
  }
  return removedAll;
}

bool saveSystemSettings() {
  if (!sdCardAvailable) {
    Serial.println("SD card is unavailable; system settings were not saved.");
    return false;
  }

  JsonDocument document;
  document["brightness"] = displayBrightness;
  document["sleepTimeoutMinutes"] = sleepTimeoutMinutes;
  document["dimTimeoutMinutes"] = dimTimeoutMinutes;
  const size_t expectedSize = measureJson(document);
  File temporaryFile = SD.open(SYSTEM_SETTINGS_TEMP_PATH, FILE_WRITE);
  if (!temporaryFile || temporaryFile.isDirectory()) {
    temporaryFile.close();
    Serial.println("Unable to open temporary SD system settings file.");
    return false;
  }
  const size_t bytesWritten = serializeJson(document, temporaryFile);
  temporaryFile.flush();
  const size_t fileSize = temporaryFile.size();
  temporaryFile.close();
  if (bytesWritten != expectedSize || fileSize != expectedSize) {
    SD.remove(SYSTEM_SETTINGS_TEMP_PATH);
    Serial.println("Unable to write complete SD system settings file.");
    return false;
  }
  if (!replaceSdFile(SYSTEM_SETTINGS_TEMP_PATH, SYSTEM_SETTINGS_PATH,
                     SYSTEM_SETTINGS_BACKUP_PATH)) {
    SD.remove(SYSTEM_SETTINGS_TEMP_PATH);
    return false;
  }
  return true;
}

bool loadSettings() {
  if (sdCardAvailable && SD.exists(SYSTEM_SETTINGS_PATH)) {
    File file = SD.open(SYSTEM_SETTINGS_PATH, FILE_READ);
    if (!file || file.isDirectory()) {
      file.close();
      Serial.println("Unable to open SD system settings file.");
      return false;
    }

    JsonDocument document;
    const DeserializationError parseError = deserializeJson(document, file);
    file.close();
    if (parseError) {
      Serial.printf("Invalid SD system settings file: %s\n",
                    parseError.c_str());
      return false;
    }

    const int brightness = document["brightness"] | -1;
    const int sleepTimeout = document["sleepTimeoutMinutes"] | -1;
    const int dimTimeout = document["dimTimeoutMinutes"] | -1;
    if (brightness < MIN_BRIGHTNESS || brightness > MAX_BRIGHTNESS ||
        sleepTimeout < 0 || sleepTimeout > UINT16_MAX ||
        dimTimeout < 0 || dimTimeout > UINT16_MAX ||
        !isValidPowerTimeout(static_cast<uint16_t>(sleepTimeout)) ||
        !isValidPowerTimeout(static_cast<uint16_t>(dimTimeout))) {
      Serial.println("SD system settings contain invalid values.");
      return false;
    }

    displayBrightness = static_cast<uint8_t>(brightness);
    sleepTimeoutMinutes = static_cast<uint16_t>(sleepTimeout);
    dimTimeoutMinutes = static_cast<uint16_t>(dimTimeout);
    return clearLegacySystemSettings();
  }

  if (!readLegacySettings()) {
    return false;
  }
  if (sdCardAvailable) {
    if (!saveSystemSettings() || !clearLegacySystemSettings()) {
      return false;
    }
  }
  return true;
}

bool loadWifiCredentials() {
  if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open Wi-Fi credential storage.");
    return false;
  }

  if (!preferences.isKey(WIFI_CREDENTIALS_KEY)) {
    preferences.end();
    return true;
  }

  if (preferences.getBytesLength(WIFI_CREDENTIALS_KEY) !=
      sizeof(savedWifi)) {
    Serial.println("Stored Wi-Fi credentials have an invalid size.");
    preferences.end();
    return false;
  }

  const size_t bytesRead = preferences.getBytes(
      WIFI_CREDENTIALS_KEY, &savedWifi, sizeof(savedWifi));
  preferences.end();
  if (bytesRead != sizeof(savedWifi)) {
    Serial.println("Unable to read saved Wi-Fi credentials.");
    return false;
  }

  savedWifi.ssid[sizeof(savedWifi.ssid) - 1] = '\0';
  savedWifi.password[sizeof(savedWifi.password) - 1] = '\0';
  if (savedWifi.ssid[0] == '\0') {
    Serial.println("Saved Wi-Fi credentials contain an empty SSID.");
    return false;
  }

  hasSavedWifi = true;
  return true;
}

bool saveWifiCredentials() {
  WifiCredentials credentials = {};
  copyText(credentials.ssid, sizeof(credentials.ssid), candidateSsid);
  copyText(credentials.password, sizeof(credentials.password),
           candidatePassword);
  if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open Wi-Fi credential storage for writing.");
    return false;
  }

  const size_t bytesWritten = preferences.putBytes(
      WIFI_CREDENTIALS_KEY, &credentials, sizeof(credentials));
  preferences.end();
  if (bytesWritten != sizeof(credentials)) {
    Serial.println("Unable to save Wi-Fi credentials.");
    return false;
  }

  savedWifi = credentials;
  hasSavedWifi = true;
  return true;
}

bool forgetWifiCredentials() {
  if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open Wi-Fi credential storage.");
    return false;
  }
  const bool removed =
      !preferences.isKey(WIFI_CREDENTIALS_KEY) ||
      preferences.remove(WIFI_CREDENTIALS_KEY);
  preferences.end();
  if (!removed) {
    Serial.println("Unable to remove saved Wi-Fi credentials.");
    return false;
  }

  WiFi.disconnect(false, false);
  savedWifi = {};
  hasSavedWifi = false;
  wifiConnectPending = false;
  copyText(wifiMessage, sizeof(wifiMessage), "No saved network");
  return true;
}

void startWifiConnection() {
  if (!saveWifiCredentials()) {
    settingsStorageFailed = true;
    copyText(wifiMessage, sizeof(wifiMessage), "Could not save credentials");
    return;
  }

  settingsStorageFailed = false;
  WiFi.disconnect(false, false);
  WiFi.begin(candidateSsid, candidatePassword);
  wifiConnectPending = true;
  wifiConnectStartedAt = millis();
  snprintf(wifiMessage, sizeof(wifiMessage), "Connecting to %.25s",
           candidateSsid);
}

bool saveBrightness() {
  return saveSystemSettings();
}

bool savePowerTimeouts() {
  return saveSystemSettings();
}

bool restoreSettingsDefaults() {
  if (!sdCardAvailable) {
    Serial.println("An SD card is required to restore system settings.");
    return false;
  }
  if (!removeSystemConfigurationFiles()) {
    Serial.println("Unable to remove SD system settings.");
    return false;
  }
  if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open settings storage to restore defaults.");
    return false;
  }
  const bool settingsCleared = preferences.clear();
  preferences.end();
  if (!settingsCleared) {
    Serial.println("Unable to clear settings storage.");
    return false;
  }

  if (!preferences.begin(LEGACY_CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open legacy calibration storage.");
    return false;
  }
  const bool legacyCalibrationCleared =
      !preferences.isKey(CALIBRATION_KEY) ||
      preferences.remove(CALIBRATION_KEY);
  preferences.end();
  if (!legacyCalibrationCleared) {
    Serial.println("Unable to clear legacy touch calibration.");
    return false;
  }

  WiFi.disconnect(true, true);
  displayBrightness = DEFAULT_BRIGHTNESS;
  sleepTimeoutMinutes = DEFAULT_SLEEP_TIMEOUT_MINUTES;
  dimTimeoutMinutes = DEFAULT_DIM_TIMEOUT_MINUTES;
  savedWifi = {};
  hasSavedWifi = false;
  wifiConnectPending = false;
  copyText(wifiMessage, sizeof(wifiMessage), "Choose a network");
  return true;
}

bool removeTouchCalibrationFromNamespace(const char* namespaceName) {
  if (!preferences.begin(namespaceName, false)) {
    Serial.println("Unable to open legacy touch calibration storage.");
    return false;
  }
  const bool removed =
      !preferences.isKey(CALIBRATION_KEY) ||
      preferences.remove(CALIBRATION_KEY);
  preferences.end();
  return removed;
}

bool loadTouchCalibrationFromNamespace(const char* namespaceName,
                                       uint16_t* parameters) {
  if (!preferences.begin(namespaceName, false)) {
    Serial.println("Unable to open touch calibration storage.");
    return false;
  }

  const size_t expectedSize = sizeof(uint16_t) * 8;
  const size_t storedSize = preferences.getBytesLength(CALIBRATION_KEY);
  if (storedSize == 0) {
    preferences.end();
    return false;
  }
  if (storedSize != expectedSize) {
    Serial.println("Stored touch calibration has an invalid size.");
    preferences.end();
    return false;
  }

  const size_t bytesRead =
      preferences.getBytes(CALIBRATION_KEY, parameters, expectedSize);
  preferences.end();
  if (bytesRead != expectedSize) {
    Serial.println("Unable to read stored touch calibration.");
    return false;
  }
  return true;
}

bool loadTouchCalibration(uint16_t* parameters) {
  if (sdCardAvailable && SD.exists(TOUCH_CALIBRATION_PATH)) {
    File file = SD.open(TOUCH_CALIBRATION_PATH, FILE_READ);
    const size_t expectedSize = sizeof(uint16_t) * 8;
    if (!file || file.isDirectory() || file.size() != expectedSize) {
      file.close();
      Serial.println("SD touch calibration has an invalid size.");
      return false;
    }
    const size_t bytesRead =
        file.read(reinterpret_cast<uint8_t*>(parameters), expectedSize);
    file.close();
    if (bytesRead != expectedSize) {
      Serial.println("Unable to read SD touch calibration.");
      return false;
    }
    return true;
  }

  if (loadTouchCalibrationFromNamespace(CALIBRATION_NAMESPACE, parameters)) {
    if (!sdCardAvailable) {
      return true;
    }
  } else if (!loadTouchCalibrationFromNamespace(LEGACY_CALIBRATION_NAMESPACE,
                                                parameters)) {
    return false;
  }

  if (sdCardAvailable && saveTouchCalibration(parameters)) {
    if (!removeTouchCalibrationFromNamespace(CALIBRATION_NAMESPACE) ||
        !removeTouchCalibrationFromNamespace(LEGACY_CALIBRATION_NAMESPACE)) {
      calibrationSaveFailed = true;
    }
  } else if (sdCardAvailable) {
    calibrationSaveFailed = true;
  }
  return true;
}

bool saveTouchCalibration(const uint16_t* parameters) {
  if (!sdCardAvailable) {
    Serial.println("SD card is unavailable; touch calibration was not saved.");
    return false;
  }

  const size_t expectedSize = sizeof(uint16_t) * 8;
  File temporaryFile = SD.open(TOUCH_CALIBRATION_TEMP_PATH, FILE_WRITE);
  if (!temporaryFile || temporaryFile.isDirectory()) {
    temporaryFile.close();
    Serial.println("Unable to open temporary SD touch calibration file.");
    return false;
  }
  const size_t bytesWritten = temporaryFile.write(
      reinterpret_cast<const uint8_t*>(parameters), expectedSize);
  temporaryFile.flush();
  const size_t fileSize = temporaryFile.size();
  temporaryFile.close();
  if (bytesWritten != expectedSize || fileSize != expectedSize) {
    SD.remove(TOUCH_CALIBRATION_TEMP_PATH);
    Serial.println("Unable to write complete SD touch calibration.");
    return false;
  }
  if (!replaceSdFile(TOUCH_CALIBRATION_TEMP_PATH, TOUCH_CALIBRATION_PATH,
                     TOUCH_CALIBRATION_BACKUP_PATH)) {
    SD.remove(TOUCH_CALIBRATION_TEMP_PATH);
    return false;
  }
  return true;
}

void drawWindowGradient(int16_t x, int16_t y, int16_t width, int16_t height) {
  const int32_t gradientSpan = width - 1;
  for (int16_t column = 0; column < width; ++column) {
    const uint8_t red = 250 - (90 * column) / gradientSpan;
    const uint8_t green = 115 - (83 * column) / gradientSpan;
    const uint8_t blue = 250 - (10 * column) / gradientSpan;
    lcd.drawFastVLine(x + column, y, height, rgb565(red, green, blue));
  }
}

void drawBackground() {
  lcd.fillScreen(COLOR_BACKGROUND);
  for (int16_t y = 8; y < SCREEN_HEIGHT; y += 8) {
    lcd.drawFastHLine(0, y, SCREEN_WIDTH, COLOR_GRID);
  }
  for (int16_t x = 16; x < SCREEN_WIDTH; x += 24) {
    lcd.drawFastVLine(x, 0, SCREEN_HEIGHT, COLOR_GRID);
  }
}

void drawBeveledPanel(int16_t x, int16_t y, int16_t width, int16_t height,
                      uint16_t fillColor) {
  lcd.fillRect(x, y, width, height, fillColor);
  lcd.drawRect(x, y, width, height, COLOR_BACKGROUND);
  lcd.drawRect(x + 2, y + 2, width - 4, height - 4, COLOR_BORDER);
  lcd.drawFastHLine(x + 1, y + 1, width - 2, COLOR_CYAN);
  lcd.drawFastVLine(x + 1, y + 1, height - 2, COLOR_CYAN);
  lcd.drawFastHLine(x + 1, y + height - 2, width - 2, COLOR_PURPLE);
  lcd.drawFastVLine(x + width - 2, y + 1, height - 2, COLOR_PURPLE);
}

void drawVibeLogo(int16_t x, int16_t y) {
  lcd.drawLine(x + 2, y + 1, x + 9, y + 15, COLOR_CYAN);
  lcd.drawLine(x + 9, y + 15, x + 16, y + 1, COLOR_CYAN);
  lcd.drawFastHLine(x, y + 8, 3, COLOR_PINK);
  lcd.drawFastHLine(x + 15, y + 8, 3, COLOR_PURPLE);
  lcd.drawLine(x + 6, y + 7, x + 9, y + 4, COLOR_PINK);
  lcd.drawLine(x + 9, y + 4, x + 12, y + 7, COLOR_PINK);
  lcd.drawLine(x + 12, y + 7, x + 9, y + 10, COLOR_PINK);
  lcd.drawLine(x + 9, y + 10, x + 6, y + 7, COLOR_PINK);
  lcd.fillRect(x + 8, y + 6, 3, 3, COLOR_TEXT);
  lcd.drawFastHLine(x + 6, y + 17, 7, COLOR_PURPLE);
}

void drawWindowChrome() {
  drawBackground();
  drawBeveledPanel(WINDOW_X, WINDOW_Y, WINDOW_WIDTH, WINDOW_HEIGHT,
                   COLOR_SURFACE);

  lcd.fillRect(WINDOW_X + 2, WINDOW_Y + 2, WINDOW_WIDTH - 4,
               WINDOW_HEIGHT - 4, COLOR_BACKGROUND);
  for (int16_t y = WINDOW_Y + 10; y < WINDOW_Y + WINDOW_HEIGHT - 4; y += 8) {
    lcd.drawFastHLine(WINDOW_X + 3, y, WINDOW_WIDTH - 6, COLOR_GRID);
  }
  for (int16_t x = WINDOW_X + 16; x < WINDOW_X + WINDOW_WIDTH - 4; x += 24) {
    lcd.drawFastVLine(x, WINDOW_Y + 3, WINDOW_HEIGHT - 6, COLOR_GRID);
  }
}

void drawBootScreen(const char* status, uint8_t progress) {
  const int16_t barX = 30;
  const int16_t barY = 194;
  const int16_t barWidth = 180;
  const int16_t barHeight = 14;
  if (!bootScreenDrawn) {
    drawBackground();
    drawBeveledPanel(12, 65, 216, 190, COLOR_SURFACE);

    drawVibeLogo(26, 77);
    lcd.setTextDatum(lgfx::middle_left);
    lcd.setTextColor(COLOR_CYAN);
    lcd.setTextSize(2);
    lcd.drawString("VIBE OS", 52, 86);
    lcd.setTextSize(1);
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString("SYSTEM STARTUP", 53, 103);
    lcd.drawFastHLine(28, 114, 184, COLOR_PURPLE);
    lcd.drawFastHLine(28, 115, 64, COLOR_CYAN);

    drawBeveledPanel(24, 122, 192, 48, COLOR_BACKGROUND);
    lcd.setTextColor(COLOR_PINK);
    lcd.drawString("CURRENT TASK", 33, 133);

    lcd.setTextColor(COLOR_CYAN);
    lcd.drawString("BOOT PROGRESS", 30, 183);

    lcd.drawRect(barX, barY, barWidth, barHeight, COLOR_CYAN);
    lcd.fillRect(barX + 2, barY + 2, barWidth - 4, barHeight - 4,
                 COLOR_BACKGROUND);

    lcd.drawFastHLine(28, 220, 184, COLOR_PURPLE);
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString("FIRMWARE", SCREEN_WIDTH / 2, 229);
    lcd.setTextColor(COLOR_TEXT);
    lcd.drawString(APP_VERSION, SCREEN_WIDTH / 2, 242);
    bootScreenDrawn = true;
  }

  if (strcmp(status, bootStatus) != 0) {
    lcd.fillRect(32, 142, 176, 21, COLOR_BACKGROUND);
    lcd.setTextDatum(lgfx::middle_left);
    lcd.setTextColor(COLOR_TEXT);
    lcd.setTextSize(1);
    lcd.drawString(status, 33, 153);
    copyText(bootStatus, sizeof(bootStatus), status);
  }

  const int16_t fillWidth = (barWidth - 4) * progress / 100;
  if (fillWidth > bootProgressWidth) {
    lcd.fillRect(barX + 2 + bootProgressWidth, barY + 2,
                 fillWidth - bootProgressWidth, barHeight - 4, COLOR_PINK);
  } else if (fillWidth < bootProgressWidth) {
    lcd.fillRect(barX + 2 + fillWidth, barY + 2,
                 bootProgressWidth - fillWidth, barHeight - 4,
                 COLOR_BACKGROUND);
  }
  bootProgressWidth = fillWidth;

  char progressText[5];
  snprintf(progressText, sizeof(progressText), "%u%%",
           static_cast<unsigned>(progress));
  lcd.fillRect(172, 174, 40, 18, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_right);
  lcd.setTextColor(COLOR_PINK);
  lcd.drawString(progressText, 210, 183);
}

void animateBootProgress(const char* status, uint8_t start, uint8_t end) {
  constexpr uint8_t PROGRESS_STEP = 5;
  constexpr uint16_t STEP_DELAY_MS = 225;
  constexpr uint16_t STAGE_PAUSE_MS = 180;
  for (uint16_t progress = start; progress < end;
       progress += PROGRESS_STEP) {
    drawBootScreen(status, progress);
    delay(STEP_DELAY_MS);
  }
  drawBootScreen(status, end);
  delay(STAGE_PAUSE_MS);
}

void drawTaskbar() {
  drawBeveledPanel(0, TASKBAR_Y, SCREEN_WIDTH, SCREEN_HEIGHT - TASKBAR_Y,
                   COLOR_SURFACE);
  drawBeveledPanel(START_BUTTON_X, START_BUTTON_Y, START_BUTTON_WIDTH,
                   START_BUTTON_HEIGHT,
                   startMenuOpen ? COLOR_PURPLE : COLOR_SURFACE);

  drawVibeLogo(START_BUTTON_X + 3, START_BUTTON_Y + 5);

  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_TEXT);
  lcd.setTextSize(1);
  lcd.drawString("START", START_BUTTON_X + 24,
                 START_BUTTON_Y + START_BUTTON_HEIGHT / 2);

  drawBeveledPanel(148, START_BUTTON_Y, 84, START_BUTTON_HEIGHT,
                   COLOR_SURFACE);
  const bool connected = WiFi.status() == WL_CONNECTED;
  const uint16_t statusColor = connected ? COLOR_CYAN : COLOR_PINK;
  lcd.fillCircle(158, START_BUTTON_Y + START_BUTTON_HEIGHT / 2, 3,
                 statusColor);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(connected ? "ONLINE" : (wifiConnectPending ? "CONNECT" : "OFFLINE"),
                 166, START_BUTTON_Y + 9);
}

void drawBackButton() {
  drawBeveledPanel(BACK_BUTTON_X, BACK_BUTTON_Y, BACK_BUTTON_WIDTH,
                   BACK_BUTTON_HEIGHT, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.setTextSize(1);
  lcd.drawString("< BACK", BACK_BUTTON_X + BACK_BUTTON_WIDTH / 2,
                 BACK_BUTTON_Y + BACK_BUTTON_HEIGHT / 2);
}

void calibrateTouchOnFirstBoot() {
  drawBackground();
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextSize(2);
  lcd.setTextColor(COLOR_PINK, COLOR_BACKGROUND);
  lcd.drawString("Touch setup", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 42);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);
  lcd.drawString("Touch and hold each target", SCREEN_WIDTH / 2,
                 SCREEN_HEIGHT / 2 - 10);
  lcd.drawString("until it moves to the next corner.", SCREEN_WIDTH / 2,
                 SCREEN_HEIGHT / 2 + 8);
  lcd.drawString("Calibration is saved on this device.", SCREEN_WIDTH / 2,
                 SCREEN_HEIGHT / 2 + 38);

  int32_t touchX;
  int32_t touchY;
  while (displayDevice.getTouch(&touchX, &touchY)) {
    delay(20);
  }

  uint16_t parameters[8];
  displayDevice.calibrateTouch(parameters, COLOR_CYAN, COLOR_BACKGROUND, 12);
  calibrationSaveFailed = !saveTouchCalibration(parameters);
}

void drawSettingsHeader(const char* title) {
  drawWindowChrome();
  drawBackButton();
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.setTextSize(strlen(title) > 10 ? 1 : 2);
  lcd.drawString(title, SCREEN_WIDTH / 2, 55);
}

int16_t brightnessHandleX() {
  const int16_t range = BRIGHTNESS_SLIDER_WIDTH - 1;
  const uint16_t brightnessRange = MAX_BRIGHTNESS - MIN_BRIGHTNESS;
  return BRIGHTNESS_SLIDER_X +
         (static_cast<int32_t>(displayBrightness - MIN_BRIGHTNESS) * range +
          brightnessRange / 2) /
             brightnessRange;
}

void drawSettingsRow(int16_t y, int16_t height, const char* title,
                     const char* subtitle) {
  drawBeveledPanel(CARD_X, y, CARD_WIDTH, height, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(title, CARD_X + 10, y + 12);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(subtitle, CARD_X + 10, y + height - 11);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(">", CARD_X + CARD_WIDTH - 14, y + height / 2);
}

void drawBrightnessControl() {
  drawBeveledPanel(CARD_X, SETTINGS_BRIGHTNESS_Y, CARD_WIDTH,
                   SETTINGS_BRIGHTNESS_HEIGHT, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_TEXT);
  lcd.setTextSize(1);
  lcd.drawString("DISPLAY BRIGHTNESS", CARD_X + 10,
                 SETTINGS_BRIGHTNESS_Y + 12);
  const unsigned percentage =
      static_cast<unsigned>(displayBrightness) * 100U / MAX_BRIGHTNESS;
  char brightnessText[5];
  snprintf(brightnessText, sizeof(brightnessText), "%u%%", percentage);
  lcd.setTextDatum(lgfx::middle_right);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(brightnessText, CARD_X + CARD_WIDTH - 10,
                 SETTINGS_BRIGHTNESS_Y + 12);

  const int16_t trackY = BRIGHTNESS_SLIDER_Y;
  lcd.fillRect(BRIGHTNESS_SLIDER_X, trackY - 3, BRIGHTNESS_SLIDER_WIDTH, 6,
               COLOR_BORDER);
  const int16_t filledWidth =
      max<int16_t>(0, brightnessHandleX() - BRIGHTNESS_SLIDER_X - 1);
  if (filledWidth > 0) {
    lcd.fillRect(BRIGHTNESS_SLIDER_X + 1, trackY - 2, filledWidth, 4,
                 COLOR_CYAN);
  }
  lcd.fillCircle(brightnessHandleX(), trackY, 6, COLOR_TEXT);
  lcd.drawCircle(brightnessHandleX(), trackY, 6, COLOR_CYAN);
}

void drawSettingsMain() {
  drawSettingsHeader(settingsMenuPage == 0 ? "SETTINGS 1/2" : "SETTINGS 2/2");
  if (settingsMenuPage == 0) {
    drawBrightnessControl();
    drawSettingsRow(SETTINGS_POWER_Y, SETTINGS_POWER_HEIGHT, "POWER SETTINGS",
                    "Screen sleep and dimmer");

    const String connectedSsid =
        WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String();
    const char* wifiSubtitle =
        WiFi.status() == WL_CONNECTED
            ? connectedSsid.c_str()
            : (hasSavedWifi ? wifiMessage : "No saved network");
    drawSettingsRow(SETTINGS_WIFI_Y, SETTINGS_WIFI_HEIGHT, "WI-FI",
                    wifiSubtitle);
    drawSettingsRow(SETTINGS_SD_Y, SETTINGS_SD_HEIGHT, "SD CARD",
                    sdCardAvailable
                        ? "Mounted - view space and eject"
                        : (sdCardEjected ? "Ejected - tap to remount"
                                         : "Not mounted - tap for options"));
  } else {
    drawSettingsRow(SETTINGS_TOUCH_Y, SETTINGS_TOUCH_HEIGHT, "TOUCHSCREEN",
                    "Tap to recalibrate");
    drawSettingsRow(SETTINGS_SYSTEM_Y, SETTINGS_SYSTEM_HEIGHT,
                    "SYSTEM INFORMATION", "Version, uptime, memory");
    drawSettingsRow(SETTINGS_RESET_Y, SETTINGS_RESET_HEIGHT,
                    "RESTORE DEFAULTS", "Clear saved settings");
    drawSettingsRow(SETTINGS_FIRMWARE_Y, SETTINGS_FIRMWARE_HEIGHT,
                    "FIRMWARE UPDATE", "Install update from SD card");
  }
  drawBeveledPanel(CARD_X, SETTINGS_PAGE_BUTTON_Y, CARD_WIDTH,
                   SETTINGS_PAGE_BUTTON_HEIGHT, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(settingsMenuPage == 0 ? "MORE SETTINGS >" : "< SETTINGS 1/2",
                 SCREEN_WIDTH / 2,
                 SETTINGS_PAGE_BUTTON_Y + SETTINGS_PAGE_BUTTON_HEIGHT / 2);

  if (settingsStorageFailed || calibrationSaveFailed) {
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(COLOR_WARNING);
    lcd.drawString(settingsStorageFailed ? "SETTINGS STORAGE FAILED"
                                         : "CALIBRATION SAVE FAILED",
                   SCREEN_WIDTH / 2, 275);
  }
  drawTaskbar();
  if (sdFormatPromptPending) {
    drawSdFormatPrompt();
  }
}

void drawPowerDropdown() {
  static constexpr uint16_t TIMEOUT_OPTIONS[] = {1, 5, 15, 30, 60};
  drawBeveledPanel(POWER_DROPDOWN_X, POWER_DROPDOWN_Y, POWER_DROPDOWN_WIDTH,
                   POWER_DROPDOWN_HEIGHT, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("SELECT IDLE TIME", SCREEN_WIDTH / 2,
                 POWER_DROPDOWN_Y + 16);

  const uint16_t selectedTimeout =
      powerDropdown == PowerDropdown::Sleep ? sleepTimeoutMinutes
                                             : dimTimeoutMinutes;
  for (size_t i = 0; i < sizeof(TIMEOUT_OPTIONS) / sizeof(TIMEOUT_OPTIONS[0]);
       ++i) {
    const int16_t itemY =
        POWER_DROPDOWN_ITEMS_Y +
        i * (POWER_DROPDOWN_ITEM_HEIGHT + POWER_DROPDOWN_ITEM_GAP);
    const bool selected = TIMEOUT_OPTIONS[i] == selectedTimeout;
    drawBeveledPanel(POWER_DROPDOWN_X + 10, itemY,
                     POWER_DROPDOWN_WIDTH - 20, POWER_DROPDOWN_ITEM_HEIGHT,
                     selected ? COLOR_BORDER : COLOR_SURFACE);
    char optionLabel[20];
    snprintf(optionLabel, sizeof(optionLabel), "%u MINUTE%s",
             static_cast<unsigned>(TIMEOUT_OPTIONS[i]),
             TIMEOUT_OPTIONS[i] == 1 ? "" : "S");
    lcd.setTextColor(selected ? COLOR_CYAN : COLOR_TEXT);
    lcd.drawString(optionLabel, SCREEN_WIDTH / 2,
                   itemY + POWER_DROPDOWN_ITEM_HEIGHT / 2);
  }
}

void drawPowerSettings() {
  drawSettingsHeader("POWER SETTINGS");
  drawBeveledPanel(CARD_X, 82, CARD_WIDTH, 64, COLOR_SURFACE);
  drawBeveledPanel(CARD_X, 158, CARD_WIDTH, 64, COLOR_SURFACE);

  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString("SCREEN SLEEP", CARD_X + 10, 98);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString("Backlight off when idle", CARD_X + 10, 122);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString("SCREEN DIMMER", CARD_X + 10, 174);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString("Lowers brightness", CARD_X + 10, 198);

  drawBeveledPanel(122, 102, 92, 28, COLOR_SURFACE);
  drawBeveledPanel(122, 178, 92, 28, COLOR_SURFACE);
  char sleepLabel[20];
  char dimLabel[20];
  snprintf(sleepLabel, sizeof(sleepLabel), "%u %s >",
           static_cast<unsigned>(sleepTimeoutMinutes),
           sleepTimeoutMinutes == 1 ? "MINUTE" : "MINUTES");
  snprintf(dimLabel, sizeof(dimLabel), "%u %s >",
           static_cast<unsigned>(dimTimeoutMinutes),
           dimTimeoutMinutes == 1 ? "MINUTE" : "MINUTES");
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(sleepLabel, 168, 116);
  lcd.drawString(dimLabel, 168, 192);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString("Dim level: 25% of set brightness", SCREEN_WIDTH / 2, 242);
  if (settingsStorageFailed) {
    lcd.setTextColor(COLOR_WARNING);
    lcd.drawString("POWER SETTINGS COULD NOT BE SAVED", SCREEN_WIDTH / 2,
                   264);
  }
  drawTaskbar();
  if (powerDropdown != PowerDropdown::None) {
    drawPowerDropdown();
  }
}

void drawWifiManagement() {
  drawSettingsHeader("WI-FI SETTINGS");
  drawBeveledPanel(CARD_X, 76, CARD_WIDTH, 50, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(WiFi.status() == WL_CONNECTED ? "CONNECTED" : "NOT CONNECTED",
                 CARD_X + 10, 91);
  lcd.setTextColor(COLOR_MUTED);
  if (WiFi.status() == WL_CONNECTED) {
    const String connectedSsid = WiFi.SSID();
    lcd.drawString(connectedSsid.c_str(), CARD_X + 10, 111);
  } else {
    lcd.drawString(hasSavedWifi ? wifiMessage : "No saved network",
                   CARD_X + 10, 111);
  }

  const int16_t buttonY[] = {136, 176, 216};
  const char* buttonLabels[] = {"RECONNECT", "FORGET SAVED NETWORK",
                                "CHOOSE NETWORK"};
  for (size_t i = 0; i < 3; ++i) {
    drawBeveledPanel(CARD_X, buttonY[i], CARD_WIDTH, 32, COLOR_SURFACE);
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(i == 1 ? COLOR_WARNING : COLOR_CYAN);
    lcd.drawString(buttonLabels[i], SCREEN_WIDTH / 2, buttonY[i] + 16);
  }
  drawTaskbar();
}

void drawSdInformation() {
  drawSettingsHeader("SD CARD");
  drawBeveledPanel(CARD_X, 76, CARD_WIDTH, 70, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(sdCardAvailable ? "STATUS: MOUNTED"
                                : (sdCardEjected ? "STATUS: EJECTED"
                                                 : "STATUS: NOT MOUNTED"),
                 CARD_X + 10, 92);
  if (sdCardAvailable) {
    char capacityText[28];
    char freeText[28];
    const uint64_t capacityMb = SD.totalBytes() / (1024U * 1024U);
    const uint64_t freeMb =
        (SD.totalBytes() > SD.usedBytes() ? SD.totalBytes() - SD.usedBytes()
                                          : 0) /
        (1024U * 1024U);
    snprintf(capacityText, sizeof(capacityText), "Capacity: %llu MB",
             static_cast<unsigned long long>(capacityMb));
    snprintf(freeText, sizeof(freeText), "Free: %llu MB",
             static_cast<unsigned long long>(freeMb));
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString(capacityText, CARD_X + 10, 112);
    lcd.drawString(freeText, CARD_X + 10, 132);
  } else {
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString(sdFormatFailed ? "Last format attempt failed"
                                  : "Insert card and tap remount",
                   CARD_X + 10, 120);
  }

  drawBeveledPanel(CARD_X, 156, CARD_WIDTH, 34, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(sdCardAvailable ? COLOR_WARNING : COLOR_CYAN);
  lcd.drawString(sdCardAvailable ? "EJECT CARD" : "REMOUNT CARD",
                 SCREEN_WIDTH / 2, 173);
  drawBeveledPanel(CARD_X, 200, CARD_WIDTH, 34, COLOR_SURFACE);
  lcd.setTextColor(COLOR_WARNING);
  lcd.drawString("FORMAT SD CARD", SCREEN_WIDTH / 2, 217);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString("Formatting erases all data", SCREEN_WIDTH / 2, 252);
  drawTaskbar();
  if (sdFormatPromptPending) {
    drawSdFormatPrompt();
  }
}

void drawSystemInformation() {
  drawSettingsHeader("SYSTEM INFO");
  drawBeveledPanel(CARD_X, 76, CARD_WIDTH, 116, COLOR_SURFACE);
  char uptimeText[32];
  const uint32_t uptimeSeconds = millis() / 1000;
  snprintf(uptimeText, sizeof(uptimeText), "Uptime: %lu min %lu sec",
           static_cast<unsigned long>(uptimeSeconds / 60),
           static_cast<unsigned long>(uptimeSeconds % 60));
  char memoryText[32];
  snprintf(memoryText, sizeof(memoryText), "Free heap: %lu KB",
           static_cast<unsigned long>(ESP.getFreeHeap() / 1024));
  char versionText[32];
  snprintf(versionText, sizeof(versionText), "Firmware: %s", APP_VERSION);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(versionText, CARD_X + 10, 96);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(uptimeText, CARD_X + 10, 122);
  lcd.drawString(memoryText, CARD_X + 10, 148);
  char cpuText[28];
  snprintf(cpuText, sizeof(cpuText), "CPU: %u MHz",
           static_cast<unsigned>(ESP.getCpuFreqMHz()));
  lcd.drawString(cpuText, CARD_X + 10, 174);
  drawTaskbar();
}

void drawRestoreDefaults() {
  drawSettingsHeader("RESTORE DEFAULTS");
  drawBeveledPanel(CARD_X, 82, CARD_WIDTH, 100, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_WARNING);
  lcd.drawString("CLEAR SAVED SETTINGS?", SCREEN_WIDTH / 2, 104);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString("Wi-Fi, display power, and touch", SCREEN_WIDTH / 2, 132);
  lcd.drawString("calibration settings will reset.", SCREEN_WIDTH / 2, 150);
  lcd.drawString("Device restarts to recalibrate.", SCREEN_WIDTH / 2, 168);
  drawBeveledPanel(CARD_X, 196, CARD_WIDTH, 32, COLOR_SURFACE);
  lcd.setTextColor(COLOR_WARNING);
  lcd.drawString("RESTORE AND RESTART", SCREEN_WIDTH / 2, 212);
  drawBeveledPanel(CARD_X, 236, CARD_WIDTH, 32, COLOR_SURFACE);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("CANCEL", SCREEN_WIDTH / 2, 252);
  if (restoreDefaultsFailed) {
    lcd.setTextColor(COLOR_WARNING);
    lcd.drawString("COULD NOT CLEAR ALL SETTINGS", SCREEN_WIDTH / 2, 275);
  }
  drawTaskbar();
}

void drawFirmwareUpdatePrompt() {
  drawBeveledPanel(20, 84, 200, 156, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_WARNING);
  lcd.drawString("INSTALL FIRMWARE UPDATE?", SCREEN_WIDTH / 2, 107);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString("The current system will be", SCREEN_WIDTH / 2, 132);
  lcd.drawString("replaced and the device rebooted.", SCREEN_WIDTH / 2, 150);
  lcd.drawString("Only install trusted images.", SCREEN_WIDTH / 2, 168);
  drawBeveledPanel(30, 190, 82, 32, COLOR_SURFACE);
  drawBeveledPanel(128, 190, 82, 32, COLOR_SURFACE);
  lcd.setTextColor(COLOR_WARNING);
  lcd.drawString("INSTALL", 71, 206);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("CANCEL", 169, 206);
}

void drawFirmwareUpdate() {
  drawSettingsHeader("FIRMWARE UPDATE");
  drawBeveledPanel(CARD_X, 78, CARD_WIDTH, 86, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_TEXT);

  File image = sdCardAvailable ? openFirmwareImage() : File();
  const bool imageAvailable = image && !image.isDirectory();
  if (imageAvailable) {
    char imageInfo[36];
    snprintf(imageInfo, sizeof(imageInfo), "Update image: %lu KB",
             static_cast<unsigned long>(image.size() / 1024));
    lcd.drawString("UPDATE IMAGE FOUND", SCREEN_WIDTH / 2, 98);
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString(imageInfo, SCREEN_WIDTH / 2, 120);
    const char* imageName = image.name();
    const char* nameStart = strrchr(imageName, '/');
    lcd.drawString(nameStart == nullptr ? imageName : nameStart + 1,
                   SCREEN_WIDTH / 2, 142);
  } else {
    lcd.drawString(sdCardAvailable ? "NO UPDATE IMAGE FOUND"
                                  : "SD CARD NOT MOUNTED",
                   SCREEN_WIDTH / 2, 102);
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString("Place update*.bin in /Updates", SCREEN_WIDTH / 2, 126);
    lcd.drawString("Highest stable version selected", SCREEN_WIDTH / 2, 146);
  }
  image.close();

  drawBeveledPanel(CARD_X, 178, CARD_WIDTH, 36, COLOR_SURFACE);
  lcd.setTextColor(imageAvailable ? COLOR_CYAN : COLOR_MUTED);
  lcd.drawString("INSTALL FIRMWARE", SCREEN_WIDTH / 2, 196);
  lcd.setTextColor(COLOR_WARNING);
  lcd.drawString("Installing replaces the current OS", SCREEN_WIDTH / 2, 238);
  if (firmwareUpdateFailed) {
    lcd.setTextColor(COLOR_WARNING);
    lcd.drawString(firmwareUpdateMessage, SCREEN_WIDTH / 2, 258);
  }
  drawTaskbar();
  if (firmwareUpdateConfirmPending) {
    drawFirmwareUpdatePrompt();
  }
}

void drawFirmwareUpdateProgress() {
  drawWindowChrome();
  drawBackButton();
  drawBeveledPanel(16, 88, 208, 144, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("INSTALLING FIRMWARE", SCREEN_WIDTH / 2, 112);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString("Do not remove the SD card", SCREEN_WIDTH / 2, 137);
  lcd.drawRect(32, 158, 176, 14, COLOR_CYAN);
  lcd.fillRect(34, 160, 172, 10, COLOR_BACKGROUND);
  lcd.fillRect(34, 160, 0, 10, COLOR_PINK);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString("0%", SCREEN_WIDTH / 2, 190);
  drawTaskbar();
}

void updateFirmwareProgress(size_t completed, size_t total) {
  if (total == 0) {
    return;
  }
  const uint32_t width = static_cast<uint32_t>(completed) * 172U / total;
  if (width > firmwareUpdateBytes) {
    lcd.fillRect(34 + firmwareUpdateBytes, 160, width - firmwareUpdateBytes,
                 10, COLOR_PINK);
    firmwareUpdateBytes = width;
  }
  char progressText[8];
  snprintf(progressText, sizeof(progressText), "%u%%",
           static_cast<unsigned>(completed * 100U / total));
  lcd.fillRect(84, 180, 72, 20, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(progressText, SCREEN_WIDTH / 2, 190);
}

bool installFirmwareFromSd() {
  firmwareUpdateMessage[0] = '\0';
  File image = openFirmwareImage();
  if (!image || image.isDirectory() || image.size() == 0) {
    image.close();
    copyText(firmwareUpdateMessage, sizeof(firmwareUpdateMessage),
             "Update image is missing or empty");
    Serial.println(firmwareUpdateMessage);
    return false;
  }

  const size_t imageSize = image.size();
  firmwareUpdateBytes = 0;
  if (!Update.begin(imageSize, U_FLASH)) {
    Update.printError(Serial);
    copyText(firmwareUpdateMessage, sizeof(firmwareUpdateMessage),
             Update.errorString());
    image.close();
    return false;
  }

  drawFirmwareUpdateProgress();
  Update.onProgress(updateFirmwareProgress);
  const size_t bytesWritten = Update.writeStream(image);
  image.close();
  if (bytesWritten != imageSize || Update.hasError()) {
    Update.printError(Serial);
    copyText(firmwareUpdateMessage, sizeof(firmwareUpdateMessage),
             bytesWritten != imageSize ? "Firmware image read was incomplete"
                                       : Update.errorString());
    Update.abort();
    return false;
  }

  if (!Update.end(false)) {
    Update.printError(Serial);
    copyText(firmwareUpdateMessage, sizeof(firmwareUpdateMessage),
             Update.errorString());
    return false;
  }

  drawSdFormatStatus("UPDATE COMPLETE", "REBOOTING DEVICE");
  delay(750);
  ESP.restart();
  return true;
}

enum class LauncherCategoryIcon {
  Letter,
  Network,
  Code,
  Folder,
  Gamepad,
  Media,
  Tools,
  System,
  Settings,
};

struct LauncherCategory {
  char name[sizeof(ModuleInfo::category)];
  char icon[2];
  uint16_t accent;
  LauncherCategoryIcon iconKind;
};

bool categoryNamesEqual(const char* first, const char* second) {
  while (*first != '\0' && *second != '\0') {
    if (tolower(static_cast<unsigned char>(*first)) !=
        tolower(static_cast<unsigned char>(*second))) {
      return false;
    }
    ++first;
    ++second;
  }
  return *first == '\0' && *second == '\0';
}

LauncherCategoryIcon launcherCategoryIconFor(const char* category) {
  if (categoryNamesEqual(category, networkCategory.name)) {
    return LauncherCategoryIcon::Network;
  }
  if (categoryNamesEqual(category, "Examples")) {
    return LauncherCategoryIcon::Code;
  }
  if (categoryNamesEqual(category, "Other")) {
    return LauncherCategoryIcon::Folder;
  }
  if (categoryNamesEqual(category, "Games")) {
    return LauncherCategoryIcon::Gamepad;
  }
  if (categoryNamesEqual(category, "Media")) {
    return LauncherCategoryIcon::Media;
  }
  if (categoryNamesEqual(category, "Tools") ||
      categoryNamesEqual(category, "Utilities")) {
    return LauncherCategoryIcon::Tools;
  }
  if (categoryNamesEqual(category, "System")) {
    return LauncherCategoryIcon::System;
  }
  if (categoryNamesEqual(category, "Settings")) {
    return LauncherCategoryIcon::Settings;
  }
  return LauncherCategoryIcon::Letter;
}

size_t getLauncherCategories(LauncherCategory* categories, size_t capacity) {
  size_t count = 0;
  if (capacity > 0) {
    copyText(categories[0].name, sizeof(categories[0].name),
             networkCategory.name);
    copyText(categories[0].icon, sizeof(categories[0].icon),
             networkCategory.icon);
    categories[0].accent = networkCategory.accent;
    categories[0].iconKind = LauncherCategoryIcon::Network;
    count = 1;
  }

  for (size_t moduleIndex = 0;
       moduleIndex < moduleRuntime.count() && count < capacity;
       ++moduleIndex) {
    const ModuleInfo* module = moduleRuntime.moduleAt(moduleIndex);
    if (module == nullptr) {
      continue;
    }
    bool categoryExists = false;
    for (size_t categoryIndex = 0; categoryIndex < count; ++categoryIndex) {
      if (categoryNamesEqual(categories[categoryIndex].name,
                             module->category)) {
        categoryExists = true;
        break;
      }
    }
    if (!categoryExists) {
      copyText(categories[count].name, sizeof(categories[count].name),
               module->category);
      categories[count].icon[0] =
          static_cast<char>(toupper(static_cast<unsigned char>(
              module->category[0])));
      categories[count].icon[1] = '\0';
      categories[count].accent = CATEGORY_ACCENTS[count - 1];
      categories[count].iconKind =
          launcherCategoryIconFor(module->category);
      ++count;
    }
  }
  return count;
}

size_t categoryAppCount(const char* category) {
  size_t count = 0;
  if (categoryNamesEqual(category, networkCategory.name)) {
    count += networkAppCount;
  }
  for (size_t moduleIndex = 0; moduleIndex < moduleRuntime.count();
       ++moduleIndex) {
    const ModuleInfo* module = moduleRuntime.moduleAt(moduleIndex);
    if (module != nullptr &&
        categoryNamesEqual(category, module->category)) {
      ++count;
    }
  }
  return count;
}

bool categoryAppAt(const char* category, size_t index,
                   const AppInfo** builtInApp, size_t* moduleIndex) {
  *builtInApp = nullptr;
  if (categoryNamesEqual(category, networkCategory.name)) {
    if (index < networkAppCount) {
      *builtInApp = &networkApps[index];
      return true;
    }
    index -= networkAppCount;
  }

  for (size_t candidateIndex = 0; candidateIndex < moduleRuntime.count();
       ++candidateIndex) {
    const ModuleInfo* module = moduleRuntime.moduleAt(candidateIndex);
    if (module == nullptr ||
        !categoryNamesEqual(category, module->category)) {
      continue;
    }
    if (index == 0) {
      *moduleIndex = candidateIndex;
      return true;
    }
    --index;
  }
  return false;
}

void drawCategoryAppRow(const char* name, const char* summary,
                        const char* icon, uint16_t accent, int16_t y) {
  const int16_t x = WINDOW_X + 8;
  const int16_t width = MENU_WIDTH - 16;
  drawBeveledPanel(x, y, width, CATEGORY_MENU_ROW_HEIGHT, COLOR_SURFACE);
  drawBeveledPanel(x + 5, y + 6, 22, 22, accent);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_TEXT);
  lcd.setTextSize(1);
  lcd.drawString(icon, x + 16, y + CATEGORY_MENU_ROW_HEIGHT / 2);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(name, x + 34, y + 12);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(summary, x + 34, y + 25);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(">", x + width - 12, y + CATEGORY_MENU_ROW_HEIGHT / 2);
}

void drawCategoryMenu() {
  drawStartMenuFrame(CATEGORY_MENU_Y, CATEGORY_MENU_HEIGHT, selectedCategory);
  const int16_t itemX = WINDOW_X + 8;
  const int16_t itemWidth = MENU_WIDTH - 16;
  drawBeveledPanel(itemX, CATEGORY_MENU_BACK_Y, itemWidth, 26, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_CYAN);
  lcd.setTextSize(1);
  lcd.drawString("< CATEGORIES", itemX + 10, CATEGORY_MENU_BACK_Y + 13);

  const size_t appCount = categoryAppCount(selectedCategory);
  const size_t pageCount =
      appCount > 0
          ? (appCount + CATEGORY_APPS_PER_PAGE - 1) /
                CATEGORY_APPS_PER_PAGE
          : 1;
  for (size_t row = 0; row < CATEGORY_APPS_PER_PAGE; ++row) {
    const size_t index = categoryMenuPage * CATEGORY_APPS_PER_PAGE + row;
    const int16_t y =
        CATEGORY_MENU_ROW_Y +
        row * (CATEGORY_MENU_ROW_HEIGHT + CATEGORY_MENU_ROW_GAP);
    if (index >= appCount) {
      if (row == 0 && appCount == 0) {
        drawBeveledPanel(itemX, y, itemWidth, CATEGORY_MENU_ROW_HEIGHT,
                         COLOR_SURFACE);
        lcd.setTextDatum(lgfx::middle_center);
        lcd.setTextColor(COLOR_MUTED);
        lcd.drawString("No applications", SCREEN_WIDTH / 2,
                       y + CATEGORY_MENU_ROW_HEIGHT / 2);
      }
      continue;
    }
    const AppInfo* builtInApp;
    size_t moduleIndex = 0;
    if (categoryAppAt(selectedCategory, index, &builtInApp, &moduleIndex)) {
      if (builtInApp != nullptr) {
        drawCategoryAppRow(builtInApp->name, builtInApp->summary,
                           builtInApp->icon, builtInApp->accent, y);
      } else {
        const ModuleInfo* module = moduleRuntime.moduleAt(moduleIndex);
        if (module != nullptr) {
          drawCategoryAppRow(module->name, module->summary, module->icon,
                             moduleAppHost.accent, y);
        }
      }
    }
  }

  drawBeveledPanel(itemX, CATEGORY_MENU_PAGER_Y, 48,
                   CATEGORY_MENU_PAGER_HEIGHT, COLOR_SURFACE);
  drawBeveledPanel(itemX + 54, CATEGORY_MENU_PAGER_Y, 100,
                   CATEGORY_MENU_PAGER_HEIGHT, COLOR_SURFACE);
  drawBeveledPanel(itemX + 160, CATEGORY_MENU_PAGER_Y, 48,
                   CATEGORY_MENU_PAGER_HEIGHT, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("<", itemX + 24, CATEGORY_MENU_PAGER_Y + 14);
  lcd.drawString(">", itemX + 184, CATEGORY_MENU_PAGER_Y + 14);
  char pageLabel[16];
  snprintf(pageLabel, sizeof(pageLabel), "%u/%u",
           static_cast<unsigned>(categoryMenuPage + 1),
           static_cast<unsigned>(pageCount));
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(pageLabel, itemX + 104, CATEGORY_MENU_PAGER_Y + 14);
}

void drawWifiNetworks() {
  drawSettingsHeader("WI-FI NETWORKS");
  drawBeveledPanel(CARD_X, WIFI_STATUS_Y, CARD_WIDTH, WIFI_STATUS_HEIGHT,
                   COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_MUTED);
  lcd.setTextSize(1);
  lcd.drawString(wifiMessage, CARD_X + 8, WIFI_STATUS_Y + 15);

  const size_t pageCount =
      scannedNetworkCount > 0
          ? (scannedNetworkCount + WIFI_NETWORKS_PER_PAGE - 1) /
                WIFI_NETWORKS_PER_PAGE
          : 1;
  const size_t firstNetwork = wifiNetworkPage * WIFI_NETWORKS_PER_PAGE;
  for (size_t row = 0; row < WIFI_NETWORKS_PER_PAGE; ++row) {
    const size_t networkIndex = firstNetwork + row;
    const int16_t rowY =
        WIFI_NETWORKS_Y + row * (WIFI_NETWORK_ROW_HEIGHT + WIFI_NETWORK_ROW_GAP);
    drawBeveledPanel(CARD_X, rowY, CARD_WIDTH, WIFI_NETWORK_ROW_HEIGHT,
                     COLOR_SURFACE);
    if (networkIndex >= static_cast<size_t>(scannedNetworkCount)) {
      if (row == 0 && scannedNetworkCount == 0) {
        lcd.setTextDatum(lgfx::middle_center);
        lcd.setTextColor(COLOR_MUTED);
        lcd.drawString("No networks found", SCREEN_WIDTH / 2,
                       rowY + WIFI_NETWORK_ROW_HEIGHT / 2);
      }
      continue;
    }

    const String ssid = WiFi.SSID(networkIndex);
    lcd.setTextDatum(lgfx::middle_left);
    lcd.setTextColor(COLOR_TEXT);
    lcd.drawString(ssid.c_str(), CARD_X + 8,
                   rowY + WIFI_NETWORK_ROW_HEIGHT / 2);
    lcd.setTextDatum(lgfx::middle_right);
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString(WiFi.encryptionType(networkIndex) == WIFI_AUTH_OPEN
                       ? "OPEN"
                       : "LOCK",
                   CARD_X + CARD_WIDTH - 8,
                   rowY + WIFI_NETWORK_ROW_HEIGHT / 2);
  }

  drawBeveledPanel(14, WIFI_CONTROLS_Y, 60, 26, COLOR_SURFACE);
  drawBeveledPanel(80, WIFI_CONTROLS_Y, 42, 26, COLOR_SURFACE);
  drawBeveledPanel(166, WIFI_CONTROLS_Y, 60, 26, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("SCAN", 44, WIFI_CONTROLS_Y + 13);
  lcd.drawString("<", 101, WIFI_CONTROLS_Y + 13);
  lcd.drawString(">", 196, WIFI_CONTROLS_Y + 13);
  char pageText[8];
  snprintf(pageText, sizeof(pageText), "%u/%u",
           static_cast<unsigned>(wifiNetworkPage + 1),
           static_cast<unsigned>(pageCount));
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(pageText, 144, WIFI_CONTROLS_Y + 13);
  drawTaskbar();
}

void drawKeyboardKey(int16_t x, int16_t y, int16_t width, char key) {
  drawBeveledPanel(x, y, width, WIFI_KEY_HEIGHT, COLOR_SURFACE);
  char label[2] = {key, '\0'};
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_TEXT);
  lcd.setTextSize(1);
  lcd.drawString(label, x + width / 2, y + WIFI_KEY_HEIGHT / 2);
}

void drawWifiPassword() {
  drawSettingsHeader("WI-FI PASSWORD");
  drawBeveledPanel(CARD_X, 76, CARD_WIDTH, 30, COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_MUTED);
  lcd.setTextSize(1);
  lcd.drawString(candidateSsid, CARD_X + 8, 91);

  drawBeveledPanel(CARD_X, 110, CARD_WIDTH, 22, COLOR_SURFACE);
  const size_t passwordLength = strlen(candidatePassword);
  char maskedPassword[24];
  const size_t maskedLength = passwordLength < 20 ? passwordLength : 20;
  memset(maskedPassword, '*', maskedLength);
  if (passwordLength > maskedLength && maskedLength <= sizeof(maskedPassword) - 4) {
    memcpy(maskedPassword + maskedLength, "...", 4);
  } else {
    maskedPassword[maskedLength] = '\0';
  }
  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(maskedPassword, CARD_X + 8, 121);

  static constexpr char DIGITS[] = "1234567890";
  static constexpr char LETTER_ROW_ONE[] = "qwertyuiop";
  static constexpr char LETTER_ROW_TWO[] = "asdfghjkl";
  static constexpr char LETTER_ROW_THREE[] = "zxcvbnm";
  static constexpr char SYMBOL_ROW_ONE[] = "!@#$%^&*()";
  static constexpr char SYMBOL_ROW_TWO[] = "-_+=[]{}\\|";
  static constexpr char SYMBOL_ROW_THREE[] = ";:'\",.<>/?`~";
  const char* rowOne = symbolKeyboard ? SYMBOL_ROW_ONE : LETTER_ROW_ONE;
  const char* rowTwo = symbolKeyboard ? SYMBOL_ROW_TWO : LETTER_ROW_TWO;
  const char* rowThree = symbolKeyboard ? SYMBOL_ROW_THREE : LETTER_ROW_THREE;

  for (size_t i = 0; i < 10; ++i) {
    drawKeyboardKey(10 + i * (WIFI_KEY_WIDTH + WIFI_KEY_GAP),
                    WIFI_PASSWORD_KEYS_Y, WIFI_KEY_WIDTH, DIGITS[i]);
    char key = rowOne[i];
    if (!symbolKeyboard && passwordUppercase) {
      key = static_cast<char>(toupper(static_cast<unsigned char>(key)));
    }
    drawKeyboardKey(10 + i * (WIFI_KEY_WIDTH + WIFI_KEY_GAP),
                    WIFI_PASSWORD_KEYS_Y + 27, WIFI_KEY_WIDTH, key);
  }

  const size_t secondRowLength = strlen(rowTwo);
  const int16_t secondRowWidth =
      secondRowLength * (WIFI_KEY_WIDTH + WIFI_KEY_GAP) - WIFI_KEY_GAP;
  int16_t secondRowX = (SCREEN_WIDTH - secondRowWidth) / 2;
  for (size_t i = 0; i < secondRowLength; ++i) {
    char key = rowTwo[i];
    if (!symbolKeyboard && passwordUppercase) {
      key = static_cast<char>(toupper(static_cast<unsigned char>(key)));
    }
    drawKeyboardKey(secondRowX + i * (WIFI_KEY_WIDTH + WIFI_KEY_GAP),
                    WIFI_PASSWORD_KEYS_Y + 54, WIFI_KEY_WIDTH, key);
  }

  const size_t thirdRowLength = strlen(rowThree);
  const int16_t thirdRowKeyWidth = symbolKeyboard ? 19 : WIFI_KEY_WIDTH;
  const int16_t thirdRowKeyGap = 1;
  const int16_t thirdRowWidth =
      thirdRowLength * (thirdRowKeyWidth + thirdRowKeyGap) -
      thirdRowKeyGap;
  const int16_t thirdRowX = (SCREEN_WIDTH - thirdRowWidth) / 2;
  for (size_t i = 0; i < thirdRowLength; ++i) {
    char key = rowThree[i];
    if (!symbolKeyboard && passwordUppercase) {
      key = static_cast<char>(toupper(static_cast<unsigned char>(key)));
    }
    drawKeyboardKey(thirdRowX + i * (thirdRowKeyWidth + thirdRowKeyGap),
                    WIFI_PASSWORD_KEYS_Y + 81, thirdRowKeyWidth, key);
  }

  const int16_t actionY = WIFI_PASSWORD_KEYS_Y + 108;
  const int16_t actionX[] = {12, 54, 92, 144, 180};
  const int16_t actionWidth[] = {38, 34, 48, 32, 48};
  const char* actionLabel[] = {symbolKeyboard ? "ABC" : "SYM",
                               symbolKeyboard ? "ABC" : "SHIFT", "SPACE",
                               "DEL", "JOIN"};
  for (size_t i = 0; i < 5; ++i) {
    drawBeveledPanel(actionX[i], actionY, actionWidth[i], 25, COLOR_SURFACE);
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(i == 4 ? COLOR_CYAN : COLOR_TEXT);
    lcd.drawString(actionLabel[i], actionX[i] + actionWidth[i] / 2,
                   actionY + 12);
  }

  drawTaskbar();
}

void scanWifiNetworks() {
  WiFi.scanDelete();
  const int16_t result = WiFi.scanNetworks();
  scannedNetworkCount = result > 0 ? result : 0;
  wifiNetworkPage = 0;
  if (result < 0) {
    copyText(wifiMessage, sizeof(wifiMessage), "Network scan failed");
  } else if (result == 0) {
    copyText(wifiMessage, sizeof(wifiMessage), "No networks found");
  } else {
    snprintf(wifiMessage, sizeof(wifiMessage), "%d networks found", result);
  }
}

void drawLauncherCategoryIcon(LauncherCategoryIcon iconKind,
                              const char* fallbackIcon, int16_t x, int16_t y,
                              int16_t size) {
  if (iconKind == LauncherCategoryIcon::Network) {
    const int16_t centerX = x + size / 2;
    const int16_t centerY = y + size / 2;
    lcd.drawLine(centerX, centerY, x + 7, y + 7, COLOR_BACKGROUND);
    lcd.drawLine(centerX, centerY, x + size - 7, y + 7, COLOR_BACKGROUND);
    lcd.drawLine(centerX, centerY, centerX, y + size - 6, COLOR_BACKGROUND);
    lcd.fillCircle(x + 7, y + 7, 3, COLOR_BACKGROUND);
    lcd.fillCircle(x + size - 7, y + 7, 3, COLOR_BACKGROUND);
    lcd.fillCircle(centerX, y + size - 6, 3, COLOR_BACKGROUND);
    lcd.fillCircle(centerX, centerY, 3, COLOR_TEXT);
  } else if (iconKind == LauncherCategoryIcon::Code) {
    lcd.drawLine(x + 8, y + 6, x + 5, y + size / 2, COLOR_BACKGROUND);
    lcd.drawLine(x + 5, y + size / 2, x + 8, y + size - 6,
                 COLOR_BACKGROUND);
    lcd.drawLine(x + size - 8, y + 6, x + size - 5, y + size / 2,
                 COLOR_BACKGROUND);
    lcd.drawLine(x + size - 5, y + size / 2, x + size - 8, y + size - 6,
                 COLOR_BACKGROUND);
    lcd.drawLine(x + size / 2 + 3, y + 5, x + size / 2 - 3, y + size - 5,
                 COLOR_TEXT);
  } else if (iconKind == LauncherCategoryIcon::Folder) {
    lcd.fillRect(x + 5, y + 9, size - 10, 11, COLOR_BACKGROUND);
    lcd.fillRect(x + 7, y + 6, 8, 4, COLOR_BACKGROUND);
    lcd.drawFastHLine(x + 7, y + 11, size - 14, COLOR_TEXT);
  } else if (iconKind == LauncherCategoryIcon::Gamepad) {
    lcd.drawRect(x + 4, y + 8, size - 8, 11, COLOR_BACKGROUND);
    lcd.drawFastHLine(x + 6, y + 13, 7, COLOR_BACKGROUND);
    lcd.drawFastVLine(x + 9, y + 10, 7, COLOR_BACKGROUND);
    lcd.fillCircle(x + size - 8, y + 11, 2, COLOR_TEXT);
    lcd.fillCircle(x + size - 6, y + 15, 2, COLOR_TEXT);
  } else if (iconKind == LauncherCategoryIcon::Media) {
    lcd.drawLine(x + 8, y + 6, x + 8, y + size - 6, COLOR_BACKGROUND);
    lcd.drawLine(x + 8, y + 6, x + size - 6, y + size / 2,
                 COLOR_BACKGROUND);
    lcd.drawLine(x + size - 6, y + size / 2, x + 8, y + size - 6,
                 COLOR_BACKGROUND);
  } else if (iconKind == LauncherCategoryIcon::Tools) {
    const int16_t centerX = x + size / 2;
    const int16_t centerY = y + size / 2;
    lcd.drawCircle(centerX, centerY, 6, COLOR_BACKGROUND);
    lcd.drawFastHLine(centerX - 10, centerY, 4, COLOR_BACKGROUND);
    lcd.drawFastHLine(centerX + 7, centerY, 4, COLOR_BACKGROUND);
    lcd.drawFastVLine(centerX, centerY - 10, 4, COLOR_BACKGROUND);
    lcd.drawFastVLine(centerX, centerY + 7, 4, COLOR_BACKGROUND);
    lcd.fillCircle(centerX, centerY, 2, COLOR_TEXT);
  } else if (iconKind == LauncherCategoryIcon::System) {
    lcd.drawRect(x + 5, y + 5, size - 10, 13, COLOR_BACKGROUND);
    lcd.drawFastHLine(x + 8, y + 8, size - 16, COLOR_TEXT);
    lcd.drawFastHLine(x + 8, y + 12, size - 16, COLOR_BACKGROUND);
    lcd.drawFastVLine(x + size / 2, y + 18, 3, COLOR_BACKGROUND);
    lcd.drawFastHLine(x + 9, y + 21, size - 18, COLOR_BACKGROUND);
  } else if (iconKind == LauncherCategoryIcon::Settings) {
    lcd.drawFastHLine(x + 5, y + 8, size - 10, COLOR_BACKGROUND);
    lcd.drawFastHLine(x + 5, y + size / 2, size - 10, COLOR_BACKGROUND);
    lcd.drawFastHLine(x + 5, y + size - 8, size - 10, COLOR_BACKGROUND);
    lcd.fillCircle(x + 10, y + 8, 2, COLOR_TEXT);
    lcd.fillCircle(x + size - 9, y + size / 2, 2, COLOR_TEXT);
    lcd.fillCircle(x + 13, y + size - 8, 2, COLOR_TEXT);
  } else {
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(COLOR_BACKGROUND);
    lcd.setTextSize(1);
    lcd.drawString(fallbackIcon, x + size / 2, y + size / 2);
  }
}

void drawLauncherCard(
    const AppInfo& entry, int16_t x, int16_t y, int16_t width, int16_t height,
    LauncherCategoryIcon categoryIcon = LauncherCategoryIcon::Letter) {
  drawBeveledPanel(x, y, width, height, COLOR_SURFACE);
  const int16_t iconSize = height >= 60 ? 30 : 26;
  const int16_t iconX = x + 10;
  const int16_t iconY = y + (height - iconSize) / 2;
  drawBeveledPanel(iconX, iconY, iconSize, iconSize, entry.accent);

  drawLauncherCategoryIcon(categoryIcon, entry.icon, iconX, iconY, iconSize);

  lcd.setTextDatum(lgfx::top_left);
  lcd.setTextColor(COLOR_TEXT, COLOR_SURFACE);
  lcd.drawString(entry.name, x + 50, y + height / 2 - 13);
  lcd.setTextColor(COLOR_MUTED, COLOR_SURFACE);
  lcd.drawString(entry.summary, x + 50, y + height / 2 + 4);

  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(">", x + width - 14, y + height / 2);
}

void drawStartMenuFrame(int16_t y, int16_t height, const char* title) {
  drawBeveledPanel(WINDOW_X, y, MENU_WIDTH, height, COLOR_SURFACE);
  drawWindowGradient(WINDOW_X + 2, y + 2, MENU_WIDTH - 4,
                     MENU_HEADER_HEIGHT);
  lcd.setTextDatum(lgfx::top_left);
  lcd.setTextColor(COLOR_TEXT);
  lcd.setTextSize(1);
  lcd.drawString(title, WINDOW_X + 10, y + 10);
}

void drawStartMenu() {
  if (!startMenuOpen) {
    return;
  }

  if (categoryMenuOpen) {
    drawCategoryMenu();
    return;
  }

  drawStartMenuFrame(ROOT_MENU_Y, ROOT_MENU_HEIGHT, "PROGRAMS");
  const int16_t menuItemX = WINDOW_X + 8;
  const int16_t menuItemWidth = MENU_WIDTH - 16;
  drawLauncherCard(settingsApp, menuItemX, ROOT_SETTINGS_Y, menuItemWidth,
                   ROOT_SETTINGS_HEIGHT, LauncherCategoryIcon::Settings);

  LauncherCategory categories[ModuleRuntime::MAX_MODULES + 1] = {};
  const size_t categoryCount =
      getLauncherCategories(categories, ModuleRuntime::MAX_MODULES + 1);
  const size_t pageCount =
      (categoryCount + ROOT_CATEGORIES_PER_PAGE - 1) /
      ROOT_CATEGORIES_PER_PAGE;
  for (size_t row = 0; row < ROOT_CATEGORIES_PER_PAGE; ++row) {
    const size_t index = rootCategoryPage * ROOT_CATEGORIES_PER_PAGE + row;
    if (index >= categoryCount) {
      continue;
    }
    const AppInfo categoryApp = {categories[index].name, "Browse applications",
                                 categories[index].icon,
                                 categories[index].accent};
    const int16_t y =
        ROOT_CATEGORY_TOP + row * (ROOT_CATEGORY_HEIGHT + ROOT_CATEGORY_GAP);
    drawLauncherCard(categoryApp, menuItemX, y, menuItemWidth,
                     ROOT_CATEGORY_HEIGHT, categories[index].iconKind);
  }

  if (pageCount > 1) {
    drawBeveledPanel(menuItemX, ROOT_CATEGORY_PAGER_Y, 48,
                     ROOT_CATEGORY_PAGER_HEIGHT, COLOR_SURFACE);
    drawBeveledPanel(menuItemX + 54, ROOT_CATEGORY_PAGER_Y, 100,
                     ROOT_CATEGORY_PAGER_HEIGHT, COLOR_SURFACE);
    drawBeveledPanel(menuItemX + 160, ROOT_CATEGORY_PAGER_Y, 48,
                     ROOT_CATEGORY_PAGER_HEIGHT, COLOR_SURFACE);
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(COLOR_CYAN);
    lcd.drawString("<", menuItemX + 24, ROOT_CATEGORY_PAGER_Y + 10);
    lcd.drawString(">", menuItemX + 184, ROOT_CATEGORY_PAGER_Y + 10);
    char pageLabel[16];
    snprintf(pageLabel, sizeof(pageLabel), "%u/%u",
             static_cast<unsigned>(rootCategoryPage + 1),
             static_cast<unsigned>(pageCount));
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString(pageLabel, menuItemX + 104, ROOT_CATEGORY_PAGER_Y + 10);
  }
}

void drawHome() {
  drawWindowChrome();

  const int16_t panelX = WINDOW_X + 20;
  const int16_t panelY = WINDOW_Y + 42;
  const int16_t panelWidth = WINDOW_WIDTH - 40;
  drawBeveledPanel(panelX, panelY, panelWidth, 112, COLOR_SURFACE);

  const int16_t logoX = SCREEN_WIDTH / 2 - 9;
  const int16_t logoY = panelY + 14;
  drawVibeLogo(logoX, logoY);

  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.setTextSize(2);
  lcd.drawString("VIBE OS", SCREEN_WIDTH / 2, panelY + 52);
  lcd.drawFastHLine(panelX + 16, panelY + 68, panelWidth - 32, COLOR_PURPLE);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString(APP_VERSION, SCREEN_WIDTH / 2, panelY + 84);
  lcd.drawString("OPEN START TO BROWSE", SCREEN_WIDTH / 2, panelY + 99);

  if (calibrationSaveFailed) {
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(COLOR_WARNING);
    lcd.drawString("CALIBRATION REPEATS NEXT BOOT", SCREEN_WIDTH / 2,
                   WINDOW_Y + WINDOW_HEIGHT - 16);
  }

  if (!sdCardAvailable) {
    drawBeveledPanel(CARD_X, SD_WARNING_Y, CARD_WIDTH, SD_WARNING_HEIGHT,
                     COLOR_SURFACE);
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(COLOR_WARNING);
    lcd.setTextSize(1);
    lcd.drawString(sdFormatFailed ? "SD FORMAT FAILED" : "SD CARD REQUIRED",
                   SCREEN_WIDTH / 2, SD_WARNING_Y + 16);
    lcd.setTextColor(COLOR_MUTED);
    lcd.drawString(sdFormatFailed ? "CHECK CARD AND REBOOT"
                                  : "INSERT OR FORMAT; REBOOT",
                   SCREEN_WIDTH / 2, SD_WARNING_Y + 33);
  }

  drawTaskbar();
  drawStartMenu();
  if (sdFormatPromptPending) {
    drawSdFormatPrompt();
  }
}

void drawAppScreen() {
  if (activeApp == nullptr) {
    currentScreen = Screen::Home;
    drawHome();
    return;
  }

  if (activeApp == &moduleAppHost && moduleRuntime.hasScreen()) {
    drawWindowChrome();
    drawBackButton();
    const ModuleInfo* module = moduleRuntime.activeModule();
    lcd.setTextDatum(lgfx::middle_center);
    lcd.setTextColor(COLOR_CYAN);
    lcd.setTextSize(1);
    lcd.drawString(module == nullptr ? "MODULE" : module->name,
                   SCREEN_WIDTH / 2, 55);
    if (moduleRuntime.running()) {
      moduleRuntime.draw(*drawingTarget);
    }
    if (!moduleRuntime.running()) {
      lcd.setTextColor(COLOR_WARNING);
      lcd.drawString("MODULE COULD NOT START", SCREEN_WIDTH / 2, 112);
      lcd.setTextColor(COLOR_MUTED);
      lcd.drawString(moduleRuntime.error(), SCREEN_WIDTH / 2, 140);
    }
    drawTaskbar();
    return;
  }

  if (activeApp == &settingsApp) {
    if (settingsPage == SettingsPage::WifiManagement) {
      drawWifiManagement();
    } else if (settingsPage == SettingsPage::WifiNetworks) {
      drawWifiNetworks();
    } else if (settingsPage == SettingsPage::WifiPassword) {
      drawWifiPassword();
    } else if (settingsPage == SettingsPage::PowerSettings) {
      drawPowerSettings();
    } else if (settingsPage == SettingsPage::FirmwareUpdate) {
      drawFirmwareUpdate();
    } else if (settingsPage == SettingsPage::SdInfo) {
      drawSdInformation();
    } else if (settingsPage == SettingsPage::SystemInfo) {
      drawSystemInformation();
    } else if (settingsPage == SettingsPage::RestoreDefaults) {
      drawRestoreDefaults();
    } else {
      drawSettingsMain();
    }
    return;
  }

  drawWindowChrome();
  drawBackButton();

  const int16_t centerX = SCREEN_WIDTH / 2;
  const int16_t iconSize = 48;
  const int16_t iconX = centerX - iconSize / 2;
  const int16_t iconY = 82;
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.setTextSize(2);
  lcd.drawString(activeApp->name, centerX, 55);
  drawBeveledPanel(iconX, iconY, iconSize, iconSize, activeApp->accent);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_BACKGROUND, activeApp->accent);
  lcd.setTextSize(2);
  lcd.drawString(activeApp->icon, centerX, iconY + iconSize / 2);

  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);
  lcd.setTextSize(1);
  lcd.drawString(activeApp->summary, centerX, 145);
  lcd.drawFastHLine(WINDOW_X + 18, 167, WINDOW_WIDTH - 36, COLOR_PURPLE);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("APP PREVIEW", centerX, 185);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString("FEATURE PENDING", centerX, 203);

  drawTaskbar();
}

void drawCurrentScreen() {
  if (currentScreen == Screen::App) {
    drawAppScreen();
  } else {
    drawHome();
  }
}

void openModule(size_t index) {
  activeApp = &moduleAppHost;
  currentScreen = Screen::App;
  startMenuOpen = false;
  categoryMenuOpen = false;
  moduleRuntime.start(index, *drawingTarget);
  drawAppScreen();
}

bool isInside(int32_t x, int32_t y, int16_t left, int16_t top,
              int16_t width, int16_t height) {
  return x >= left && x < left + width && y >= top && y < top + height;
}

void setBmp16(uint8_t* bytes, size_t offset, uint16_t value) {
  bytes[offset] = static_cast<uint8_t>(value);
  bytes[offset + 1] = static_cast<uint8_t>(value >> 8);
}

void setBmp32(uint8_t* bytes, size_t offset, uint32_t value) {
  bytes[offset] = static_cast<uint8_t>(value);
  bytes[offset + 1] = static_cast<uint8_t>(value >> 8);
  bytes[offset + 2] = static_cast<uint8_t>(value >> 16);
  bytes[offset + 3] = static_cast<uint8_t>(value >> 24);
}

bool nextScreenshotPath(char* path, size_t pathSize) {
  File directory = SD.open(SCREENSHOTS_DIRECTORY);
  if (!directory || !directory.isDirectory()) {
    directory.close();
    Serial.println("Unable to open the Screenshots folder.");
    return false;
  }

  uint32_t greatestNumber = 0;
  File entry = directory.openNextFile();
  while (entry) {
    if (!entry.isDirectory()) {
      const char* entryPath = entry.name();
      const char* name = strrchr(entryPath, '/');
      name = name == nullptr ? entryPath : name + 1;
      constexpr char PREFIX[] = "Screenshot_";
      if (strncmp(name, PREFIX, sizeof(PREFIX) - 1) == 0) {
        const char* digits = name + sizeof(PREFIX) - 1;
        const char* extension = strstr(digits, ".bmp");
        bool validDigits = extension != nullptr && extension[4] == '\0' &&
                           extension > digits;
        for (const char* character = digits;
             validDigits && character < extension; ++character) {
          validDigits = isdigit(static_cast<unsigned char>(*character));
        }
        if (validDigits) {
          const unsigned long number = strtoul(digits, nullptr, 10);
          if (number > greatestNumber && number <= UINT32_MAX) {
            greatestNumber = static_cast<uint32_t>(number);
          }
        }
      }
    }
    entry.close();
    entry = directory.openNextFile();
  }
  directory.close();

  if (greatestNumber == UINT32_MAX) {
    Serial.println("Screenshot filename sequence is exhausted.");
    return false;
  }
  snprintf(path, pathSize, "%s/Screenshot_%06lu.bmp", SCREENSHOTS_DIRECTORY,
           static_cast<unsigned long>(greatestNumber + 1));
  return true;
}

bool renderScreenToScreenshotBuffer() {
  if (screenshotCanvas.getBuffer() == nullptr) {
    screenshotCanvas.setColorDepth(8);
    if (screenshotCanvas.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT) == nullptr) {
      Serial.println("Unable to allocate screenshot framebuffer.");
      return false;
    }
  }

  lgfx::LovyanGFX* previousTarget = drawingTarget;
  drawingTarget = &screenshotCanvas;
  screenshotCanvas.fillScreen(COLOR_BACKGROUND);
  drawCurrentScreen();
  drawingTarget = previousTarget;
  return true;
}

bool saveScreenshot() {
  if (!sdCardAvailable) {
    Serial.println("Cannot save screenshot: SD card is unavailable.");
    return false;
  }

  if (!renderScreenToScreenshotBuffer()) {
    return false;
  }

  char path[64];
  if (!nextScreenshotPath(path, sizeof(path))) {
    return false;
  }

  constexpr size_t ROW_BYTES =
      ((static_cast<size_t>(SCREEN_WIDTH) * 3 + 3) / 4) * 4;
  constexpr uint32_t IMAGE_BYTES =
      static_cast<uint32_t>(ROW_BYTES) * SCREEN_HEIGHT;
  constexpr uint32_t FILE_BYTES = 54 + IMAGE_BYTES;
  uint8_t header[54] = {};
  header[0] = 'B';
  header[1] = 'M';
  setBmp32(header, 2, FILE_BYTES);
  setBmp32(header, 10, sizeof(header));
  setBmp32(header, 14, 40);
  setBmp32(header, 18, SCREEN_WIDTH);
  setBmp32(header, 22, SCREEN_HEIGHT);
  setBmp16(header, 26, 1);
  setBmp16(header, 28, 24);
  setBmp32(header, 34, IMAGE_BYTES);
  setBmp32(header, 38, 2835);
  setBmp32(header, 42, 2835);

  File image = SD.open(path, FILE_WRITE);
  if (!image || image.isDirectory()) {
    image.close();
    Serial.printf("Unable to create screenshot: %s\n", path);
    return false;
  }

  bool writeSucceeded = image.write(header, sizeof(header)) == sizeof(header);
  bool pixelsSeen = false;
  RGBColor pixels[SCREEN_WIDTH];
  uint8_t row[ROW_BYTES];
  for (int32_t bmpY = 0; writeSucceeded && bmpY < SCREEN_HEIGHT; ++bmpY) {
    screenshotCanvas.readRectRGB(0, SCREEN_HEIGHT - bmpY - 1, SCREEN_WIDTH, 1,
                                 pixels);
    for (int32_t x = 0; x < SCREEN_WIDTH; ++x) {
      pixelsSeen = pixelsSeen || pixels[x].r != 0 || pixels[x].g != 0 ||
                   pixels[x].b != 0;
      const size_t pixelOffset = static_cast<size_t>(x) * 3;
      row[pixelOffset] = pixels[x].b;
      row[pixelOffset + 1] = pixels[x].g;
      row[pixelOffset + 2] = pixels[x].r;
    }
    writeSucceeded = image.write(row, sizeof(row)) == sizeof(row);
  }

  image.flush();
  const bool complete =
      writeSucceeded && pixelsSeen && image.size() == FILE_BYTES;
  image.close();
  if (!complete) {
    SD.remove(path);
    Serial.printf("Screenshot capture or write failed: %s\n", path);
    return false;
  }

  lcd.fillScreen(COLOR_TEXT);
  delay(80);
  drawCurrentScreen();
  Serial.printf("Screenshot saved: %s\n", path);
  return true;
}

bool handleScreenshotButton(int32_t x, int32_t y) {
  const bool hit =
      isInside(x, y, SCREEN_WIDTH - SCREENSHOT_BUTTON_SIZE, 0,
               SCREENSHOT_BUTTON_SIZE, SCREENSHOT_BUTTON_SIZE);
  if (!hit) {
    screenshotTapPending = false;
    return false;
  }

  const uint32_t now = millis();
  if (screenshotTapPending &&
      now - screenshotTapAt <= SCREENSHOT_DOUBLE_TAP_MS) {
    screenshotTapPending = false;
    saveScreenshot();
  } else {
    screenshotTapPending = true;
    screenshotTapAt = now;
  }
  return true;
}

void drawSdFormatPrompt() {
  drawBeveledPanel(12, SD_FORMAT_DIALOG_Y, 216, SD_FORMAT_DIALOG_HEIGHT,
                   COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.setTextSize(1);
  lcd.drawString(sdCardAvailable
                     ? "FORMAT SD CARD?"
                     : (sdFormatFailed ? "SD FORMAT FAILED"
                                       : "SD CARD NOT READY"),
                 SCREEN_WIDTH / 2, 111);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(sdCardAvailable
                     ? "THIS RECREATES THE FILESYSTEM"
                     : "FORMAT CARD IF INSERTED?",
                 SCREEN_WIDTH / 2, 143);
  lcd.setTextColor(COLOR_WARNING);
  lcd.drawString("FORMATTING ERASES ALL DATA", SCREEN_WIDTH / 2, 163);

  drawBeveledPanel(22, 188, 88, 32, COLOR_SURFACE);
  drawBeveledPanel(130, 188, 88, 32, COLOR_SURFACE);
  lcd.setTextColor(COLOR_PINK);
  lcd.drawString("FORMAT", 66, 204);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString("CONTINUE", 174, 204);
}

void drawSdFormatStatus(const char* title, const char* message) {
  drawBeveledPanel(12, SD_FORMAT_DIALOG_Y, 216, SD_FORMAT_DIALOG_HEIGHT,
                   COLOR_SURFACE);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(title, SCREEN_WIDTH / 2, 127);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(message, SCREEN_WIDTH / 2, 157);
}

void setBrightnessFromTouch(int32_t x) {
  const int32_t clampedX =
      constrain(x, BRIGHTNESS_SLIDER_X,
                BRIGHTNESS_SLIDER_X + BRIGHTNESS_SLIDER_WIDTH - 1);
  const int32_t sliderRange = BRIGHTNESS_SLIDER_WIDTH - 1;
  const int32_t brightnessRange = MAX_BRIGHTNESS - MIN_BRIGHTNESS;
  const uint8_t newBrightness = MIN_BRIGHTNESS +
      (clampedX - BRIGHTNESS_SLIDER_X) * brightnessRange / sliderRange;
  if (newBrightness == displayBrightness) {
    return;
  }

  displayBrightness = newBrightness;
  brightnessSliderChanged = true;
  displayDevice.setBrightness(displayBrightness);
  drawBrightnessControl();
}

void selectWifiNetwork(size_t networkIndex) {
  const String ssid = WiFi.SSID(networkIndex);
  copyText(candidateSsid, sizeof(candidateSsid), ssid.c_str());
  candidatePassword[0] = '\0';
  passwordUppercase = false;
  symbolKeyboard = false;

  const bool alreadySaved =
      hasSavedWifi && strcmp(candidateSsid, savedWifi.ssid) == 0;
  if (alreadySaved) {
    copyText(candidatePassword, sizeof(candidatePassword), savedWifi.password);
  }

  if (WiFi.encryptionType(networkIndex) == WIFI_AUTH_OPEN) {
    startWifiConnection();
    settingsPage = SettingsPage::WifiNetworks;
  } else {
    settingsPage = SettingsPage::WifiPassword;
  }
  drawAppScreen();
}

void handleWifiNetworksTouch(int32_t x, int32_t y) {
  const size_t pageCount =
      scannedNetworkCount > 0
          ? (scannedNetworkCount + WIFI_NETWORKS_PER_PAGE - 1) /
                WIFI_NETWORKS_PER_PAGE
          : 1;
  for (size_t row = 0; row < WIFI_NETWORKS_PER_PAGE; ++row) {
    const size_t networkIndex =
        wifiNetworkPage * WIFI_NETWORKS_PER_PAGE + row;
    const int16_t rowY =
        WIFI_NETWORKS_Y + row * (WIFI_NETWORK_ROW_HEIGHT + WIFI_NETWORK_ROW_GAP);
    if (networkIndex < static_cast<size_t>(scannedNetworkCount) &&
        isInside(x, y, CARD_X, rowY, CARD_WIDTH, WIFI_NETWORK_ROW_HEIGHT)) {
      selectWifiNetwork(networkIndex);
      return;
    }
  }

  if (isInside(x, y, 14, WIFI_CONTROLS_Y, 60, 26)) {
    scanWifiNetworks();
    drawAppScreen();
  } else if (isInside(x, y, 80, WIFI_CONTROLS_Y, 42, 26) &&
             wifiNetworkPage > 0) {
    --wifiNetworkPage;
    drawAppScreen();
  } else if (isInside(x, y, 166, WIFI_CONTROLS_Y, 60, 26) &&
             wifiNetworkPage + 1 < pageCount) {
    ++wifiNetworkPage;
    drawAppScreen();
  }
}

void appendPasswordCharacter(char character) {
  const size_t passwordLength = strlen(candidatePassword);
  if (character < 0x20 || character > 0x7E ||
      passwordLength >= sizeof(candidatePassword) - 1) {
    return;
  }
  candidatePassword[passwordLength] = character;
  candidatePassword[passwordLength + 1] = '\0';
  drawWifiPassword();
}

bool keyAt(int32_t x, int32_t y, const char* keys, int16_t startX,
           int16_t keyWidth, int16_t keyGap, int16_t rowY, char* key) {
  if (y < rowY || y >= rowY + WIFI_KEY_HEIGHT || x < startX) {
    return false;
  }
  const int16_t stride = keyWidth + keyGap;
  const size_t index = (x - startX) / stride;
  if (index >= strlen(keys) || (x - startX) % stride >= keyWidth) {
    return false;
  }
  *key = keys[index];
  return true;
}

void handleWifiPasswordTouch(int32_t x, int32_t y) {
  const int16_t actionY = WIFI_PASSWORD_KEYS_Y + 108;
  const int16_t actionX[] = {12, 54, 92, 144, 180};
  const int16_t actionWidth[] = {38, 34, 48, 32, 48};
  if (y >= actionY && y < actionY + 25) {
    for (size_t i = 0; i < 5; ++i) {
      if (!isInside(x, y, actionX[i], actionY, actionWidth[i], 25)) {
        continue;
      }

      switch (i) {
        case 0:
          symbolKeyboard = !symbolKeyboard;
          drawWifiPassword();
          return;
        case 1:
          if (symbolKeyboard) {
            symbolKeyboard = false;
            passwordUppercase = true;
          } else {
            passwordUppercase = !passwordUppercase;
          }
          drawWifiPassword();
          return;
        case 2:
          appendPasswordCharacter(' ');
          return;
        case 3: {
          const size_t passwordLength = strlen(candidatePassword);
          if (passwordLength > 0) {
            candidatePassword[passwordLength - 1] = '\0';
            drawWifiPassword();
          }
          return;
        }
        case 4:
          startWifiConnection();
          settingsPage = SettingsPage::WifiNetworks;
          drawAppScreen();
          return;
      }
    }
  }

  static constexpr char DIGITS[] = "1234567890";
  static constexpr char LETTER_ROW_ONE[] = "qwertyuiop";
  static constexpr char LETTER_ROW_TWO[] = "asdfghjkl";
  static constexpr char LETTER_ROW_THREE[] = "zxcvbnm";
  static constexpr char SYMBOL_ROW_ONE[] = "!@#$%^&*()";
  static constexpr char SYMBOL_ROW_TWO[] = "-_+=[]{}\\|";
  static constexpr char SYMBOL_ROW_THREE[] = ";:'\",.<>/?`~";
  const char* rowOne = symbolKeyboard ? SYMBOL_ROW_ONE : LETTER_ROW_ONE;
  const char* rowTwo = symbolKeyboard ? SYMBOL_ROW_TWO : LETTER_ROW_TWO;
  const char* rowThree =
      symbolKeyboard ? SYMBOL_ROW_THREE : LETTER_ROW_THREE;

  char key;
  bool found = keyAt(x, y, DIGITS, 10, WIFI_KEY_WIDTH, WIFI_KEY_GAP,
                     WIFI_PASSWORD_KEYS_Y, &key);
  if (!found) {
    found = keyAt(x, y, rowOne, 10, WIFI_KEY_WIDTH, WIFI_KEY_GAP,
                  WIFI_PASSWORD_KEYS_Y + 27, &key);
  }
  if (!found) {
    const int16_t rowWidth =
        strlen(rowTwo) * (WIFI_KEY_WIDTH + WIFI_KEY_GAP) - WIFI_KEY_GAP;
    found = keyAt(x, y, rowTwo, (SCREEN_WIDTH - rowWidth) / 2, WIFI_KEY_WIDTH,
                  WIFI_KEY_GAP, WIFI_PASSWORD_KEYS_Y + 54, &key);
  }
  if (!found) {
    const int16_t keyWidth = symbolKeyboard ? 19 : WIFI_KEY_WIDTH;
    const int16_t keyGap = 1;
    const int16_t rowWidth =
        strlen(rowThree) * (keyWidth + keyGap) - keyGap;
    found = keyAt(x, y, rowThree, (SCREEN_WIDTH - rowWidth) / 2, keyWidth,
                  keyGap, WIFI_PASSWORD_KEYS_Y + 81, &key);
  }
  if (found) {
    if (!symbolKeyboard && passwordUppercase) {
      key = static_cast<char>(toupper(static_cast<unsigned char>(key)));
    }
    appendPasswordCharacter(key);
  }
}

void updateWifiConnection() {
  bool connectionStateChanged = false;
  if (wifiConnectPending) {
    if (WiFi.status() == WL_CONNECTED) {
      wifiConnectPending = false;
      copyText(wifiMessage, sizeof(wifiMessage), "Connected");
      connectionStateChanged = true;
    } else if (millis() - wifiConnectStartedAt >= WIFI_CONNECT_TIMEOUT_MS) {
      wifiConnectPending = false;
      copyText(wifiMessage, sizeof(wifiMessage), "Connection timed out");
      connectionStateChanged = true;
    }
  }

  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected != taskbarWasConnected) {
    if (connected) {
      wifiConnectPending = false;
      copyText(wifiMessage, sizeof(wifiMessage), "Connected");
    } else if (!wifiConnectPending) {
      copyText(wifiMessage, sizeof(wifiMessage), "Connection lost");
    }
  }
  if (connected != taskbarWasConnected || connectionStateChanged) {
    taskbarWasConnected = connected;
    if (currentScreen == Screen::App && activeApp == &settingsApp) {
      drawAppScreen();
    } else {
      drawTaskbar();
    }
  }
}

void openApp(const AppInfo& app) {
  activeApp = &app;
  currentScreen = Screen::App;
  if (activeApp == &settingsApp) {
    settingsPage = SettingsPage::Main;
    settingsMenuPage = 0;
    wifiNetworksFromManagement = false;
  }
  startMenuOpen = false;
  categoryMenuOpen = false;
  drawAppScreen();
}

void handleTouch(int32_t x, int32_t y) {
  if (handleScreenshotButton(x, y)) {
    return;
  }

  if (sdFormatPromptPending) {
    if (isInside(x, y, 22, 188, 88, 32)) {
      sdFormatPromptPending = false;
      sdCardAvailable = false;
      sdFormatFailed = false;
      drawSdFormatStatus("FORMATTING SD CARD", "DO NOT REMOVE OR POWER OFF");
      if (formatSdCard()) {
        sdCardAvailable = true;
        sdFormatFailed = false;
        drawCurrentScreen();
        drawSdFormatStatus("FORMAT COMPLETE", "REBOOTING DEVICE");
        delay(750);
        ESP.restart();
      } else {
        sdFormatFailed = true;
        drawCurrentScreen();
      }
    } else if (isInside(x, y, 130, 188, 88, 32)) {
      sdFormatPromptPending = false;
      drawCurrentScreen();
    }
    return;
  }

  if (firmwareUpdateConfirmPending) {
    if (isInside(x, y, 30, 190, 82, 32)) {
      firmwareUpdateConfirmPending = false;
      firmwareUpdateFailed = !installFirmwareFromSd();
      if (firmwareUpdateFailed) {
        drawAppScreen();
      }
    } else if (isInside(x, y, 128, 190, 82, 32)) {
      firmwareUpdateConfirmPending = false;
      drawAppScreen();
    }
    return;
  }

  if (currentScreen == Screen::App &&
      settingsPage == SettingsPage::PowerSettings &&
      powerDropdown != PowerDropdown::None) {
    static constexpr uint16_t TIMEOUT_OPTIONS[] = {1, 5, 15, 30, 60};
    for (size_t i = 0; i < sizeof(TIMEOUT_OPTIONS) / sizeof(TIMEOUT_OPTIONS[0]);
         ++i) {
      const int16_t itemY =
          POWER_DROPDOWN_ITEMS_Y +
          i * (POWER_DROPDOWN_ITEM_HEIGHT + POWER_DROPDOWN_ITEM_GAP);
      if (isInside(x, y, POWER_DROPDOWN_X + 10, itemY,
                   POWER_DROPDOWN_WIDTH - 20, POWER_DROPDOWN_ITEM_HEIGHT)) {
        if (powerDropdown == PowerDropdown::Sleep) {
          sleepTimeoutMinutes = TIMEOUT_OPTIONS[i];
        } else {
          dimTimeoutMinutes = TIMEOUT_OPTIONS[i];
        }
        powerDropdown = PowerDropdown::None;
        settingsStorageFailed = !savePowerTimeouts();
        drawAppScreen();
        return;
      }
    }
    powerDropdown = PowerDropdown::None;
    drawAppScreen();
    return;
  }

  if (y >= TASKBAR_Y) {
    if (isInside(x, y, START_BUTTON_X, START_BUTTON_Y, START_BUTTON_WIDTH,
                 START_BUTTON_HEIGHT)) {
      if (currentScreen == Screen::App) {
        if (activeApp == &moduleAppHost) {
          moduleRuntime.stop();
        }
        currentScreen = Screen::Home;
        activeApp = nullptr;
      }
      startMenuOpen = !startMenuOpen;
      if (!startMenuOpen) {
        categoryMenuOpen = false;
      }
      drawHome();
    }
    return;
  }

  if (currentScreen == Screen::App) {
    if (isInside(x, y, BACK_BUTTON_X, BACK_BUTTON_Y, BACK_BUTTON_WIDTH,
                 BACK_BUTTON_HEIGHT)) {
      if (activeApp == &moduleAppHost && moduleRuntime.hasScreen()) {
        moduleRuntime.stop();
        currentScreen = Screen::Home;
        activeApp = nullptr;
        drawHome();
        return;
      }
      if (activeApp == &settingsApp &&
          settingsPage == SettingsPage::WifiPassword) {
        settingsPage = SettingsPage::WifiNetworks;
        drawAppScreen();
        return;
      }
      if (activeApp == &settingsApp &&
          settingsPage == SettingsPage::WifiNetworks) {
        settingsPage = wifiNetworksFromManagement
                           ? SettingsPage::WifiManagement
                           : SettingsPage::Main;
        drawAppScreen();
        return;
      }
      if (activeApp == &settingsApp &&
          settingsPage != SettingsPage::Main) {
        settingsPage = SettingsPage::Main;
        drawAppScreen();
        return;
      }
      currentScreen = Screen::Home;
      activeApp = nullptr;
      drawHome();
      return;
    }

    if (activeApp == &moduleAppHost && moduleRuntime.hasScreen()) {
      if (isInside(x, y, 14, 72, 212, 196)) {
        moduleRuntime.touch(x - 14, y - 72);
        if (!moduleRuntime.running()) {
          drawAppScreen();
        }
      }
      return;
    }

    if (activeApp == &settingsApp) {
      if (settingsPage == SettingsPage::WifiNetworks) {
        handleWifiNetworksTouch(x, y);
      } else if (settingsPage == SettingsPage::WifiPassword) {
        handleWifiPasswordTouch(x, y);
      } else if (settingsPage == SettingsPage::PowerSettings &&
                 isInside(x, y, CARD_X, 82, CARD_WIDTH, 64)) {
        powerDropdown = PowerDropdown::Sleep;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::PowerSettings &&
                 isInside(x, y, CARD_X, 158, CARD_WIDTH, 64)) {
        powerDropdown = PowerDropdown::Dim;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 0 &&
                 isInside(x, y, BRIGHTNESS_SLIDER_X - 6,
                          BRIGHTNESS_SLIDER_Y - 8,
                          BRIGHTNESS_SLIDER_WIDTH + 12, 16)) {
        brightnessSliderActive = true;
        brightnessSliderChanged = false;
        setBrightnessFromTouch(x);
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 0 &&
                 isInside(x, y, CARD_X, SETTINGS_POWER_Y, CARD_WIDTH,
                          SETTINGS_POWER_HEIGHT)) {
        settingsPage = SettingsPage::PowerSettings;
        powerDropdown = PowerDropdown::None;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 0 &&
                 isInside(x, y, CARD_X, SETTINGS_WIFI_Y, CARD_WIDTH,
                          SETTINGS_WIFI_HEIGHT)) {
        settingsPage = SettingsPage::WifiManagement;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 0 &&
                 isInside(x, y, CARD_X, SETTINGS_SD_Y, CARD_WIDTH,
                          SETTINGS_SD_HEIGHT)) {
        settingsPage = SettingsPage::SdInfo;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 0 &&
                 isInside(x, y, CARD_X, SETTINGS_PAGE_BUTTON_Y, CARD_WIDTH,
                          SETTINGS_PAGE_BUTTON_HEIGHT)) {
        settingsMenuPage = 1;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 1 &&
                 isInside(x, y, CARD_X, SETTINGS_TOUCH_Y, CARD_WIDTH,
                          SETTINGS_TOUCH_HEIGHT)) {
        calibrateTouchOnFirstBoot();
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 1 &&
                 isInside(x, y, CARD_X, SETTINGS_SYSTEM_Y, CARD_WIDTH,
                          SETTINGS_SYSTEM_HEIGHT)) {
        settingsPage = SettingsPage::SystemInfo;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 1 &&
                 isInside(x, y, CARD_X, SETTINGS_RESET_Y, CARD_WIDTH,
                          SETTINGS_RESET_HEIGHT)) {
        restoreDefaultsFailed = false;
        settingsPage = SettingsPage::RestoreDefaults;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 1 &&
                 isInside(x, y, CARD_X, SETTINGS_FIRMWARE_Y, CARD_WIDTH,
                          SETTINGS_FIRMWARE_HEIGHT)) {
        firmwareUpdateFailed = false;
        firmwareUpdateConfirmPending = false;
        settingsPage = SettingsPage::FirmwareUpdate;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::Main &&
                 settingsMenuPage == 1 &&
                 isInside(x, y, CARD_X, SETTINGS_PAGE_BUTTON_Y, CARD_WIDTH,
                          SETTINGS_PAGE_BUTTON_HEIGHT)) {
        settingsMenuPage = 0;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::FirmwareUpdate &&
                 isInside(x, y, CARD_X, 178, CARD_WIDTH, 36)) {
        File image = sdCardAvailable ? openFirmwareImage() : File();
        const bool imageAvailable =
            image && !image.isDirectory() && image.size() > 0;
        image.close();
        if (imageAvailable) {
          firmwareUpdateFailed = false;
          firmwareUpdateConfirmPending = true;
        } else {
          copyText(firmwareUpdateMessage, sizeof(firmwareUpdateMessage),
                   "Update image is missing or empty");
          firmwareUpdateFailed = true;
        }
        drawAppScreen();
      } else if (settingsPage == SettingsPage::WifiManagement &&
                 isInside(x, y, CARD_X, 136, CARD_WIDTH, 32)) {
        if (hasSavedWifi) {
          WiFi.disconnect(false, false);
          WiFi.begin(savedWifi.ssid, savedWifi.password);
          wifiConnectPending = true;
          wifiConnectStartedAt = millis();
          snprintf(wifiMessage, sizeof(wifiMessage), "Connecting to %.25s",
                   savedWifi.ssid);
        } else {
          copyText(wifiMessage, sizeof(wifiMessage), "No saved network");
        }
        drawAppScreen();
      } else if (settingsPage == SettingsPage::WifiManagement &&
                 isInside(x, y, CARD_X, 176, CARD_WIDTH, 32)) {
        settingsStorageFailed = !forgetWifiCredentials();
        drawAppScreen();
      } else if (settingsPage == SettingsPage::WifiManagement &&
                 isInside(x, y, CARD_X, 216, CARD_WIDTH, 32)) {
        wifiNetworksFromManagement = true;
        settingsPage = SettingsPage::WifiNetworks;
        scanWifiNetworks();
        drawAppScreen();
      } else if (settingsPage == SettingsPage::SdInfo &&
                 isInside(x, y, CARD_X, 156, CARD_WIDTH, 34)) {
        if (sdCardAvailable) {
          SD.end();
          sdCardAvailable = false;
          sdCardEjected = true;
          moduleRuntime.clear();
          rootCategoryPage = 0;
        } else {
          sdCardAvailable = initializeSdCard();
          sdCardEjected = false;
          if (sdCardAvailable) {
            if (!initializeSdLayout()) {
              Serial.println("SD application folders could not be initialized.");
            }
            if (!moduleRuntime.discover()) {
              Serial.println("SD module discovery failed.");
            }
            rootCategoryPage = 0;
          }
        }
        drawAppScreen();
      } else if (settingsPage == SettingsPage::SdInfo &&
                 isInside(x, y, CARD_X, 200, CARD_WIDTH, 34)) {
        sdFormatPromptPending = true;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::RestoreDefaults &&
                 isInside(x, y, CARD_X, 196, CARD_WIDTH, 32)) {
        if (restoreSettingsDefaults()) {
          delay(250);
          ESP.restart();
        }
        restoreDefaultsFailed = true;
        drawAppScreen();
      } else if (settingsPage == SettingsPage::RestoreDefaults &&
                 isInside(x, y, CARD_X, 236, CARD_WIDTH, 32)) {
        settingsPage = SettingsPage::Main;
        drawAppScreen();
      }
      return;
    }
    return;
  }

  if (!startMenuOpen) {
    return;
  }

  const int16_t menuY =
      categoryMenuOpen ? CATEGORY_MENU_Y : ROOT_MENU_Y;
  const int16_t menuHeight =
      categoryMenuOpen ? CATEGORY_MENU_HEIGHT : ROOT_MENU_HEIGHT;
  if (!isInside(x, y, WINDOW_X, menuY, MENU_WIDTH, menuHeight)) {
    startMenuOpen = false;
    categoryMenuOpen = false;
    drawHome();
    return;
  }

  if (categoryMenuOpen) {
    if (isInside(x, y, WINDOW_X + 8, CATEGORY_MENU_BACK_Y, MENU_WIDTH - 16,
                 26)) {
      categoryMenuOpen = false;
      drawHome();
      return;
    }

    const size_t appCount = categoryAppCount(selectedCategory);
    for (size_t row = 0; row < CATEGORY_APPS_PER_PAGE; ++row) {
      const size_t index = categoryMenuPage * CATEGORY_APPS_PER_PAGE + row;
      const int16_t rowY =
          CATEGORY_MENU_ROW_Y +
          row * (CATEGORY_MENU_ROW_HEIGHT + CATEGORY_MENU_ROW_GAP);
      if (index < appCount &&
          isInside(x, y, WINDOW_X + 8, rowY, MENU_WIDTH - 16,
                   CATEGORY_MENU_ROW_HEIGHT)) {
        const AppInfo* builtInApp;
        size_t moduleIndex = 0;
        if (categoryAppAt(selectedCategory, index, &builtInApp,
                          &moduleIndex)) {
          if (builtInApp != nullptr) {
            openApp(*builtInApp);
          } else {
            openModule(moduleIndex);
          }
        }
        return;
      }
    }

    const size_t pageCount =
        appCount > 0
            ? (appCount + CATEGORY_APPS_PER_PAGE - 1) /
                  CATEGORY_APPS_PER_PAGE
            : 1;
    if (isInside(x, y, WINDOW_X + 8, CATEGORY_MENU_PAGER_Y, 48,
                 CATEGORY_MENU_PAGER_HEIGHT) &&
        categoryMenuPage > 0) {
      --categoryMenuPage;
      drawHome();
    } else if (isInside(x, y, WINDOW_X + 168, CATEGORY_MENU_PAGER_Y, 48,
                        CATEGORY_MENU_PAGER_HEIGHT) &&
               categoryMenuPage + 1 < pageCount) {
      ++categoryMenuPage;
      drawHome();
    }
    return;
  }

  if (isInside(x, y, WINDOW_X + 8, ROOT_SETTINGS_Y, MENU_WIDTH - 16,
               ROOT_SETTINGS_HEIGHT)) {
    openApp(settingsApp);
    return;
  }

  LauncherCategory categories[ModuleRuntime::MAX_MODULES + 1] = {};
  const size_t categoryCount =
      getLauncherCategories(categories, ModuleRuntime::MAX_MODULES + 1);
  for (size_t row = 0; row < ROOT_CATEGORIES_PER_PAGE; ++row) {
    const int16_t rowY =
        ROOT_CATEGORY_TOP + row * (ROOT_CATEGORY_HEIGHT + ROOT_CATEGORY_GAP);
    const size_t index = rootCategoryPage * ROOT_CATEGORIES_PER_PAGE + row;
    if (index < categoryCount &&
        isInside(x, y, WINDOW_X + 8, rowY, MENU_WIDTH - 16,
                 ROOT_CATEGORY_HEIGHT)) {
      copyText(selectedCategory, sizeof(selectedCategory),
               categories[index].name);
      categoryMenuPage = 0;
      categoryMenuOpen = true;
      drawHome();
      return;
    }
  }

  const size_t pageCount =
      (categoryCount + ROOT_CATEGORIES_PER_PAGE - 1) /
      ROOT_CATEGORIES_PER_PAGE;
  if (pageCount > 1 &&
      isInside(x, y, WINDOW_X + 8, ROOT_CATEGORY_PAGER_Y, 48,
               ROOT_CATEGORY_PAGER_HEIGHT) &&
      rootCategoryPage > 0) {
    --rootCategoryPage;
    drawHome();
  } else if (pageCount > 1 &&
             isInside(x, y, WINDOW_X + 168, ROOT_CATEGORY_PAGER_Y, 48,
                      ROOT_CATEGORY_PAGER_HEIGHT) &&
             rootCategoryPage + 1 < pageCount) {
    ++rootCategoryPage;
    drawHome();
  }
}

}  // namespace

#undef lcd

void setup() {
  Serial.begin(115200);

  sdCardAvailable = initializeSdCard();
  sdFormatPromptPending = !sdCardAvailable;
  if (sdCardAvailable && !initializeSdLayout()) {
    Serial.println("SD application folders could not be initialized.");
  }

  displayDevice.init();
  displayDevice.setRotation(0);

  displayDevice.setBrightness(DEFAULT_BRIGHTNESS);
  drawBootScreen(sdCardAvailable ? "SD card ready" : "SD card unavailable",
                 0);
  delay(500);

  drawBootScreen("Reading saved system settings", 0);
  settingsStorageFailed = !loadSettings();
  animateBootProgress(settingsStorageFailed ? "Using default settings"
                                            : "Applying saved settings",
                      0, 12);

  drawBootScreen("Reading saved Wi-Fi details", 12);
  const bool wifiDetailsLoaded = loadWifiCredentials();
  if (!wifiDetailsLoaded) {
    settingsStorageFailed = true;
  }
  displayDevice.setBrightness(displayBrightness);
  animateBootProgress(hasSavedWifi ? "Saved Wi-Fi network found"
                                   : wifiDetailsLoaded
                                         ? "No saved Wi-Fi network"
                                         : "Wi-Fi details unavailable",
                      12, 24);

  drawBootScreen(hasSavedWifi ? "Starting saved Wi-Fi"
                              : "Preparing Wi-Fi settings",
                 24);
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  if (hasSavedWifi) {
    copyText(candidateSsid, sizeof(candidateSsid), savedWifi.ssid);
    copyText(candidatePassword, sizeof(candidatePassword), savedWifi.password);
    WiFi.begin(savedWifi.ssid, savedWifi.password);
    wifiConnectPending = true;
    wifiConnectStartedAt = millis();
    copyText(wifiMessage, sizeof(wifiMessage), "Connecting to saved network");
  }
  animateBootProgress(hasSavedWifi ? "Connecting to saved network"
                                   : "Wi-Fi ready for setup",
                      24, 42);

  drawBootScreen("Checking touch calibration", 42);
  uint16_t calibration[8];
  const bool calibrationLoaded = loadTouchCalibration(calibration);
  if (calibrationLoaded) {
    displayDevice.setTouchCalibrate(calibration);
    animateBootProgress("Touch calibration loaded", 42, 58);
  } else {
    animateBootProgress("Touch setup is required", 42, 58);
    calibrateTouchOnFirstBoot();
  }

  drawBootScreen("Searching SD card for apps", 58);
  bool moduleDiscoverySucceeded = true;
  if (sdCardAvailable) {
    if (!moduleRuntime.discover()) {
      Serial.println("SD module discovery failed.");
      moduleDiscoverySucceeded = false;
    }
  }
  animateBootProgress(sdCardAvailable ? "Searching SD card for apps"
                                      : "SD card unavailable",
                      58, 86);
  char moduleStatus[40];
  if (!sdCardAvailable) {
    copyText(moduleStatus, sizeof(moduleStatus), "SD card apps unavailable");
  } else if (!moduleDiscoverySucceeded) {
    copyText(moduleStatus, sizeof(moduleStatus), "Could not read SD card apps");
  } else if (moduleRuntime.count() == 0) {
    copyText(moduleStatus, sizeof(moduleStatus), "No SD card apps found");
  } else {
    snprintf(moduleStatus, sizeof(moduleStatus), "%u SD card app%s ready",
             static_cast<unsigned>(moduleRuntime.count()),
             moduleRuntime.count() == 1 ? "" : "s");
  }
  drawBootScreen(moduleStatus, 86);
  delay(400);

  animateBootProgress("Preparing the home screen", 86, 100);
  drawBootScreen("VibeOS ready", 100);
  delay(400);

  lastActivityAt = millis();
  drawHome();
}

void loop() {
  int32_t x;
  int32_t y;
  const bool touching = displayDevice.getTouch(&x, &y);

  if (touching) {
    lastActivityAt = millis();
    if (displaySleeping) {
      displaySleeping = false;
      displayDimmed = false;
      displayDevice.setBrightness(displayBrightness);
      touchWasDown = true;
      updateWifiConnection();
      delay(20);
      return;
    }
    if (displayDimmed) {
      displayDimmed = false;
      displayDevice.setBrightness(displayBrightness);
    }
  }

  if (touching && !touchWasDown) {
    handleTouch(x, y);
  } else if (touching && brightnessSliderActive) {
    setBrightnessFromTouch(x);
  }
  if (!touching && touchWasDown && brightnessSliderActive) {
    brightnessSliderActive = false;
    if (brightnessSliderChanged) {
      brightnessSliderChanged = false;
      settingsStorageFailed = !saveBrightness();
      if (currentScreen == Screen::App && activeApp == &settingsApp &&
          settingsPage == SettingsPage::Main) {
        drawAppScreen();
      }
    }
  }
  touchWasDown = touching;
  if (!displaySleeping && currentScreen == Screen::App &&
      activeApp == &moduleAppHost && moduleRuntime.update()) {
    drawAppScreen();
  }
  if (!touching && !displaySleeping) {
    const uint32_t idleTime = millis() - lastActivityAt;
    if (idleTime >= static_cast<uint32_t>(sleepTimeoutMinutes) * 60000UL) {
      displayDevice.setBrightness(0);
      displaySleeping = true;
      displayDimmed = false;
    } else if (!displayDimmed &&
               idleTime >= static_cast<uint32_t>(dimTimeoutMinutes) *
                               60000UL) {
      displayDevice.setBrightness(max<uint8_t>(1, displayBrightness / 4));
      displayDimmed = true;
    }
  }
  updateWifiConnection();
  delay(20);
}
