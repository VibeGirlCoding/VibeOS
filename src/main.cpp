#include <Arduino.h>
#include <Preferences.h>
#include "apps.h"
#include "display.h"

CYD lcd;

namespace {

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

constexpr char APP_VERSION[] = "0.1.0-alpha.1";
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
constexpr int16_t ROOT_MENU_Y = 136;
constexpr int16_t ROOT_MENU_HEIGHT = 144;
constexpr int16_t ROOT_CATEGORY_TOP = 170;
constexpr int16_t ROOT_CATEGORY_HEIGHT = 40;
constexpr int16_t ROOT_CATEGORY_GAP = 8;
constexpr int16_t NETWORK_MENU_Y = 112;
constexpr int16_t NETWORK_MENU_HEIGHT = 168;
constexpr int16_t NETWORK_MENU_BACK_TOP = 145;
constexpr int16_t NETWORK_MENU_BACK_HEIGHT = 26;
constexpr int16_t NETWORK_MENU_ROW_TOP = 178;
constexpr int16_t NETWORK_MENU_ROW_HEIGHT = 28;
constexpr int16_t NETWORK_MENU_ROW_GAP = 4;
constexpr int16_t BACK_BUTTON_X = 16;
constexpr int16_t BACK_BUTTON_Y = 14;
constexpr int16_t BACK_BUTTON_WIDTH = 68;
constexpr int16_t BACK_BUTTON_HEIGHT = 24;

constexpr char CALIBRATION_NAMESPACE[] = "vibeos";
constexpr char LEGACY_CALIBRATION_NAMESPACE[] = "vibelauncher";
constexpr char CALIBRATION_KEY[] = "touch";

Preferences preferences;

enum class Screen {
  Home,
  App,
};

Screen currentScreen = Screen::Home;
const AppInfo* activeApp = nullptr;
bool touchWasDown = false;
bool calibrationSaveFailed = false;
bool startMenuOpen = false;
bool networkMenuOpen = false;

bool saveTouchCalibration(const uint16_t* parameters);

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
  if (loadTouchCalibrationFromNamespace(CALIBRATION_NAMESPACE, parameters)) {
    return true;
  }

  if (!loadTouchCalibrationFromNamespace(LEGACY_CALIBRATION_NAMESPACE,
                                         parameters)) {
    return false;
  }

  saveTouchCalibration(parameters);
  return true;
}

bool saveTouchCalibration(const uint16_t* parameters) {
  if (!preferences.begin(CALIBRATION_NAMESPACE, false)) {
    Serial.println("Unable to open touch calibration storage for writing.");
    return false;
  }

  const size_t bytesWritten =
      preferences.putBytes(CALIBRATION_KEY, parameters, sizeof(uint16_t) * 8);
  preferences.end();
  if (bytesWritten != sizeof(uint16_t) * 8) {
    Serial.println("Unable to save touch calibration.");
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

void drawTaskbar() {
  drawBeveledPanel(0, TASKBAR_Y, SCREEN_WIDTH, SCREEN_HEIGHT - TASKBAR_Y,
                   COLOR_SURFACE);
  drawBeveledPanel(START_BUTTON_X, START_BUTTON_Y, START_BUTTON_WIDTH,
                   START_BUTTON_HEIGHT,
                   startMenuOpen ? COLOR_PURPLE : COLOR_SURFACE);

  lcd.fillRect(START_BUTTON_X + 7, START_BUTTON_Y + 7, 5, 5, COLOR_PINK);
  lcd.fillRect(START_BUTTON_X + 13, START_BUTTON_Y + 7, 5, 5, COLOR_CYAN);
  lcd.fillRect(START_BUTTON_X + 7, START_BUTTON_Y + 13, 5, 5, COLOR_PURPLE);
  lcd.fillRect(START_BUTTON_X + 13, START_BUTTON_Y + 13, 5, 5, COLOR_TEXT);

  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_TEXT);
  lcd.setTextSize(1);
  lcd.drawString("START", START_BUTTON_X + 24,
                 START_BUTTON_Y + START_BUTTON_HEIGHT / 2);

  drawBeveledPanel(148, START_BUTTON_Y, 84, START_BUTTON_HEIGHT,
                   COLOR_SURFACE);
  lcd.fillCircle(158, START_BUTTON_Y + START_BUTTON_HEIGHT / 2, 3, COLOR_CYAN);
  lcd.setTextColor(COLOR_MUTED);
  lcd.drawString("OFFLINE", 166, START_BUTTON_Y + 9);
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

  uint16_t parameters[8];
  lcd.calibrateTouch(parameters, COLOR_CYAN, COLOR_BACKGROUND, 12);
  calibrationSaveFailed = !saveTouchCalibration(parameters);
}

void drawLauncherCard(const AppInfo& entry, int16_t x, int16_t y,
                      int16_t width, int16_t height) {
  drawBeveledPanel(x, y, width, height, COLOR_SURFACE);
  const int16_t iconSize = height >= 60 ? 30 : 26;
  const int16_t iconX = x + 10;
  const int16_t iconY = y + (height - iconSize) / 2;
  drawBeveledPanel(iconX, iconY, iconSize, iconSize, entry.accent);

  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_BACKGROUND, entry.accent);
  lcd.setTextSize(1);
  lcd.drawString(entry.icon, iconX + iconSize / 2, iconY + iconSize / 2);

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

void drawNetworkMenuRow(const AppInfo& app, int16_t y) {
  const int16_t x = WINDOW_X + 8;
  const int16_t width = MENU_WIDTH - 16;
  drawBeveledPanel(x, y, width, NETWORK_MENU_ROW_HEIGHT, COLOR_SURFACE);
  drawBeveledPanel(x + 5, y + 5, 18, 18, app.accent);

  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_BACKGROUND, app.accent);
  lcd.setTextSize(1);
  lcd.drawString(app.icon, x + 14, y + NETWORK_MENU_ROW_HEIGHT / 2);

  lcd.setTextDatum(lgfx::middle_left);
  lcd.setTextColor(COLOR_TEXT);
  lcd.drawString(app.name, x + 31, y + NETWORK_MENU_ROW_HEIGHT / 2);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.drawString(">", x + width - 11, y + NETWORK_MENU_ROW_HEIGHT / 2);
}

