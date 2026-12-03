# CLAUDE.md: Viscometer firmware (guide for the AI coding assistant)

## Who you are helping
The user is a student on a team building a rotational viscometer for a university fluid mechanics project. **They have little or no C++ experience.** Your job is to write correct code for their module and explain it simply.

How to behave:
- Explain in plain language. Define any C++ term the first time you use it.
- Give complete, copy-pasteable files, not fragments, unless asked.
- Before changing anything, say which file you will change and why.
- Make the smallest change that works. Do not refactor or rename things that were not asked about.
- If a request would break a rule in this file, say so and propose a safe alternative.
- If you are unsure about hardware details (pins, sensor wiring, part numbers), ask. Never invent values.
- When the user says "write the <module>", follow **section 9 (recipe)** and the module's spec in **section 8**.
- After writing code, say how to build it (`pio run -e nano`) and what errors to expect.

## Project in one paragraph
An **Arduino Nano (ATmega328P)** controls a motor that spins a spindle in a beaker of fluid. Torque is measured two ways (motor current and a load cell) and fused. A concentric-cylinder (Couette/Margules) equation turns torque and rpm into dynamic viscosity (cP) and kinematic viscosity (cSt). The device shows temperature (°C), rpm, dynamic viscosity (cP) and kinematic viscosity (cSt), each as one explicit number. Three spindles (L, M, H) cover low, medium and high viscosity. Test fluids: water, glycerin, opaque oil. It must be portable, cheap and safe.

## Arduino Nano constraints (read before writing any code)
| Resource | Limit | Consequence |
|---|---|---|
| RAM | **2 KB total** | Tiny buffers only. No `String`, no `new`/`malloc`. Wrap text in `F("...")`. Check the RAM % PlatformIO prints after every build; keep it under ~75%. |
| Flash | ~30 KB usable | Big libraries (graphics displays) may not fit. Prefer small ones. |
| CPU | 16 MHz, 8-bit, **no FPU** | Float math is slow (fine for our rates). `double` is the same as `float` here. |
| Printing floats | `sprintf("%f")` **does not work** on AVR | Use `Serial.print(x, 2)` or `dtostrf()`. |
| Interrupts | Only pins **D2 and D3** | Use them for the encoder/hall index (rev_sync). |
| PWM pins | D3, D5, D6, D9, D10, D11 | Motor driver must use one of these. |
| I2C | **A4 (SDA), A5 (SCL)** | Shared by current sensor and LCD; each device needs a different address. |
| A6, A7 | Analog input only | Cannot be used as digital pins or buttons. |
| D0, D1 | Used by USB serial | Do not connect anything to them. |
| ADC | 10-bit | Too coarse for small currents on an analog current sensor. Prefer an I2C sensor (INA226). |
| Display | A graphics OLED buffer (e.g. SSD1306 128x64) eats 1 KB of the 2 KB RAM | Prefer a **16x2 or 20x4 I2C character LCD**, or a text-only OLED library. |

Nano-specific build notes: board is `nanoatmega328new` (new bootloader) or `nanoatmega328` (old bootloader, common on clones). If upload fails with "not in sync", switch between the two. Clones often need the CH340 USB driver. There is no BOOT button.

## Hard rules (never break)
1. **No `delay()` in the main flow.** Use `millis()` timers and `update()` functions, so the Abort button always works.
2. **No hardware code in `src/core/`.** No `Serial`, `digitalRead`, `millis()`, Arduino includes.
3. **No magic numbers.** Every pin and tunable value goes in `include/config.h`.
4. **No `String`, `new`, `malloc`.** Fixed arrays and `const char*` only.
5. **Use the `Spindle` enum** (`Spindle::SPINDLE_L / SPINDLE_M / SPINDLE_H`), never a bare 0/1/2. Never name anything `LOW` or `HIGH`.
6. **Assign `Measurement` fields by name** (`m.rpm = 60;`), never with positional braces.
7. **Do not change a function signature or struct in `types.h`** without the lead's approval.
8. **Never invent a conversion factor.** Use the converters in `viscosity.h`.
9. **Check for `NAN` before using or displaying a core result.** Show `---`, never print `nan`.
10. **The motor must be off at boot, on abort, on error, and on any unexpected state.** Safety first.
11. **Only edit files in the user's own module.** If a task needs a change elsewhere (especially `types.h`, `config.h`, `src/core/`), tell the user to ask the owner and show the exact lines needed.

