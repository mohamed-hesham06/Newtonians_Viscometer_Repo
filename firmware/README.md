# Viscometer Firmware

Firmware for a rotational viscometer that measures dynamic viscosity (cP), kinematic viscosity (cSt), temperature (°C) and rotational speed (rpm) of Newtonian fluids. Torque is measured with **two sensors (motor current + load cell)** and combined by sensor fusion for maximum accuracy.

## Design rules

1. **Layers:** drivers (hardware) → core (pure math) → app (state machine) → ui. A layer only talks to the layer below it.
2. **Contracts first:** `include/types.h` and the driver headers are frozen early. Everyone codes against headers, not against each other's code.
3. **No `delay()`** in the main flow. Every module has an `update()` called each loop, so the Abort button always works.
4. **No magic numbers.** Every tunable value lives in `include/config.h`.
5. **Core is pure:** no hardware calls in `src/core/`, so it can be unit-tested on a PC.
6. **Every driver has a mock** so nobody waits for hardware.

## Project tree

```
viscometer/
├── platformio.ini
├── README.md
├── .gitignore
├── include/
│   ├── config.h
│   └── types.h
├── src/
│   ├── main.cpp
│   ├── drivers/
│   │   ├── scale.h/.cpp
│   │   ├── temperature.h/.cpp
│   │   ├── motor.h/.cpp
│   │   ├── torque_current.h/.cpp
│   │   ├── torque_loadcell.h/.cpp
│   │   ├── rev_sync.h/.cpp
│   │   └── buttons.h/.cpp
│   ├── core/
│   │   ├── viscosity.h/.cpp
│   │   ├── validity.h/.cpp
│   │   ├── stats.h/.cpp
│   │   ├── fusion.h/.cpp
│   │   └── torque_model.h/.cpp
│   ├── app/
│   │   ├── state_machine.h/.cpp
│   │   └── session.h/.cpp
│   └── ui/
│       ├── display.h/.cpp
│       └── menu.h/.cpp
├── mocks/
├── test/
│   ├── test_viscosity/
│   ├── test_validity/
│   ├── test_fusion/
│   └── test_state_machine/
├── tools/
│   ├── calibration/
│   └── datalog/
└── docs/
```

## What each folder contains

### `include/`: shared contract
| File | Contents |
|---|---|
| `types.h` | `Measurement`, `State`, `Quality`, `TorqueEstimate`, `FusedTorque`, `ITorqueSensor`. Changes need lead review. |
| `config.h` | Pin numbers, spindle/beaker geometry, geometry constant, Kt, I0(rpm) friction table, sigma coefficients, speed presets per fluid (water / glycerin / oil), averaging revs (3), chi threshold, timeouts. |

### `src/main.cpp`
Only `setup()` (init everything) and `loop()` (update buttons, check abort, update state machine, render display). No logic.

### `src/drivers/`: hardware layer (one pair of files per device)
| Module | Must provide | Requirement it serves |
|---|---|---|
| `scale` | `tare()`, `readGrams()` (HX711) | Mass → density → kinematic viscosity |
| `temperature` | `readC()` (DS18B20) | Temperature recorded and displayed (°C) |
| `motor` | `start(rpm)`, `stop()`, `getRpm()` | Speed set per fluid type; rpm display |
| `torque_current` | Rev-averaged `TorqueEstimate` from current sensor | Torque source #1 |
| `torque_loadcell` | Rev-averaged `TorqueEstimate` from reaction load cell | Torque source #2 (primary reference) |
| `rev_sync` | Encoder/hall index, whole-revolution windows | "Average over 3 whole revolutions" |
| `buttons` | Debounced events, abort flag | Abort stops the motor at any step |

### `src/core/`: pure logic, no hardware
| Module | Must provide | Requirement it serves |
|---|---|---|
| `viscosity` | torque, rpm, geometry, density → µ (cP), ν (cSt) | Dynamic and kinematic viscosity |
| `validity` | Range check, Reynolds/Taylor number, quality flag | Flow-regime validity limits (Section 2.5) |
| `stats` | Averaging, stability detection | "Wait until stable", timeout error |
| `fusion` | `fuse(a, b)` → fused torque, sigma, chi, consistency | Sensor fusion and disagreement flag |
| `torque_model` | Sigma functions, friction map I0(rpm), Kt | Meaningful uncertainties for fusion |

