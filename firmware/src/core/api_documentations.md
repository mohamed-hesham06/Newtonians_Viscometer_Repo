# Core Module (`src/core/`)

Pure math and logic for the viscometer. **No hardware, no Arduino calls, no `delay()`, no dynamic memory.** Everything here compiles and runs on a PC, so it can be unit-tested with `pio test -e native`.

**Owner:** Mohamed Zein. Ask before changing a function signature.

## 1. Files at a glance

| File | What it does | Main users |
|---|---|---|
| `viscosity.*` | Density, dynamic viscosity (cP), kinematic viscosity (cSt), uncertainty, SI unit converters | state machine (COMPUTE), validity |
| `validity.*` | Taylor/Reynolds numbers, safe-rpm check, final `Quality` flag | state machine (SELECT, COMPUTE), UI |
| `torque_model.*` | Raw current / load cell value → `TorqueEstimate` (value + sigma) | torque drivers |
| `fusion.*` | Two `TorqueEstimate`s → one fused torque + agreement check | state machine (AVG_TORQUE) |
| `stats.*` | Rolling window, mean / stddev / slope, "is it stable?" | state machine (WAIT_STABLE) |

## 2. Units used at every interface

| Quantity | Unit |
|---|---|
| Torque | **N·mm** |
| Speed | **rpm** |
| Mass | **g** |
| Volume | **mL** (= cc) |
| Density | **g/cc** (= g/mL) |
| Dynamic viscosity | **cP** |
| Kinematic viscosity | **cSt** |
| Temperature | **°C** |
| Lengths (geometry) | **mm** |
| Current | **A** |

SI conversion happens only inside these files. If you need SI values, use the converters in section 4.1. **Never write your own conversion factor.**

## 3. Shared types (`include/types.h`)

- `enum class Spindle { SPINDLE_L, SPINDLE_M, SPINDLE_H }`: low / medium / high viscosity spindle. **Always use the enum, never a bare number.**
- `TorqueEstimate { nmm, sigma, valid, t_us }`: one sensor's torque and 1-sigma uncertainty.
- `FusedTorque { nmm, sigma, chi, consistent, sourcesUsed }`: output of `fuse()`.
- `Measurement`: the record for one run; the state machine fills it and passes it to `checkValidity()`.
- `Quality`: `OK, OUT_OF_RANGE, TURBULENT, SENSOR_DISAGREE, TEMP_DRIFT, TIMEOUT, ABORTED`.

**Rule:** assign `Measurement` fields by name (`m.rpm = ...`), never with positional braces.

## 4. Function reference

### 4.1 `viscosity.h`

