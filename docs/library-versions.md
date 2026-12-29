# Required libraries and versions

Checked on 2026-12-27 against `Rtos_test` at `d3033ec`.

## Install these

| Component | Version | Exact source | How sure |
|---|---|---|---|
| ESP32 Arduino core (Boards Manager, "esp32 by Espressif") | **1.0.6** | tag `1.0.6` | Strong evidence, not stated in `libs/others.txt` |
| ArduinoJson | **6.19.4** | tag `v6.19.4` (`67b6797`) | Stated in `libs/others.txt` |
| U8g2 | **2.32.15** | tag `2.32.15` (`eadc90a`) | Stated in `libs/others.txt` |
| MCP_CAN_lib (coryjfowler), simulator only | **1.5.0** | tag `1.5.0` (`5439f06`) | Version stated, exact snapshot not certain |
| ESP32WebServer | **1.0** | `libs/ESP32WebServer-master.zip`, identical to Pedroalbuquerque/ESP32WebServer `e20bbfa` | Bundled in the repo |

These come with the core, so never install them separately: WiFi, SPIFFS, FS, SPI, Wire, and the
`driver/*`, `esp_adc_cal` and `esp_log` headers. Core 1.0.6 uses compiler
xtensa-esp32-elf-gcc 1.22.0-97-gc752ad5-5.2.0 and esptool 3.0.0.

Board settings: ESP32 Dev Module, PSRAM off, default partitions, 240 MHz, QIO, 80 MHz, 4 MB.

## Evidence for core 1.0.6
- `.vscode/c_cpp_properties.json` has the author's include paths, all in `esp32\1.0.6`.
- The boot log in `docs/SHIFT_CONTROL_V2_PLAN.md` (first committed 2026-09-19) shows segment sizes 1216, 10944
  and 6388 and entry `0x400806b4`. The QIO 80 MHz bootloaders of 1.0.5 and 1.0.6 match exactly.
  Those of 1.0.3 and 1.0.4 do not. The log alone can't separate 1.0.5 from 1.0.6.

## MCP_CAN snapshot
`others.txt` says `MCP_CAN_lib-master 1.5.0`, so it was a download of the master branch. Master
reported 1.5.0 from 2021-12-15 to 2023-06-24, while the code changed several times (send timeout,
selectable SPI bus). Tag 1.5.0 is the first of those. Comparing the author's `mcp_can.cpp` with
the tag would settle it.

## Compile results
One component changed at a time from the set above. Nothing here was run on hardware.

| Build | Result | Flash | Static RAM |
|---|---|---|---|
| Set above | compiles | 901,946 | 57,388 |
| Simulator sketch, set above | compiles | 212,418 | 13,528 |
| Controller with SN65HVD230 code, no MCP_CAN | compiles | 901,226 | 57,308 |
| Core 2.0.17 | compiles | 927,669 | 63,612 |
| ArduinoJson 6.21.6 | compiles | 900,846 | 57,388 |
| ArduinoJson 7.4.3 | compiles | 908,198 | 45,188 |
| MCP_CAN 1.5.1 | compiles | 901,958 | 57,396 |
| U8g2 2.37.1 | compiles | 901,842 | 57,388 |
| Core 3.0.0 or newer | not built; cannot compile | - | - |

Core 3.0.0 removed `ledcSetup` and `ledcAttachPin`, which `VaLas_Controller.ino` calls. See
Espressif's 2.x to 3.0 migration guide. Boards Manager offers the newest core by default.

The other versions compile, so a wrong one gives no warning. ArduinoJson 7 also moves
`StaticJsonDocument` to the heap, which changes runtime memory use.

## PlatformIO
`VaLas1.0/platformio.ini` pins the same versions: platform espressif32 3.5.0, core 1.0.6 (3.10006.210326), compiler 5.2.0 (2.50200.97). U8g2 comes from GitHub because the PlatformIO registry lacks 2.32.15. Flash use is about 29 KB higher than the Arduino CLI build, cause not known.