### `src/app/`
| Module | Contents |
|---|---|
| `state_machine` | The flowchart: IDLE → SELECT → WEIGH → READ_T_START → START_MOTOR → WAIT_STABLE → AVG_TORQUE → STOP_MOTOR → COMPUTE → SHOW (+ ERROR). Decides what happens next; does no work itself. |
| `session` | Holds the current `Measurement`. |

### `src/ui/`
| Module | Contents |
|---|---|
| `display` | One explicit numeric value each for temperature (°C), rpm, dynamic viscosity (cP), kinematic viscosity (cSt), plus mass and quality flag. |
| `menu` | Spindle, beaker and fluid type selection. |

### `mocks/`
One fake per driver, same interface as the real driver, returning plausible numbers. Used for UI, state machine and PC tests.

### `test/`: PC unit tests (`pio test -e native`)
| Folder | Tests |
|---|---|
| `test_viscosity` | Known results for water and glycerin at known temperatures |
| `test_validity` | Range and Taylor-number thresholds |
| `test_fusion` | Weighting, single-sensor fallback, disagreement detection |
| `test_state_machine` | Full flow with mock drivers, abort and timeout paths |

### `tools/`
| Folder | Contents |
|---|---|
| `calibration/` | Sketches for: load cell (known masses on lever arm), current (fit T = Kt·(I − I0(rpm)) against load cell), geometry constant (reference fluid at known temperature), scale. |
| `datalog/` | Serial CSV logger: timestamp, rpm, current, load cell counts, temperature, state. Every test run is saved. |

### `docs/`
Wiring diagrams, equations, calibration data, raw test logs (water, glycerin, opaque oil), photos, and each member's report section.

## Team workflow

- `main` always works. Never commit directly to it.
- One branch per module: `feature/scale`, `feature/motor`, etc.
- Open a pull request; another member reviews; the lead merges.
- Only the lead edits `types.h` and `config.h` (others request changes via PR).
- Commit small and often. Pull from `main` before starting each day.

## Build, compile and upload

### 1. One-time setup
1. Install **VS Code**.
2. Install the **PlatformIO IDE** extension (Extensions tab → search "PlatformIO").
3. Install **Git**, then clone the repo and open the `viscometer/` folder in VS Code.
4. PlatformIO downloads the toolchain and the libraries listed in `platformio.ini` automatically on first build (internet needed once).

### 2. Choose your board
Open `platformio.ini` and set the board to match your hardware, for example:

```ini
[env:esp32]
platform = espressif32
board = esp32dev
framework = arduino
```

For an Arduino Uno use `platform = atmelavr`, `board = uno`. For a Mega use `board = megaatmega2560`. Add the libraries you use under `lib_deps`, for example:

```ini
lib_deps =
    bogde/HX711
    milesburton/DallasTemperature
    paulstoffregen/OneWire
```

### 3. How compilation works
PlatformIO compiles **every `.cpp` file in `src/`** and links them together with the libraries into one firmware file. `main.cpp` provides `setup()` and `loop()` and uses the other modules through their headers. `include/` is on the include path (`-Iinclude -Isrc`), so any file can write `#include "types.h"` or `#include "config.h"`.

### 4. Build
- VS Code bottom bar: click the **✓ (Build)** icon, or
- Terminal: `pio run -e esp32`

Fix any errors before uploading.

### 5. Upload to the board
1. Connect the board by USB.
2. Click the **→ (Upload)** icon in the bottom bar, or run `pio run -e esp32 -t upload`.
3. ESP32 only: if upload hangs on "Connecting...", hold the **BOOT** button on the board until it starts.

### 6. View output and log data
- Click the **plug (Serial Monitor)** icon, or run `pio device monitor` (115200 baud).
- Save the CSV output to `docs/` for the report.

### 7. Run unit tests on the PC (no board needed)
```
pio test -e native
```

### 8. Common problems
| Problem | Fix |
|---|---|
| Board not detected | Try another USB cable (some are power-only); install the CH340/CP210x driver |
| "Multiple definition" error | Code was put in a `.h` instead of a `.cpp`, or `#pragma once` is missing |
| "No such file" for a header | Check the filename and that it is in `include/` or `src/` |
| Upload fails on ESP32 | Hold the BOOT button during "Connecting..." |
| Sketch too big | Use a board with more flash, or remove unused libraries |