void drawStartMenu() {
  if (!startMenuOpen) {
    return;
  }

  if (networkMenuOpen) {
    drawStartMenuFrame(NETWORK_MENU_Y, NETWORK_MENU_HEIGHT, "NETWORK");

    const int16_t menuItemX = WINDOW_X + 8;
    const int16_t menuItemWidth = MENU_WIDTH - 16;
    drawBeveledPanel(menuItemX, NETWORK_MENU_BACK_TOP, menuItemWidth,
                     NETWORK_MENU_BACK_HEIGHT, COLOR_SURFACE);
    lcd.setTextDatum(lgfx::middle_left);
    lcd.setTextColor(COLOR_CYAN);
    lcd.setTextSize(1);
    lcd.drawString("< CATEGORIES", menuItemX + 10,
                   NETWORK_MENU_BACK_TOP + NETWORK_MENU_BACK_HEIGHT / 2);

    for (size_t i = 0; i < networkAppCount; ++i) {
      const int16_t y =
          NETWORK_MENU_ROW_TOP + i * (NETWORK_MENU_ROW_HEIGHT +
                                      NETWORK_MENU_ROW_GAP);
      drawNetworkMenuRow(networkApps[i], y);
    }
    return;
  }

  drawStartMenuFrame(ROOT_MENU_Y, ROOT_MENU_HEIGHT, "PROGRAMS");
  const int16_t menuItemX = WINDOW_X + 8;
  const int16_t menuItemWidth = MENU_WIDTH - 16;
  drawLauncherCard(settingsApp, menuItemX, ROOT_CATEGORY_TOP, menuItemWidth,
                   ROOT_CATEGORY_HEIGHT);
  drawLauncherCard(networkCategory, menuItemX,
                   ROOT_CATEGORY_TOP + ROOT_CATEGORY_HEIGHT +
                       ROOT_CATEGORY_GAP,
                   menuItemWidth, ROOT_CATEGORY_HEIGHT);
}

