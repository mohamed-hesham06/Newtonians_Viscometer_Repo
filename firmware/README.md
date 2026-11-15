# 💻 Firmware Subteam

> The code that turns raw signals into a viscosity reading.

![Role](https://img.shields.io/badge/role-embedded%20software-00979D?style=flat-square&logo=arduino&logoColor=white)
![Language](https://img.shields.io/badge/language-C%2FC%2B%2B-blue?style=flat-square)
![Platform](https://img.shields.io/badge/platform-Arduino%20%2F%20ESP32-teal?style=flat-square)

---

## 🎯 Role

The firmware subteam writes the **embedded software** that runs on the microcontroller. It reads the sensors, controls the motor, applies the **working equations from the theoretical team**, and shows **temperature, speed, dynamic viscosity (cP) and kinematic viscosity (cSt)** as explicit numeric values.

---

## 🛠️ Responsibilities

- 📡 **Read sensors:** temperature, speed/position, and torque or timing depending on the chosen principle.
- 🔄 **Control the motor:** set speed with PWM or a PID loop, with soft start and safe shutdown.
- 🧮 **Implement the equations** from the theoretical team: shear stress, shear rate, dynamic viscosity, kinematic viscosity.
- 🌡️ **Apply temperature handling:** record the temperature at measurement time, and use it for any temperature-dependent corrections.
- 💧 **Handle density** for kinematic viscosity (ν = μ / ρ): user selection of fluid, entered value, or lookup table.
- 🎚️ **Calibrate:** store calibration constants (offsets, gains, geometry constants) clearly in a config file.
- 🧹 **Filter and validate readings:** averaging, outlier rejection, stabilization detection ("reading stable").
- ⚠️ **Flag invalid conditions:** warn when the measurement leaves the valid regime (e.g. speed or Reynolds/Taylor number above limits, reading out of range).
- 🖥️ **Drive the display** with clear units: °C, rpm (or m/s), cP, cSt.
- 🗃️ **Log data** over serial (CSV) for the testing and report teams.

---

## 🧰 Software & Tools

| Purpose | Tools |
|---|---|
| IDE / build system | Arduino IDE / PlatformIO (VS Code) |
| Language | C / C++ |
| Libraries | Sensor libraries (e.g. DallasTemperature, HX711), display library (LiquidCrystal_I2C / U8g2), PID library |
| Debugging | Serial Monitor / Serial Plotter, logic analyzer (optional) |
| Data logging | PuTTY / CoolTerm / Python script to save CSV |
| Version control | Git & GitHub |

> 📝 *Edit to match the platform your subteam actually uses.*

---

## 📦 Deliverables

- [ ] Commented, readable source code
- [ ] Calibration/config file with all constants and units
- [ ] Working display output: °C, rpm or m/s, cP, cSt
- [ ] Serial data log format (CSV) for testing
- [ ] Flowchart of the program logic
- [ ] Short user guide (how to start, zero, measure, switch fluid)
- [ ] Test records showing firmware results vs. hand calculations

---

## 🗂️ Suggested Folder Structure

```text
firmware/
├── src/                # Main source (main.cpp / .ino)
│   ├── sensors/        # Temperature, speed, torque drivers
│   ├── motor/          # Motor control / PID
│   ├── viscosity/      # Equation implementation
│   └── display/        # Display routines
├── include/            # Headers and config.h (constants, calibration)
├── lib/                # Third-party libraries
├── tools/              # Scripts for data logging / plotting
├── docs/               # Flowcharts, user guide
└── README.md
```

---

## 🔁 Program Flow

```text
  Start-up ──▶ Self-check & zeroing
                  │
                  ▼
        Set motor speed (PWM / PID)
                  │
                  ▼
   Read sensors (temp, speed, torque / time)
                  │
                  ▼
     Filter ──▶ Check validity limits ──▶ ⚠️ warn if invalid
                  │
                  ▼
   Compute μ (cP) and ν (cSt)  ◀── constants from config.h
                  │
                  ▼
   Display values + log over serial ──▶ loop
```

---

## ⚙️ Config Constants (to be filled)

| Constant | Symbol | Value | Source |
|---|---|---|---|
| Inner radius | R_i | _..._ | Mechanical |
| Outer radius | R_o | _..._ | Mechanical |
| Immersed length | L | _..._ | Mechanical |
| Calibration factor | k | _..._ | Calibration with known fluid |
| Fluid density | ρ | _..._ | Lookup / user input |

---

## 🔗 Interfaces With Other Subteams

| With | What is exchanged |
|---|---|
| 📐 Theoretical | Working equations, validity limits, calibration method |
| 🔌 Hardware | Pin mapping, sensor interfaces, signal levels |
| ⚙️ Mechanical | Geometry constants |
| 📝 Report | Flowcharts, code listings (key parts), logged data |

---

## ⚠️ Software Error Sources to Quantify

- **Quantization** and sampling rate
- **Filtering lag** and averaging window
- **Floating-point** and unit-conversion mistakes
- **Timing** accuracy (timers and interrupts)
- **Calibration** drift

---

## 🧑‍🤝‍🧑 Members

| Name | Contribution |
|---|---|
| _..._ | _..._ |
