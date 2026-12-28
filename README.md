# VibeLauncher

VibeLauncher is an ESP32 firmware launcher for a Cheap Yellow Display (CYD).
The initial goal is to browse available firmware options and install them from the board.

## Hardware

- ESP32 CYD with a 320x240 touchscreen
- USB cable for programming and serial monitoring

## Build and upload

Open this directory in VS Code with PlatformIO, or run:

```sh
pio run -e cyd
pio run -e cyd -t upload
pio device monitor -e cyd
```

The board is configured as `esp32dev` with the ST7789 CYD display and XPT2046 touchscreen.