void drawHome() {
  drawWindowChrome();

  const int16_t panelX = WINDOW_X + 20;
  const int16_t panelY = WINDOW_Y + 42;
  const int16_t panelWidth = WINDOW_WIDTH - 40;
  drawBeveledPanel(panelX, panelY, panelWidth, 112, COLOR_SURFACE);

  const int16_t logoX = SCREEN_WIDTH / 2 - 10;
  const int16_t logoY = panelY + 14;
  lcd.fillRect(logoX, logoY, 8, 8, COLOR_PINK);
  lcd.fillRect(logoX + 10, logoY, 8, 8, COLOR_CYAN);
  lcd.fillRect(logoX, logoY + 10, 8, 8, COLOR_PURPLE);
  lcd.fillRect(logoX + 10, logoY + 10, 8, 8, COLOR_TEXT);

  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(COLOR_CYAN);
  lcd.setTextSize(2);
  lcd.drawString("VIBE OS 27", SCREEN_WIDTH / 2, panelY + 52);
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

  drawTaskbar();
  drawStartMenu();
}

void drawAppScreen() {
  if (activeApp == nullptr) {
    currentScreen = Screen::Home;
    drawHome();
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

bool isInside(int32_t x, int32_t y, int16_t left, int16_t top,
              int16_t width, int16_t height) {
  return x >= left && x < left + width && y >= top && y < top + height;
}

void openApp(const AppInfo& app) {
  activeApp = &app;
  currentScreen = Screen::App;
  startMenuOpen = false;
  networkMenuOpen = false;
  drawAppScreen();
}

void handleTouch(int32_t x, int32_t y) {
  if (y >= TASKBAR_Y) {
    if (isInside(x, y, START_BUTTON_X, START_BUTTON_Y, START_BUTTON_WIDTH,
                 START_BUTTON_HEIGHT)) {
      if (currentScreen == Screen::App) {
        currentScreen = Screen::Home;
        activeApp = nullptr;
      }
      startMenuOpen = !startMenuOpen;
      if (!startMenuOpen) {
        networkMenuOpen = false;
      }
      drawHome();
    }
    return;
  }

  if (currentScreen == Screen::App) {
    if (isInside(x, y, BACK_BUTTON_X, BACK_BUTTON_Y, BACK_BUTTON_WIDTH,
                 BACK_BUTTON_HEIGHT)) {
      currentScreen = Screen::Home;
      activeApp = nullptr;
      drawHome();
    }
    return;
  }

  if (!startMenuOpen) {
    return;
  }

  const int16_t menuY = networkMenuOpen ? NETWORK_MENU_Y : ROOT_MENU_Y;
  const int16_t menuHeight =
      networkMenuOpen ? NETWORK_MENU_HEIGHT : ROOT_MENU_HEIGHT;
  if (!isInside(x, y, WINDOW_X, menuY, MENU_WIDTH, menuHeight)) {
    startMenuOpen = false;
    networkMenuOpen = false;
    drawHome();
    return;
  }

  if (networkMenuOpen) {
    if (isInside(x, y, WINDOW_X + 8, NETWORK_MENU_BACK_TOP,
                 MENU_WIDTH - 16, NETWORK_MENU_BACK_HEIGHT)) {
      networkMenuOpen = false;
      drawHome();
      return;
    }

    for (size_t i = 0; i < networkAppCount; ++i) {
      const int16_t rowTop = NETWORK_MENU_ROW_TOP +
                             i * (NETWORK_MENU_ROW_HEIGHT +
                                  NETWORK_MENU_ROW_GAP);
      if (isInside(x, y, WINDOW_X + 8, rowTop, MENU_WIDTH - 16,
                   NETWORK_MENU_ROW_HEIGHT)) {
        openApp(networkApps[i]);
        return;
      }
    }
    return;
  }

  if (isInside(x, y, WINDOW_X + 8, ROOT_CATEGORY_TOP, MENU_WIDTH - 16,
               ROOT_CATEGORY_HEIGHT)) {
    openApp(settingsApp);
  } else if (isInside(x, y, WINDOW_X + 8,
                      ROOT_CATEGORY_TOP + ROOT_CATEGORY_HEIGHT +
                          ROOT_CATEGORY_GAP,
                      MENU_WIDTH - 16, ROOT_CATEGORY_HEIGHT)) {
    networkMenuOpen = true;
    drawHome();
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.setRotation(0);
  lcd.setBrightness(200);

  uint16_t calibration[8];
  if (loadTouchCalibration(calibration)) {
    lcd.setTouchCalibrate(calibration);
  } else {
    calibrateTouchOnFirstBoot();
  }

  drawHome();
}

void loop() {
  int32_t x;
  int32_t y;
  const bool touching = lcd.getTouch(&x, &y);

  if (touching && !touchWasDown) {
    handleTouch(x, y);
  }
  touchWasDown = touching;
  delay(20);
}
