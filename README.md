# VibeOS

**Version:** `0.1.0-alpha.1` — early alpha, not intended for general use.

VibeOS is an ESP32 app launcher for a Cheap Yellow Display (CYD). Apps are built
into the firmware and share its display, touch input, and device services. The
initial proof of concept provides a Windows 95-inspired desktop shell. Its Start
menu lists Settings and Network; Network opens Wi-Fi, IP Scanner, and Port
Scanner. The midnight-navy interface uses neon magenta, cyan, and purple accents.

## Hardware

- ESP32 CYD with a 320x240 touchscreen, used in portrait orientation
- USB cable for programming and serial monitoring

## App model

Apps are registered in `include/apps.h` and compiled into the firmware. The
Start menu opens categories, and Network drills down to its available app
previews. App functionality will be added incrementally, beginning with the
shared app/navigation foundation, then settings and Wi-Fi connectivity,
followed by local IP and port scanning.
The touchscreen is calibrated on first boot, with calibration values saved to the
ESP32's nonvolatile storage for later boots.

## Build and upload

Open this directory in VS Code with PlatformIO, or run:

```sh
pio run -e cyd
pio run -e cyd -t upload
pio device monitor -e cyd
```

The board is configured as `esp32dev` with the ST7789 CYD display and XPT2046 touchscreen.
