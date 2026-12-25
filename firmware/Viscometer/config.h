#pragma once
#include <Arduino.h>
#include "types.h"

// ALL tunable numbers live here. No magic numbers inside functions.

// ---- Pins (from schematic) ----
#define PIN_ENCODER           2    // LM393 IR_OUT (INT0)
#define PIN_HX711_MASS_DT     3    // HX711 #2  mass
#define PIN_HX711_MASS_SCK    4
#define PIN_MOTOR_IN1         8    // L298 IN1
#define PIN_MOTOR_IN2         7    // L298 IN2
#define PIN_MOTOR_EN          9    // L298 EN = PWM speed
#define PIN_DS18B20           10
// I2C display: SDA = A4, SCL = A5 (fixed by the Nano, no define needed)

// Rotary encoder module HW-040 (the user knob): + -> 5V, GND -> GND
#define PIN_KNOB_CLK          A2
#define PIN_KNOB_DT           A3
#define PIN_KNOB_SW           A0   // push switch = select / start
#define PIN_BTN_ABORT         A1   // separate abort push button (kept)

// ---- Knob ----
constexpr uint8_t       KNOB_STEPS_PER_DETENT = 4;     // use 2 if one selection needs two clicks of the knob
constexpr bool          KNOB_REVERSE          = false; // flip to true if turning right moves the cursor up

// ---- LCD (16x4, I2C backpack) ----
constexpr uint8_t       LCD_I2C_ADDR          = 0x27;  // some backpacks use 0x3F
constexpr uint8_t       LCD_COLS              = 16;
constexpr uint8_t       LCD_ROWS              = 4;
constexpr uint32_t      LCD_REFRESH_MS        = 250;   // how often screen text is rebuilt
constexpr uint8_t       LCD_CHARS_PER_LOOP    = 4;     // limits I2C time per loop()

// ---- Basics ----
constexpr uint32_t      SERIAL_BAUD         = 115200;
constexpr uint32_t      DEBOUNCE_MS         = 30;
constexpr uint32_t      BUTTON_EVENT_TTL_MS = 250;
constexpr uint16_t      TICKS_PER_REV       = 20;      // 20-slot wheel on output shaft
constexpr uint32_t      ENC_MIN_EDGE_US     = 15000;   // reject LM393 chatter (< 15 ms = > 200 rpm)
constexpr uint32_t      ENC_MIN_LOW_US      = 4000;    // signal must stay LOW this long before a slot counts
constexpr uint32_t      ENC_TIMEOUT_US      = 600000;  // 0.6 s without an edge (< 5 rpm) -> 0 rpm
constexpr float         ENC_RPM_ALPHA       = 0.50f;   // EMA smoothing after the median (0..1)
constexpr uint8_t       ENC_MEDIAN_N        = 5;       // median of the last N edge periods drops glitches
constexpr bool          MOTOR_REVERSE       = false;   // flip to true if spindle turns backward

// ---- Measurement ----
constexpr int           REVS_TO_AVERAGE        = 3;
constexpr uint32_t      AVG_TIMEOUT_MS         = 120000;   // averaging over whole revolutions
constexpr float         MOTOR_MAX_RPM          = 141.5f;   // measured unloaded at duty 255 through L298N

constexpr uint32_t      TARE_MIN_MS            = 2000;     // "Taring..." stays at least this long
constexpr uint32_t      TARE_TIMEOUT_MS        = 6000;     // load cells never finished zeroing

// Mass load cell (HX711: DT = D3, SCK = D4)
constexpr uint8_t       SCALE_TARE_SAMPLES     = 16;       // samples averaged on tare (~1.6 s at 10 Hz)
constexpr uint32_t      SCALE_TIMEOUT_MS       = 500;      // stale if no HX711 conversion in 500 ms
constexpr float         SCALE_CAL_K_G_PER_CNT  = 1.0f / 269.0f;  // mass cell: 269 counts per gram