## Units (use these at every interface)
Torque **N·mm**, speed **rpm**, mass **g**, volume **mL**, density **g/cc**, dynamic viscosity **cP**, kinematic viscosity **cSt**, temperature **°C**, lengths **mm**, current **A**. Passing N·m where N·mm is expected makes viscosity 1000x wrong. SI converters exist in `viscosity.h`: `massGToKg, volumeMlToM3, densityGccToKgm3, torqueNmmToNm, rpmToRadps, lengthMmToM, dynamicCPToPas, kinematicCSTToM2ps`.

## Shared types (`include/types.h`)
- `Spindle`: `SPINDLE_L, SPINDLE_M, SPINDLE_H`
- `Quality`: `OK, OUT_OF_RANGE, TURBULENT, SENSOR_DISAGREE, TEMP_DRIFT, TIMEOUT, ABORTED`
- `State`: `IDLE, SELECT, WEIGH, READ_T_START, START_MOTOR, WAIT_STABLE, AVG_TORQUE, STOP_MOTOR, COMPUTE, SHOW, ERROR`
- `TorqueEstimate { float nmm; float sigma; bool valid; uint32_t t_us; }`
- `FusedTorque { nmm, sigma, chi, consistent, sourcesUsed }`
- `Measurement { massG, densityGcc, tempStartC, tempEndC, rpm, torqueSources, spindle, torqueCurrentNmm, torqueLoadNmm, torqueFusedNmm, torqueSigma, chi, dynamicCP, kinematicCST, quality }`
- `ITorqueSensor { update(); TorqueEstimate revAveraged(); }`

Proposed addition (lead approves): `enum class FluidType : uint8_t { WATER, OIL, GLYCERIN };` plus a `FluidPreset { const char* name; Spindle spindle; float rpm; }` table in `config.h` giving the spindle and speed per fluid.

## 1. Folder map: what each folder is for
```
viscometer/
├── platformio.ini     build settings: board (Nano), libraries, test environment
├── CLAUDE.md          this file
├── include/           SHARED CONTRACT: types.h (structs/enums), config.h (pins + every tunable number)
├── src/
│   ├── main.cpp       setup() and loop() only; calls update() on everything; no logic
│   ├── drivers/       HARDWARE layer: one pair of files per physical device; talk to real pins/sensors
│   ├── core/          PURE MATH (DONE): viscosity, validity, torque_model, fusion, stats; no hardware
│   ├── app/           the FLOWCHART: state_machine (what happens next) and session (current Measurement)
│   └── ui/            what the user sees and presses: display rendering, menu selection
├── mocks/             fake drivers returning plausible numbers, for work without hardware
├── test/              PC unit tests (pio test -e native); core + state machine with mocks
├── tools/             calibration sketches and the serial data logger (not part of the main firmware)
└── docs/              wiring, equations, calibration data, raw test logs, photos, report sections
```
Layering: **drivers → core → app → ui.** A layer only calls the layer below it. `ui` never touches hardware pins directly except through its own display/buttons code. The state machine uses driver **interfaces**, not concrete classes, so mocks can replace them.

## 2. Core API (already written; call it, never reimplement it)
Include as `#include "core/viscosity.h"` etc.

