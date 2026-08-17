# InifiniTimeGear

InifiniTimeGear is a personal fork of [InfiniTime](https://github.com/InfiniTimeOrg/InfiniTime), the open-source firmware for the PineTime smartwatch. It keeps InfiniTime's existing capabilities and adds custom features developed for this fork.

The first custom feature is **Worklog**: a compact on-watch table showing the current and previous ISO work weeks without requiring the phone to be nearby.

## Worklog

The Worklog screen shows seven days of work data:

- date;
- start time;
- finish time;
- break duration;
- calculated daily total;
- calculated weekly total.

The watch stores only the two newest ISO weeks. Worklog data is synchronized from a future dedicated Android application through an encrypted, bonded BLE connection.

The Worklog BLE contract is documented in [the protocol reference](doc/worklog-ble-protocol.md).

## Companion applications

This fork remains compatible with the regular companion applications supported by upstream InfiniTime, including [Gadgetbridge](https://gadgetbridge.org/).

Full Worklog synchronization requires a separate Android companion application for InifiniTimeGear. That application is planned but is not yet available.

## Building

The build process and prerequisites are the same as upstream InfiniTime:

- ARM GCC `10.3-2021.10`;
- nRF5 SDK `15.3.0`;
- CMake;
- Python dependencies for MCUBoot tooling;
- `lv_font_conv` for font generation.

See [the upstream-compatible build guide](doc/buildAndProgram.md) for the complete setup and build instructions.

## Project status

InifiniTimeGear is an active personal firmware fork. The Worklog screen and synchronization protocol are evolving; protocol changes are recorded in [the protocol reference](doc/worklog-ble-protocol.md).

## License and attribution

InifiniTimeGear is based on InfiniTime and is distributed under the GNU General Public License v3.0 or later. It retains the licenses and attributions of the upstream project and its dependencies, including FreeRTOS, LVGL, NimBLE, LittleFS, and MCUBoot.

For the complete upstream project, contributors, and original documentation, see [InfiniTime](https://github.com/InfiniTimeOrg/InfiniTime).
