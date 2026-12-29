# VibeOS

**Version:** `0.1.1` — stable release.

> **SD card required:** VibeOS requires a mounted FAT32 microSD card to
> function properly. System settings, touch calibration, Lua modules, and
> application assets depend on the card. Without it, the firmware can only
> provide limited recovery functionality and SD-backed settings cannot persist.

VibeOS is an ESP32 app launcher for a Cheap Yellow Display (CYD). Built-in and
SD-card Lua apps share its display, touch input, and device services. The initial
proof of concept provides a Windows 95-inspired desktop shell. Its Start menu
lists Settings and app categories, including Network.
Settings provides persistent display brightness, touchscreen recalibration,
Wi-Fi selection/reconnect/forget controls, SD-card capacity and free-space
information with eject/remount and formatting controls, power settings, system
information, and a confirmed restore-defaults action.
The home screen displays the firmware version.

## Hardware

- ESP32 CYD with a 320x240 touchscreen, used in portrait orientation
- microSD card in the CYD slot; the firmware checks it during boot and displays
  a persistent home-screen warning if the card is unavailable. After the launcher
  appears, it offers to format an unmountable card; formatting erases all card
  data and reboots the device when successful.
- USB cable for programming and serial monitoring

An animated boot screen reports Wi-Fi settings, touch calibration, and SD-card
mounting progress before opening the launcher.

## SD card apps

Built-in apps are registered in `include/apps.h`. Additional apps can be copied
to the SD card as Lua modules; VibeOS discovers valid modules at boot and lists
them under their manifest category in Start. The module folder name must match
its lowercase ID. Categories are created from module manifests, so modules
assigned `"category": "Network"` appear alongside built-in Network apps; other
category names create their own launcher entries. A missing category defaults
to `Other`.

```text
/
├── Modules/
│   └── hello/
│       ├── manifest.json
│       ├── main.lua
│       ├── assets/       # Module-specific images and files
│       ├── lib/          # Module-specific Lua libraries
│       └── data/         # Created automatically for module data
├── Updates/
│   └── update-v0.1.1-stable.bin
├── Shared/
│   ├── Assets/           # Shared JPG assets
│   └── Lua/              # Shared Lua libraries
└── .vibeos/              # Hidden OS files
    └── system/
        ├── settings.json # Display and power settings
        └── touch.cal     # Touchscreen calibration
```

The card's `Modules`, `Updates`, `Shared`, and hidden `.vibeos` folders are
created automatically. To try the included example, copy
`examples/sdcard/Modules/hello` into the card's `Modules` folder, then restart
or eject/remount the card in Settings. Each module needs a `manifest.json`:

```json
{
  "id": "hello",
  "name": "Hello",
  "category": "Examples",
  "version": "1.0.0",
  "summary": "Example Lua module",
  "icon": "H",
  "apiVersion": 1,
  "entry": "main.lua"
}
```

For example, set a module's category to `"Network"` to list it under Network.
Category labels may contain letters, numbers, spaces, hyphens, and underscores
and are limited to 15 characters. Categorization only controls launcher
placement; converting a built-in app such as IP Scanner to an SD module also
requires porting its implementation and adding any missing runtime APIs.

Modules can define `onStart()`, `onDraw()`, `onTouch(x, y)`,
`onUpdate(elapsedMs)`, and `onStop()` callbacks. The restricted `vibe` API
provides drawing (`clear`, `text`, `rect`, `fillRect`, `line`), `millis`, `log`,
module/shared image loading, module data read/write, and `require` for module
or shared Lua libraries. Lua has a 48 KiB memory limit, a 24 KiB per-script
limit, and a per-callback instruction limit. It does not expose file, OS, debug,
or dynamic-code-loading libraries. Modules and firmware images are not
authenticated; only install code from sources you trust.

VibeOS mounts the card before loading settings or initializing the launcher.
Display brightness, power timings, and touchscreen calibration are stored in
`/.vibeos/system`; existing values in flash are migrated to the card on first
boot. Wi-Fi credentials remain in ESP32 nonvolatile storage rather than
plaintext on the removable card. Power Settings offers independent screen-dim
and screen-sleep timings of 1, 5, 15, 30, or 60 minutes. The dimmer reduces the
backlight to 25% of its configured brightness; sleep turns it off. Touching the
screen restores brightness and wakes the display. Restore Defaults removes the
SD system settings and calibration, clears saved Wi-Fi, and restarts the
device.

The firmware, hardware drivers, and procedurally drawn launcher remain in flash;
they are executable code, not SD-loadable assets. App scripts and their assets
belong on the SD card in `Modules` and `Shared`. Firmware images are staged on
the SD card but installed into flash.

## SD firmware updates

Place firmware images in `/Updates` with names matching `update*.bin`, such as
`update-v0.1.1-stable.bin`. If multiple versioned stable images are present,
the updater selects the numerically highest version. Open **Settings > Firmware
Update** and confirm the on-screen prompt. A successful update reboots the
device. Install only firmware images you trust.

The dual-OTA partition layout in `partitions.csv` must be flashed to the device
before using SD firmware updates. A normal PlatformIO upload flashes the
partition table; changing layouts can make existing on-device filesystem data
inaccessible.

## Build and upload

Open this directory in VS Code with PlatformIO, or run:

```sh
pio run -e cyd
pio run -e cyd -t upload
pio device monitor -e cyd
```

The board is configured as `esp32dev` with the ST7789 CYD display and XPT2046 touchscreen.