| Function | Use it to | Returns |
|---|---|---|
| `computeDensity(massG, fillVolumeMl)` | Density from the weigh step | g/cc, `NAN` if volume ≤ 0 or mass < 0 |
| `computeDynamicCP(torqueNmm, rpm, spindle)` | Dynamic viscosity (uses the spindle's geometry and K) | cP, `NAN` if torque ≤ 0 or rpm ≤ 0 |
| `computeKinematicCST(dynamicCP, densityGcc)` | Kinematic viscosity = μ / ρ | cSt, `NAN` if inputs invalid |
| `viscosityUncertaintyCP(muCP, torqueNmm, sigmaTorqueNmm, rpm, sigmaRpm, spindle)` | 1-sigma uncertainty of μ (for the error analysis) | cP, `NAN` if inputs invalid |
| `geometryFor(spindle)` | Get Ri, Ro, L, K of a spindle | `const SpindleGeometry&` |
| `theoreticalGeometryFactor(spindle)` | Geometry factor G (1/m³) | float |

**SI converters** (pure multiplications, no checks):

| Function | Conversion |
|---|---|
| `massGToKg` | g → kg |
| `volumeMlToM3` | mL → m³ |
| `densityGccToKgm3` | g/cc → kg/m³ |
| `torqueNmmToNm` | N·mm → N·m |
| `rpmToRadps` | rpm → rad/s |
| `lengthMmToM` | mm → m |
| `dynamicCPToPas` | cP → Pa·s |
| `kinematicCSTToM2ps` | cSt → m²/s |

### 4.2 `torque_model.h`

| Function | Use it to | Who calls it |
|---|---|---|
| `makeCurrentEstimate(currentA, rpm, t_us)` | Turn the **rev-averaged** motor current into a `TorqueEstimate` (applies Kt and the no-load current I0(rpm)) | `torque_current.cpp` |
| `makeLoadCellEstimate(torqueNmm, t_us)` | Wrap the **rev-averaged** load-cell torque (already converted to N·mm) with its sigma | `torque_loadcell.cpp` |
| `noLoadCurrentA(rpm)` | Friction current from the table (interpolated, clamped at the ends) | calibration tools |
| `currentToTorqueNmm(currentA, rpm)` | T = Kt·(I − I0(rpm)) | called inside the above |
| `sigmaLoadCell(T)` / `sigmaCurrent(T)` | Torque-dependent uncertainty | called inside the above |

- Feed these **revolution-averaged** values, not raw samples.
- The driver supplies `t_us` (the timestamp). Core code never reads the clock.
- `valid` is `false` if the input is NAN or infinite.

### 4.3 `fusion.h`

```cpp
FusedTorque fuse(const TorqueEstimate& current, const TorqueEstimate& loadCell);
```

| Situation | Result |
|---|---|
| Both sensors usable | Inverse-variance weighted torque, smaller sigma, `chi` computed, `consistent = chi < CHI_MAX`, `sourcesUsed = 2` |
| One sensor usable | That value passes through, `chi = 0`, `consistent = false`, `sourcesUsed = 1` |
| None usable | `nmm = sigma = chi = NAN`, `sourcesUsed = 0` |

Always check `sourcesUsed` before trusting `nmm`. NAN means "no data", never 0.

### 4.4 `stats.h`

```cpp
RollingStats rs;          // fixed window of STATS_WINDOW_SIZE samples
rs.push(x);               // add a sample (NAN/inf ignored)
rs.mean(); rs.stddev(); rs.slope();   // slope = change per sample
rs.count(); rs.full();
rs.reset();               // call when a new measurement starts
bool ok = isStable(rs);   // window full AND quiet AND flat
```

`isStable()` is false until the window is full. It requires both low noise (stddev) and no trend (slope), so a slowly ramping signal is not accepted as stable.

The **timeout is not handled here**; the state machine owns it.

### 4.5 `validity.h`

| Function | Use it to | When |
|---|---|---|
| `rpmSafeForSpindle(rpm, spindle)` | Check the preset rpm keeps Ta below the limit for the **thinnest** fluid of that spindle | SELECT / before START_MOTOR |
| `maxRpmForTaylor(kinematicCST, spindle)` | Highest safe rpm for a given fluid | choosing speed presets |
| `taylorNumber(rpm, kinematicCST, spindle)` | Ta, for logging | after COMPUTE |
| `gapReynolds(rpm, kinematicCST, spindle)` | Re, for logging | after COMPUTE |
| `checkValidity(measurement)` | Final `Quality` flag | end of COMPUTE |

`checkValidity()` returns the **first** failure, in this order:

1. μ or ν is NAN → `OUT_OF_RANGE`
2. Torque outside the spindle window → `OUT_OF_RANGE`
3. rpm outside the spindle range → `OUT_OF_RANGE`
4. Flow regime (design check, then Taylor from the measured ν) → `TURBULENT`
5. `torqueSources < 2` or `chi > CHI_MAX` → `SENSOR_DISAGREE`
6. |T_end − T_start| > limit → `TEMP_DRIFT`
7. Otherwise `OK`

Fields it reads from `Measurement`: `spindle, rpm, torqueFusedNmm, torqueSources, chi, kinematicCST, dynamicCP, tempStartC, tempEndC`. **Fill all of them first.**

**Why the design check exists:** Taylor number needs ν, which is what we are measuring. So each spindle has a thinnest design fluid (`NU_MIN_CST`), and the preset rpm must be safe for that fluid. Thicker fluids give lower Ta, so they are safe automatically. The check from the measured ν is only a backup (it catches a wrong spindle).

## 5. Where each function is used in the flowchart

| State | Core calls |
|---|---|
| SELECT | After the user picks a spindle and fluid: `rpmSafeForSpindle(presetRpm, spindle)`. If false, show an error and do not start. |
| WEIGH | `m.densityGcc = computeDensity(m.massG, FILL_VOLUME_ML)` |
| READ_T_START | (no core call; store `m.tempStartC`) |
| START_MOTOR | (no core call) |
| WAIT_STABLE | On entry: `rs.reset()`. Each revolution: build both estimates, `fuse()`, `rs.push(fused.nmm)`. Leave when `isStable(rs)`. Timeout → ERROR. |
| AVG_TORQUE | Same estimates over 3 whole revolutions → `fuse()` → store in `m` |
| STOP_MOTOR | (no core call; store `m.tempEndC`) |
| COMPUTE | See section 6 |
| SHOW | Display `m.*`. If `m.quality != OK`, show the reason. |

## 6. Example: the COMPUTE state

```cpp
// Inputs already stored in m by earlier states:
//   m.spindle, m.rpm, m.densityGcc, m.tempStartC, m.tempEndC
// 'current' and 'load' are the rev-averaged TorqueEstimates from AVG_TORQUE.

FusedTorque f = fuse(current, load);

m.torqueCurrentNmm = current.nmm;
m.torqueLoadNmm    = load.nmm;
m.torqueFusedNmm   = f.nmm;
m.torqueSigma      = f.sigma;
m.chi              = f.chi;
m.torqueSources    = f.sourcesUsed;

m.dynamicCP    = computeDynamicCP(m.torqueFusedNmm, m.rpm, m.spindle);
m.kinematicCST = computeKinematicCST(m.dynamicCP, m.densityGcc);

float sigmaMuCP = viscosityUncertaintyCP(m.dynamicCP, m.torqueFusedNmm, m.torqueSigma,
                                         m.rpm, sigmaRpm, m.spindle);

m.quality = checkValidity(m);   // LAST: needs everything above
```

`sigmaRpm` comes from the rpm source (motor / `rev_sync`). If nobody provides it, use a constant from `config.h`.

## 7. Rules for using these functions

1. **Check for NAN before displaying.** Any function can return `NAN` on bad input. The UI must show an error or `---`, never print `nan`.
2. **Fill all `Measurement` fields before `checkValidity()`.** Missing fields give wrong flags.
3. **Never use a bare number for a spindle.** Use `Spindle::SPINDLE_L/M/H`. Avoid naming anything `LOW` / `HIGH`, because the Arduino core already defines them.
4. **Do not change `config.h` values without the lead.** Core results depend on them.
5. **Do not put hardware calls in `src/core/`.** Add them in a driver instead.
6. **Each torque driver must feed rev-averaged values** into `torque_model`.
7. **The state machine owns timeouts and aborts.** Core functions never wait.

## 8. Values in `config.h` that the core depends on

| Constant | Meaning | Set by |
|---|---|---|
| `SPINDLE_RADIUS_*`, `BEAKER_RADIUS_*`, `IMMERSED_LENGTH_*` | Geometry of each spindle [mm] | Mechanical team |
| `K_CAL_*`, `K_REL_UNC_*` | Calibration constant and its uncertainty per spindle | Calibration with a reference fluid |
| `FILL_VOLUME_ML` | Fixed volume poured in the beaker | Mechanical / test team |
| `KT_NMM_PER_A`, `I0_RPM[]`, `I0_AMP[]` | Current-to-torque model | Current calibration |
| `SIGMA_LOAD_*`, `SIGMA_CUR_*`, `SIGMA_MIN_NMM` | Sensor uncertainty models | Calibration residuals |
| `CHI_MAX` | Sensor disagreement threshold | Math owner |
| `TAYLOR_CRITICAL`, `TAYLOR_SAFETY`, `NU_MIN_CST[]` | Flow-regime limits per spindle | Math owner (from research) |
| `SPINDLE_LIMITS[]` | Torque and rpm window per spindle | Sensor full-scale + testing |
| `TEMP_DRIFT_MAX_C` | Allowed temperature change during a run | Math owner |
| `STATS_WINDOW_SIZE`, `STABLE_*` | Stability detection | Tuned with real data |

**Most values are PLACEHOLDERS until the mechanical design and calibration are done.** Results are meaningless until they are replaced.

## 9. Testing

```
pio test -e native
```

| Test folder | Covers |
|---|---|
| `test_viscosity` | hand-calculated cases, unit conversions, NAN guards, all three spindles |
| `test_validity` | one case per flag, boundary values, flag priority, `rpmSafeForSpindle` for every preset |
| `test_fusion` | weighting, single-sensor, no-sensor, disagreement |
| `test_torque_model` | table interpolation and clamping, sigma growth, NAN handling |
| `test_stats` | stable / noisy / ramp, buffer wraparound, reset, NAN ignored |

## 10. Common mistakes

| Symptom | Likely cause |
|---|---|
| Viscosity off by a factor of 1000 | Torque passed in N·m instead of N·mm |
| Every run flagged `SENSOR_DISAGREE` | `torqueSources` not copied from `fused.sourcesUsed`, or the sigmas are unrealistic |
| Every run flagged `TURBULENT` | Preset rpm too high for the placeholder geometry/`NU_MIN_CST`; use `maxRpmForTaylor()` to pick presets |
| `isStable()` never true | Window longer than the time the signal holds still, or thresholds too tight |
| `nan` on the display | NAN not checked before printing |
| Wrong viscosity with the right fluid | Wrong `Spindle` passed, or K not calibrated for that spindle |