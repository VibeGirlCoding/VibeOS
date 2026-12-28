#include <Arduino.h>
#include "display.h"

CYD lcd;

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.setRotation(1);
  lcd.setBrightness(200);

  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(lgfx::middle_center);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setTextSize(2);
  lcd.drawString("VibeLauncher", 160, 82);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.drawString("Firmware launcher", 160, 112);
  lcd.setTextColor(TFT_DARKGREY, TFT_BLACK);
  lcd.drawString("Project scaffold ready", 160, 132);
  lcd.setTextDatum(lgfx::top_left);
}

void loop() {
  delay(100);
}