// Closed-loop PI speed control
constexpr uint32_t      MOTOR_CTRL_INTERVAL_MS = 50;       // PI update period (20 Hz)
constexpr uint8_t       MOTOR_MIN_DUTY         = 33;       // PI output floor
constexpr uint8_t       MOTOR_KICK_DUTY        = 60;       // brief start duty from rest to break stiction
constexpr uint32_t      MOTOR_KICK_MS          = 250;      // duration of kick-start pulse
constexpr float         MOTOR_KP               = 1.0f;     // proportional gain (duty per rpm error)
constexpr float         MOTOR_KI               = 1.0f;     // integral gain (duty per rpm*s error)
constexpr float         MOTOR_ERR_LIMIT_FRAC   = 0.5f;     // PI sees at most +/- 50 % of target as error
constexpr uint32_t      MOTOR_LOG_MS           = 500;      // Serial speed log for tuning (0 = off)
constexpr bool          MOTOR_STALL_CHECK      = false;    // off: a jammed spindle is NOT cut off (use ABORT)
constexpr uint32_t      MOTOR_STALL_GRACE_MS   = 1500;     // 1.5 s spin-up window before stall cut-off

// Temperature sensor (DS18B20 on D10, requires 4.7k pull-up to 5V)
constexpr uint32_t      TEMP_CONV_MS           = 800;      // 12-bit DS18B20 conversion time (max 750 ms)
constexpr uint32_t      TEMP_TIMEOUT_MS        = 2500;     // stale if no valid CRC read within 2.5 s
constexpr float         TEMP_MIN_VALID_C       = -10.0f;   // reject disconnected (-127 C) / out-of-range
constexpr float         TEMP_MAX_VALID_C       = 110.0f;   // reject out-of-range spikes
// Current sensor (INA219 on I2C A4/A5, high-side before L298N VS)
constexpr uint8_t       INA219_I2C_ADDR        = 0x40;     // default address (A0=GND, A1=GND)
constexpr float         INA219_SHUNT_OHMS      = 0.100f;   // R100 onboard shunt resistor (confirm on PCB)
constexpr uint32_t      INA219_TIMEOUT_MS      = 500;      // stale if no valid I2C read within 500 ms
constexpr float         INA219_EMA_ALPHA       = 0.25f;    // low-pass filter to smooth L298N PWM ripple
// Torque from motor current: T = Kt * (I_running - I_empty_cup)
constexpr float         MOTOR_KT_NM_PER_A      = 0.47f;    // from datasheet (1:78): 0.45 rated, 0.49 stall. Calibrate to replace

// ---- Sampling and stability (STARTING VALUES: tune on the real hardware) ----
constexpr uint32_t      SAMPLE_INTERVAL_MS    = 100;      // one sample every 100 ms
constexpr int           STABLE_WINDOW         = 10;       // last 10 samples (= 1 s)
constexpr float         STABLE_RPM_REL_TOL    = 0.02f;    // rpm spread < 2 %
constexpr float         RPM_NEAR_TARGET       = 0.05f;    // must be within 5 % of target rpm

// ---- Fixed spindle and cup (no selection on the device) ----
// Bob radius 31.5 mm, bob length 80 mm, cup inner radius 35 mm (gap 3.5 mm).
// The 5 mm shaft is not in the formula: the liquid should only cover the bob.
//                                        R1       R2      L      min   max    Ta_c   drift
constexpr Spindle FIXED_SPINDLE      = { 0.0315f, 0.035f, 0.080f, 10.0f, 80.0f, 42.2f, 0.5f };

constexpr float ASSUMED_MASS_G   = 80.0f;   // liquid mass used instead of weighing (0 = weigh)
constexpr float MIN_FLUID_MASS_G = 20.0f;   // below this = "no liquid in the cup"

// ---- Sample volume ----
constexpr float SAMPLE_VOLUME_ML = 97.0f;  // just covers the 80 mm bob with a 10 mm gap below (mL poured)

// ---- Liquid presets ----
// Re is calculated on the device from muEst, rhoEst, rpm and the spindle size.
// Reference values as given by the team. Match them to your bottle and temperature.
// 0 = empty slot: the result is displayed but not compared.
//                          name       rpm    muEst  rhoEst   muRef  rhoRef
constexpr Liquid LIQUIDS[] = {
  { "Water",     11.0f,   1.0f,  0.998f,   1.0f,  0.998f },   // 20 C
  { "Glycerin",  50.0f, 219.0f,  1.235f, 219.0f,  1.235f },   // 219 cP = about 90 % glycerol at 20 C
  { "Oil",       77.0f, 279.0f,  0.870f, 279.0f,  0.0f   },   // WRITE rhoRef; rhoEst is assumed
  { "Others",    30.0f,   0.0f,  0.0f,     0.0f,   0.0f   },   // WRITE rpm and, if known, the other values
};
constexpr uint8_t LIQUID_COUNT = sizeof(LIQUIDS) / sizeof(LIQUIDS[0]);
constexpr bool    WATER_REF_FOLLOWS_TEMP = false;   // true = temperature-corrected water value

