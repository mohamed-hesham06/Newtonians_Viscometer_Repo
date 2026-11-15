# 🔌 Hardware Subteam

> The electronics that sense, drive, power and display.

![Role](https://img.shields.io/badge/role-electronics-F7931E?style=flat-square)
![Tools](https://img.shields.io/badge/tools-KiCad%20%2F%20Fritzing-blue?style=flat-square)
![Safety](https://img.shields.io/badge/focus-safe%20%26%20portable-green?style=flat-square)

---

## 🎯 Role

The hardware subteam designs and builds the **electrical and electronic system** of the viscometer. It connects the motor, the sensors, the microcontroller, the display and the power supply into a **reliable, safe and portable** unit, and provides the clean measurements the firmware needs.

---

## 🛠️ Responsibilities

- 🧠 Select the **microcontroller** (e.g. Arduino / ESP32) and define the pin mapping.
- 🔄 Select and drive the **motor** (DC or stepper) with a suitable **motor driver**, with speed control.
- 📡 Select and integrate the **sensors** required by the chosen measurement principle, for example:
  - 🌡️ **Temperature** probe (e.g. DS18B20 / thermistor / thermocouple + amplifier), waterproof and in contact with the liquid
  - 🔁 **Speed / position** sensing (encoder, Hall sensor, optical interrupter)
  - ⚖️ **Torque / force** sensing (load cell + HX711, or motor current measurement) *if applicable*
  - ⏱️ **Timing** sensors *if applicable* (non-optical so opaque fluids still work)
- 🖥️ Integrate the **display** (LCD / OLED / 7-segment) for temperature, rpm, cP and cSt.
- 🔋 Design the **power supply** (battery or adapter), regulators and protection to keep the device **portable**.
- 🧵 Draw **schematics and wiring diagrams**; build the circuit on a perfboard or PCB with proper connectors.
- 🛡️ Make the system **safe**: fuses, insulation, strain relief, protection from liquid spills.
- 🎚️ Calibrate **sensor chains** (offset, gain, noise) and report their **accuracy and resolution** for the uncertainty analysis.
- 💰 Supply **itemized electronics costs in EGP** for the BOM.

---

## 🧰 Software & Tools

| Purpose | Tools |
|---|---|
| Schematic / PCB design | KiCad / Altium / EasyEDA |
| Wiring diagrams | Fritzing |
| Circuit simulation | Proteus / LTspice / Multisim |
| Measurement & debugging | Multimeter, oscilloscope, bench power supply |
| Soldering & assembly | Soldering iron, perfboard / PCB, heat-shrink |

> 📝 *Edit to match the tools your subteam actually uses.*

---

## 📦 Deliverables

- [ ] Block diagram of the electrical system
- [ ] Schematic and wiring diagram
- [ ] Component list with datasheets and costs (EGP)
- [ ] Pin mapping table shared with firmware
- [ ] Assembled and tested electronics
- [ ] Sensor calibration data and measurement resolution/accuracy
- [ ] Power budget (current draw and battery life)
- [ ] Photos of the circuit and testing

---

## 🗂️ Suggested Folder Structure

```text
hardware/
├── schematics/       # KiCad / Fritzing projects and exported PDFs
├── datasheets/       # Component datasheets
├── pinout/           # Pin mapping tables
├── calibration/      # Sensor calibration data
├── bom/              # Electronics BOM with costs (EGP)
├── photos/           # Circuit and test photos
└── README.md
```

---

## 🔌 Pin Mapping (to be filled)

| Function | Component | MCU Pin | Notes |
|---|---|---|---|
| Motor PWM | _..._ | _..._ | _..._ |
| Speed sensor | _..._ | _..._ | _..._ |
| Temperature | _..._ | _..._ | _..._ |
| Torque / force | _..._ | _..._ | _..._ |
| Display (I²C / SPI) | _..._ | _..._ | _..._ |

---

## 🔗 Interfaces With Other Subteams

| With | What is exchanged |
|---|---|
| ⚙️ Mechanical | Motor/sensor mounting, enclosure space, cable routes, waterproofing |
| 💻 Firmware | Pin mapping, sensor interfaces, voltage levels, calibration data |
| 📐 Theoretical | Sensor accuracy and noise levels for the uncertainty analysis |
| 📝 Report | Schematics, photos, costs |

---

## ⚠️ Electrical Error Sources to Quantify

- Sensor **resolution, offset and drift**
- **ADC** quantization and reference voltage stability
- **Electrical noise** from the motor and supply
- **Motor speed regulation** error
- **Temperature probe** response time and self-heating
- **Supply voltage** variation (battery sag)

---

## 🧑‍🤝‍🧑 Members

| Name | Contribution |
|---|---|
| _..._ | _..._ |