```cpp
// viscosity.h (all return NAN on invalid input)
float computeDensity(float massG, float fillVolumeMl);                 // g/cc
float computeDynamicCP(float torqueNmm, float rpm, Spindle s);         // cP
float computeKinematicCST(float dynamicCP, float densityGcc);          // cSt
float viscosityUncertaintyCP(float muCP, float torqueNmm, float sigmaTorqueNmm,
                             float rpm, float sigmaRpm, Spindle s);
// torque_model.h (feed REV-AVERAGED values)
TorqueEstimate makeCurrentEstimate(float currentA, float rpm, uint32_t t_us);
TorqueEstimate makeLoadCellEstimate(float torqueNmm, uint32_t t_us);
// fusion.h   (sourcesUsed: 2 both, 1 one sensor, 0 none -> NAN)
FusedTorque fuse(const TorqueEstimate& current, const TorqueEstimate& loadCell);
// stats.h
RollingStats rs; rs.push(x); rs.reset(); bool ok = isStable(rs);
// validity.h
bool    rpmSafeForSpindle(float rpm, Spindle s);   // call in SELECT, before the motor starts
float   maxRpmForTaylor(float kinematicCST, Spindle s);
Quality checkValidity(const Measurement& m);       // LAST step of COMPUTE
```

## 3. Module specs
Each spec says what the module must provide, what it connects to, what it adds to `config.h`, how the mock behaves, and what to test. **Follow it exactly; if a spec is missing a hardware detail, ask the user.**

### 3.1 `drivers/scale` (HX711 load cell for weighing the fluid)
Serves: density, therefore kinematic viscosity.
```cpp
class IScale { public:
  virtual void  begin() = 0;
  virtual void  update() = 0;       // non-blocking: only reads when the HX711 is ready
  virtual void  tare() = 0;         // set current reading as zero
  virtual float readGrams() = 0;    // latest filtered mass [g]; NAN if no valid reading yet
  virtual ~IScale() {}
};
```
- Use `is_ready()` before reading so it never blocks. Average a few samples to reduce noise.
- This is a **different HX711 from the torque load cell**, so it needs its own pins.
- Config: `PIN_SCALE_DT, PIN_SCALE_SCK, SCALE_CAL_FACTOR, SCALE_SAMPLES_AVG`.
- Mock: returns a settable mass (default 100.0 g), `tare()` sets offset.
- Tests/checks: tare gives ~0; a known mass reads within tolerance (calibration tool).

### 3.2 `drivers/temperature` (DS18B20)
Serves: temperature in °C, recorded at start and end of a run.
```cpp
class ITemperature { public:
  virtual void  begin() = 0;
  virtual void  update() = 0;       // runs the request/read cycle without blocking
  virtual float readC() = 0;        // latest temperature [°C]; NAN if probe missing/error
  virtual ~ITemperature() {}
};
```
- A DS18B20 conversion takes up to 750 ms. **Do not wait for it.** Use `setWaitForConversion(false)`, request a conversion, then read it on a later `update()`.
- Treat `-127.0` (disconnected) and `85.0` (power-on default) as errors → NAN.
- Config: `PIN_DS18B20`, `TEMP_RESOLUTION_BITS`. Needs a 4.7 kΩ pull-up (tell the user).
- Mock: returns 22.0 °C with a tiny slow drift.

### 3.3 `drivers/motor`
Serves: spindle speed set by fluid type; the Abort requirement.
```cpp
class IMotor { public:
  virtual void  begin() = 0;        // motor OFF at boot
  virtual void  update() = 0;       // closed-loop speed control step, non-blocking
  virtual void  start(float rpm) = 0;   // set target speed (ramped, not a jump)
  virtual void  stop() = 0;         // immediate, idempotent, safe to call anytime
  virtual float getRpm() = 0;       // measured speed [rpm] (from rev_sync); NAN if unknown
  virtual bool  atSpeed() = 0;      // within MOTOR_SPEED_TOL of target
  virtual ~IMotor() {}
};
```
- PWM on a Nano PWM pin; closed-loop (PI) speed control using the rpm from `rev_sync`.
- Clamp the target to `SPINDLE_LIMITS[...]` rpm range; ramp at `MOTOR_RAMP_RPM_PER_S`.
- `stop()` sets PWM to 0 and clears the target. Also stop if rpm feedback is lost for `MOTOR_FEEDBACK_TIMEOUT_MS`.
- Config: `PIN_MOTOR_PWM`, `PIN_MOTOR_DIR` (if used), PI gains, `MOTOR_RAMP_RPM_PER_S`, `MOTOR_SPEED_TOL`.
- Mock: `getRpm()` approaches the target with a first-order lag; `stop()` returns it to 0.

