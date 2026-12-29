# VaLas workspace

Claude workspace for the VaLas1.0 ESP32 gearbox controller (Mercedes 722.6). Goal: make the
project reproducible to build and stable at runtime. The firmware drives a real gearbox.

## Layout
- `VaLas1.0/`: checkout of https://github.com/IJskonijn/VaLas1.0, branch `Rtos_test`. Its own git repo.
- `docs/library-versions.md`: required libraries and versions, with evidence. Read before touching dependencies.
- `build-*.cmd`, `flash-*.cmd`, `monitor.cmd`, `tools/`: build helpers. They stay out of the repo.
- `.claude/skills/`: skills for this workspace.

In the cloud, this workspace is `/mnt/project-files/claude-workspace` and holds no checkout:
clone the branch to local disk. On Reinier's PC it is `Desktop\projects\claude_VaLas`.

## Rules
- Only project source code goes in `VaLas1.0/`. Never put Claude files there: no CLAUDE.md, skills,
  helper scripts, notes or build output. Run `git status` in it before finishing.
- Keep changes local. No pushes or pull requests until Reinier asks.
- In the cloud, save source changes as a patch in this workspace, because the container disk is temporary.
- Don't upgrade the ESP32 core or a library as a side effect of other work.
- After every source change, build both programs with PlatformIO and fix any compiler errors before reporting back.
- A successful compile says nothing about runtime. Say so when a change was not tested on hardware.

## Build
PlatformIO, with every version pinned. There are two separate programs:
- Controller: `VaLas1.0/platformio.ini`, `build-controller.cmd`, `flash-controller.cmd`.
- Gear lever simulator, for a second ESP32 with an MCP2515:
  `VaLas1.0/CanBus_GearLeverSimulatorTest/platformio.ini`, `build-simulator.cmd`, `flash-simulator.cmd`.

Keep the versions in both `platformio.ini` files and `tools/build.sh` equal.
- The flash scripts ask for a port, so the wrong board isn't overwritten. `monitor.cmd` opens the first
  free, most likely ESP32 port, so run it twice for two boards. Opening it restarts the ESP32.
  `monitor.cmd --no-reset` avoids that.
- The build and flash scripts use `tools/pio.cmd`, `monitor.cmd` uses `tools/monitor.py`. Both run the PlatformIO in `%USERPROFILE%\.platformio`.
- Flashing changes a real gearbox controller. Only Reinier flashes, unless they ask for it.
- `tools/build.sh` is the fallback for Linux, using Arduino CLI with the same versions.

## Code
- `VaLas_Controller/VaLas_Controller.ino` starts five FreeRTOS tasks, `loop()` is empty.
  Core 0: gear lever, shift control. Core 1: display, web config, sensors.
- `ShiftControl` is used without a throttle sensor, `ShiftControlV2` with one.
- `ShiftConfig` holds the web UI and the settings in SPIFFS. `Gearlever_CAN` reads the lever through
  the ESP32's own CAN controller (`driver/can.h`) and an SN65HVD230. Only the simulator uses an MCP2515.
- `CanBus_GearLeverSimulatorTest/` is a separate test sketch that needs only `mcp_can`.

## Skills
Use `skill-finder` when a task needs expertise that is missing. Read a third-party skill, including
its scripts, before installing it, and install it in this workspace only.