inline const Liquid& getLiquid(LiquidId id) { return LIQUIDS[static_cast<uint8_t>(id)]; }

// ---- Water stand-in for presentations ----
// Water is below what motor current can detect. When true, the results screen shows
// the reference value, always labelled SIMULATED. It is not a measurement.
constexpr bool     WATER_SIMULATED     = false;

// ---- Stored beaker mass ----
// Water, Glycerin and Oil: no taring, mass = scale reading - BEAKER_MASS_G.
// The scale zeroes itself at power-on, so the platform must be EMPTY then.
// "Others" still tares.
constexpr float    BEAKER_MASS_G       = 100.0f; // empty beaker in grams (0 = always tare)

// ---- Quick mode ----
// true: no empty-beaker step and no taring for ANY liquid. Select, pour, press.
// The motor's empty-beaker current then comes from the table below.
constexpr bool     QUICK_MODE          = false;  // false = measure the empty cup before every pour
//                                        Water  Glyc.  Oil    Others
constexpr float    EMPTY_CUP_MA[4]     = { 60.0f, 60.0f, 60.0f, 60.0f };  // datasheet GUESS
constexpr bool     EMPTY_MA_MEASURED   = false;  // set true after entering your own values

// ---- Backup values (team's earlier experimental results) ----
// Shown only when a run fails, always labelled NOT MEASURED. 0 = none.
//                                        Water   Glyc.     Oil     Others
constexpr float    BACKUP_MU_CP[4]     = { 0.0f, 0.0f, 0.0f, 0.0f };

// ---- Procedure ----
constexpr uint32_t WEIGH_SETTLE_MS     = 2000;   // ignored after pressing start (liquid still moving)
constexpr uint32_t WEIGH_AVERAGE_MS    = 3000;   // then the mass readings are averaged
constexpr uint32_t SPINUP_MIN_MS       = 5000;   // nothing is recorded before this (all liquids)
constexpr uint32_t SPINUP_HOLD_MS      = 2000;   // rpm must then stay near target this long
constexpr bool     USE_STORED_RPM      = true;   // true = no waiting for rpm; calculate with the preset rpm
constexpr uint32_t BASE_SPINUP_MS      = 3000;   // empty-cup spin-up time when USE_STORED_RPM
constexpr uint32_t SPINUP_TIMEOUT_MS   = 60000;
constexpr uint8_t  SAMPLE_COUNT        = 100;    // current readings per run
constexpr uint32_t READING_PERIOD_MS   = 200;    // 100 x 0.2 s = 20 s
constexpr uint32_t SAMPLING_TIMEOUT_MS = 40000;
constexpr uint8_t  BASELINE_COUNT      = 10;     // current readings with the cup empty (2 s)
constexpr float    READING_LSB_MA      = 0.05f;   // readings stored as 16-bit: 0.05 mA steps
constexpr uint8_t  HIST_BINS           = 16;     // one LCD column per bin
constexpr float    OUTLIER_SIGMA       = 3.0f;   // readings further than this are dropped
constexpr bool     HEADLINE_USES_MODE  = true;   // false = use the mean instead

// ---- Validity checks ----
constexpr float MIN_NET_CURRENT_MA = 5.0f;   // smaller rise over empty cup = mostly noise (STARTING VALUE)
constexpr float VORTEX_FRACTION  = 0.75f;  // warn when Ta > 0.75 * Ta_c
constexpr float RPM_TOL_FRACTION = 0.05f;  // measured rpm may exceed window by 5 %
constexpr float LINEARITY_TOL    = 0.10f;  // allowed change in torque/omega

// ---- Physical constants ----
constexpr float GRAVITY = 9.80665f;