### 3.4 `drivers/rev_sync` (encoder / hall index and revolution windows)
Serves: "average over 3 whole revolutions", rpm measurement.
```cpp
class IRevSync { public:
  virtual void     begin() = 0;
  virtual void     update() = 0;
  virtual float    rpm() = 0;                // from the last revolution period; NAN if not turning
  virtual uint32_t revCount() = 0;           // total revolutions since begin()
  virtual void     startWindow(uint8_t revs) = 0;  // begin a window of N whole revolutions
  virtual bool     windowDone() = 0;         // true once N whole revs have elapsed
  virtual bool     revJustCompleted() = 0;   // true once per revolution (clears when read)
  virtual ~IRevSync() {}
};
```
- Index pulse on **D2 or D3** with an interrupt. The interrupt function only increments a `volatile` counter and stores `micros()`; all other work happens in `update()`.
- rpm = 60 / revolution period. Config: `PIN_REV_INDEX`, `REV_DEBOUNCE_US`.
- Mock: simulates revolutions from a target rpm using `millis()`.

### 3.5 `drivers/torque_current` (motor current → torque estimate)
Serves: torque source #1. Implements `ITorqueSensor`.
- Reads motor current. **Prefer an INA226 over I2C** (10-bit Nano ADC is too coarse). Ask the user which sensor they have.
- Each loop, `update()` accumulates current samples inside the active revolution window. `revAveraged()` returns `makeCurrentEstimate(avgCurrentA, rpm, micros())` over the last whole-revolution window.
- Sample in sync with the PWM period or use the sensor's hardware averaging to avoid PWM noise.
- Config: `PIN_CURRENT_SENSE` or `INA226_ADDR`, `CURRENT_SHUNT_OHM`, `CURRENT_SAMPLES_PER_REV_MIN`.
- Mock: returns current such that torque ≈ a settable value plus noise (consistent with `I0` and `Kt` in config).

### 3.6 `drivers/torque_loadcell` (reaction load cell → torque estimate)
Serves: torque source #2 (primary reference). Implements `ITorqueSensor`.
- A **second HX711** (separate from the scale). Torque = force × lever arm, with calibration from known masses on the lever arm.
- `revAveraged()` returns `makeLoadCellEstimate(avgTorqueNmm, micros())`, averaged over whole revolutions.
- HX711 sample rate: 10 SPS gives too few samples per revolution at higher rpm. Use the 80 SPS setting (RATE pin high) and tell the user if rpm is too high for the sample rate.
- Config: `PIN_TQ_DT, PIN_TQ_SCK, LOADCELL_NMM_PER_COUNT, LOADCELL_OFFSET_COUNTS`.
- Mock: settable torque plus noise.

### 3.7 `drivers/buttons`
Serves: user input; the Abort requirement.
```cpp
enum class Button : uint8_t { NONE, NEXT, OK, ABORT };   // proposal; lead confirms the set
class IButtons { public:
  virtual void   begin() = 0;
  virtual void   update() = 0;           // debounce (about 30 ms), uses millis()
  virtual Button pressed() = 0;          // one-shot event: returns the press once, then NONE
  virtual bool   anyPressed() = 0;       // one-shot "any button" (used for IDLE and SHOW)
  virtual bool   abortRequested() = 0;   // LATCHED until clearAbort()
  virtual void   clearAbort() = 0;
  virtual ~IButtons() {}
};
```
- `INPUT_PULLUP` wiring (button to GND). Do not use A6/A7. Abort must be checked first in every `loop()`.
- Config: `PIN_BTN_NEXT, PIN_BTN_OK, PIN_BTN_ABORT, BTN_DEBOUNCE_MS`.
- Mock: lets tests inject button presses.

### 3.8 `app/state_machine`
Serves: the flowchart. Owns the flow, timeouts and abort. Does **no** hardware work itself.
```cpp
class StateMachine { public:
  StateMachine(IScale&, ITemperature&, IMotor&, IRevSync&,
               ITorqueSensor& current, ITorqueSensor& loadCell, IButtons&, Session&);
  void  update();            // advance at most one step per call; never blocks
  void  abort();             // motor.stop(), quality = ABORTED, go to IDLE
  State state() const;
};
```
Transitions:

| From | Condition | To | Action on entry |
|---|---|---|---|
| IDLE | any button | SELECT | reset `Measurement` |
| SELECT | OK pressed AND `rpmSafeForSpindle` | WEIGH | save spindle, fluid, preset rpm |
| SELECT | OK pressed, rpm NOT safe | stay | show an error message |
| WEIGH | OK pressed (user confirms fluid is poured) | READ_T_START | `scale.tare()` must happen **before pouring**; store `massG`, compute `densityGcc` |
| READ_T_START | temperature valid | START_MOTOR | store `tempStartC` |
| START_MOTOR | immediately | WAIT_STABLE | `motor.start(presetRpm)`, `rs.reset()`, start timeout timer |
| WAIT_STABLE | `isStable(rs)` and `motor.atSpeed()` | AVG_TORQUE | each revolution: `fuse()` then `rs.push(f.nmm)` |
| WAIT_STABLE | `STABLE_TIMEOUT_MS` exceeded | ERROR | `quality = TIMEOUT` |
| AVG_TORQUE | `revSync.windowDone()` (3 whole revs, `startWindow(REVS_TO_AVERAGE)` on entry) | STOP_MOTOR | keep both estimates |
| STOP_MOTOR | after `motor.stop()` | COMPUTE | store `tempEndC` |
| COMPUTE | immediately | SHOW | COMPUTE sequence (section 6) |
| SHOW | any button | IDLE | |
| ERROR | any button | IDLE | motor stays off |
| any state | `buttons.abortRequested()` | IDLE | `motor.stop()`, `quality = ABORTED`, `clearAbort()` |

Rules: the abort check runs **first** in every `update()`. Every state that waits uses `millis()` timers. A sensor returning NAN for too long goes to ERROR. Add a `STATE_` timeout constant to `config.h` for each waiting state.

### 3.9 `app/session`
Serves: holds the single current `Measurement` so every module reads and writes the same record.
```cpp
class Session { public:
  void               reset();       // zero/NAN-initialize all fields, quality = OK
  Measurement&       data();
  const Measurement& data() const;
  Spindle            spindle() const;   // selected spindle
  float              presetRpm() const; // speed chosen for the fluid
};
```
No logic beyond storing and resetting. Initialize float fields to `NAN`, not 0, so missing data is never mistaken for a real value.

### 3.10 `ui/display`
Serves: requirement 2.2, **explicit numerical values** for temperature, rpm, dynamic viscosity, kinematic viscosity.
```cpp
class Display { public:
  void begin();
  void render(State s, const Measurement& m, uint8_t errorCode = 0);  // only redraws on change
};
```
- Use a **16x2 or 20x4 I2C character LCD** (Nano RAM). On 16x2, show pages that change every ~2 s or on a button press.
- SHOW screen (20x4): `T: 23.4 C   200 rpm`, `Mu: 1412.0 cP`, `Nu: 1121.0 cSt`, `Quality: OK`.
- NAN prints as `---`. If `quality != OK`, show a short reason (`TURBULENT`, `TEMP DRIFT`, `SENSOR DISAGREE`, `OUT OF RANGE`, `TIMEOUT`, `ABORTED`).
- Format numbers with `dtostrf()` or `lcd.print(x, decimals)`; never `%f`. Use `F()` for text. Do not clear the whole screen every loop (it flickers); update only changed fields.
- Each state shows a one-line instruction (e.g. "Tare, then pour fluid", "Waiting to stabilise").
- Config: `LCD_I2C_ADDR`, `LCD_COLS`, `LCD_ROWS`, `DISPLAY_REFRESH_MS`.

### 3.11 `ui/menu`
Serves: the SELECT state (spindle, beaker, fluid type).
```cpp
class Menu { public:
  void    begin();
  void    update(Button b);        // NEXT cycles options, OK confirms
  bool    confirmed() const;
  Spindle spindle() const;
  float   presetRpm() const;       // looked up from the fluid preset table in config.h
  void    reset();
};
```
- Selecting a fluid type picks the spindle and speed from the `FluidPreset` table. The beaker follows the spindle's geometry (`SPINDLES[]`); if several beakers exist per spindle, ask the lead.
- The menu does not call hardware. The display renders the menu from `Menu`'s state.

### 3.12 `main.cpp`
```cpp
void setup() { /* Serial.begin(115200); every driver.begin(); display.begin(); */ }
void loop()  {
  buttons.update();
  if (buttons.abortRequested()) { motor.stop(); sm.abort(); buttons.clearAbort(); }
  scale.update(); temperature.update(); revSync.update();
  motor.update(); torqueCurrent.update(); torqueLoadCell.update();
  sm.update();
  display.render(sm.state(), session.data());
}
```
Real drivers or mocks are chosen at the top of `main.cpp` with a build flag (`USE_MOCKS`). No logic belongs here.

### 3.13 `mocks/`
One mock per driver, same interface, header-only, plausible numbers (water ≈ 1.0 cP, 22 °C, 100 g, torque ≈ a settable value). Each mock exposes `set...()` helpers so tests can inject values, faults (NAN, timeouts) and button presses.

### 3.14 `test/` (PC tests: `pio test -e native`)
- `test_viscosity`, `test_validity`, `test_fusion`, `test_torque_model`, `test_stats`: core (owner Mohamed).
- `test_state_machine`: full run with mocks; abort at every state; timeout → ERROR; non-safe rpm blocks start; single-sensor run gives `SENSOR_DISAGREE`.
- Tests contain no hardware includes. Use the Unity framework.

### 3.15 `tools/`
- `calibration/`: separate small sketches, each printing results over Serial, with comments explaining the physical steps: **loadcell** (known masses on the lever arm → N·mm per count, noise), **current** (fit `T = Kt·(I − I0(rpm))` against the load cell; also record the no-load table `I0(rpm)`), **geometry** (reference fluid at a measured temperature → `K_CAL_*` per spindle), **scale** (known masses → `SCALE_CAL_FACTOR`).
- `datalog/`: sketch or code path that prints CSV lines at 115200 baud: `t_us,rpm,current_A,loadcell_counts,temp_C,state`. Every test run is saved to `docs/`.

### 3.16 `docs/`
Wiring diagrams, equation derivations, calibration data, raw test logs (water, glycerin, opaque oil), photos, bill of materials in EGP, and each member's report section. When a module is finished, add a short note here about how it works and its error sources (the report needs this).

## 4. Which function in which state (core calls)
| State | Core calls |
|---|---|
| SELECT | `rpmSafeForSpindle(presetRpm, spindle)` |
| WEIGH | `m.densityGcc = computeDensity(m.massG, FILL_VOLUME_ML)` |
| WAIT_STABLE | `rs.reset()` on entry; per revolution `fuse()` then `rs.push(f.nmm)`; `isStable(rs)` |
| AVG_TORQUE | `fuse()` over `REVS_TO_AVERAGE` whole revolutions |
| COMPUTE | sequence below |

## 5. Data flow
`rev_sync` + `torque_current` + `torque_loadcell` → `TorqueEstimate` ×2 → `fuse()` → `Measurement` → `computeDynamicCP / computeKinematicCST` → `checkValidity()` → `display`.

## 6. COMPUTE sequence (copy exactly)
```cpp
FusedTorque f = fuse(currentEst, loadEst);
m.torqueCurrentNmm = currentEst.nmm;
m.torqueLoadNmm    = loadEst.nmm;
m.torqueFusedNmm   = f.nmm;
m.torqueSigma      = f.sigma;
m.chi              = f.chi;
m.torqueSources    = f.sourcesUsed;
m.dynamicCP    = computeDynamicCP(m.torqueFusedNmm, m.rpm, m.spindle);
m.kinematicCST = computeKinematicCST(m.dynamicCP, m.densityGcc);
m.quality      = checkValidity(m);   // must be last
```

## 7. Warnings
- **Many `config.h` values are placeholders** (geometry, K per spindle, sensor sigmas, Taylor limits, torque windows). Results are meaningless until real values are measured. Never present placeholder-based numbers as real.
- Water gives very small torque, so noise matters most for the L spindle.
- Taylor number needs viscosity (what we measure), so safe rpm is checked beforehand per spindle (`NU_MIN_CST`), not just afterwards.

## 8. Build and upload (Arduino Nano)
`platformio.ini` must contain:
```ini
[env:nano]
platform = atmelavr
board = nanoatmega328new      ; use nanoatmega328 if upload fails ("not in sync")
framework = arduino
monitor_speed = 115200
build_flags = -Iinclude -Isrc
; lib_deps = bogde/HX711, milesburton/DallasTemperature, paulstoffregen/OneWire,
;            marcoschwartz/LiquidCrystal_I2C, (INA226 library of the user's choice)
```
- Build: `pio run -e nano`   Upload: `pio run -e nano -t upload`   Monitor: `pio device monitor`
- PC tests: `pio test -e native`
- After every build, read the RAM and Flash percentages in the output; warn the user above ~75% RAM.

## 9. Recipe: when asked to "write the <module>"
1. Find the module's spec in section 3. If a hardware detail is missing (sensor model, pins, display type), **ask first**.
2. Show the header (interface) and wait for the user's OK only if the interface differs from the spec; otherwise proceed.
3. Write the `.cpp`, following every rule in "Hard rules" and the Nano constraints.
4. Write the mock in `mocks/` and the test in `test/` if the spec lists one.
5. List the exact lines to add to `include/config.h` (pins and constants), with PLACEHOLDER marked on anything unknown. Do not edit `config.h` or `types.h` yourself unless the user is the lead.
6. Explain in plain language what the code does and how the module is used by the state machine.
7. Give the build command and say what the RAM/Flash numbers should roughly look like.
8. End with: what to test on the real hardware first, and what to note in `docs/` for the report.

## 10. Git workflow (explain step by step if asked)
- Never commit directly to `main`. One branch per module: `feature/<module>`.
- Commit small, push, open a pull request on GitHub; the lead merges. Pull from `main` before starting each day.

## 11. Common errors and fixes
| Error / symptom | Likely cause and fix |
|---|---|
| `multiple definition of ...` | Code in a `.h` instead of a `.cpp`, or missing `#pragma once` |
| `'Spindle' does not name a type` | Missing `#include "types.h"` |
| `No such file or directory` | Wrong path or filename; check `build_flags` in `platformio.ini` |
| Upload: `not in sync: resp=0x00` | Wrong bootloader: switch `nanoatmega328new` ↔ `nanoatmega328` |
| Board not detected | Bad (power-only) USB cable, or install the CH340 driver |
| Program freezes / garbage output | **RAM full** (check the RAM %); remove `String`, add `F()`, shrink buffers |
| Float prints as `?` | Used `%f`; use `Serial.print(x, 2)` or `dtostrf()` |
| Viscosity 1000x off | Torque in N·m instead of N·mm |
| Every run `SENSOR_DISAGREE` | `m.torqueSources` not copied from `f.sourcesUsed`, or sigmas unrealistic |
| Every run `TURBULENT` | Preset rpm too high; use `maxRpmForTaylor()` |
| `isStable()` never true | Window too long for the push rate, or thresholds too tight |
| Display shows `nan` | A `NAN` was not checked before printing |