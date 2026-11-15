<div align="center">

# 🧪 Fluid-Project--Viscometer

### Design & Build a Viscometer for Newtonian Fluids

*Fluid Mechanics 1 & Engineering Fluid Mechanics*

![Status](https://img.shields.io/badge/status-in%20development-orange?style=for-the-badge)
![Course](https://img.shields.io/badge/course-Fluid%20Mechanics-1f3a5f?style=for-the-badge)
![Report](https://img.shields.io/badge/report-LaTeX-008080?style=for-the-badge&logo=latex&logoColor=white)
![Firmware](https://img.shields.io/badge/firmware-Arduino%20%2F%20ESP32-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![CAD](https://img.shields.io/badge/CAD-SolidWorks%20%2F%20Fusion%20360-0696D7?style=for-the-badge)

**A portable, low-cost viscometer that reads temperature, speed, dynamic viscosity (cP) and kinematic viscosity (cSt) of transparent and opaque liquids.**

</div>

---

## 📑 Table of Contents

- [🎯 Project Overview](#-project-overview)
- [✅ Requirements at a Glance](#-requirements-at-a-glance)
- [👥 Subteams](#-subteams)
- [🗂️ Repository Structure](#️-repository-structure)
- [🔄 How the Subteams Fit Together](#-how-the-subteams-fit-together)
- [🧰 Tools & Software](#-tools--software)
- [🧫 Testing Plan](#-testing-plan)
- [📦 Deliverables](#-deliverables)
- [📊 Evaluation Criteria](#-evaluation-criteria)
- [🤝 Workflow & Contribution Rules](#-workflow--contribution-rules)
- [🧑‍🤝‍🧑 Team](#-team)
- [🎓 Supervision](#-supervision)

---

## 🎯 Project Overview

The goal is to **design, build and test a viscometer** that can measure the viscosity of **any Newtonian fluid**, transparent or opaque, from water up to honey-like fluids. The device must be **simple, cost-effective, portable and safe**, and must be backed by a rigorous **theoretical derivation** and a full **uncertainty analysis** (accuracy, precision, repeatability).

> **Chosen measurement principle:** `TBD`  *(e.g. rotational / concentric-cylinder, falling ball, ...)*

---

## ✅ Requirements at a Glance

| | Requirement |
|---|---|
| 🧪 | Measures **dynamic** (cP) **and kinematic** (cSt) viscosity of Newtonian liquids |
| 🌫️ | Works with **transparent and opaque** liquids |
| 📈 | Covers a **wide viscosity range** (water to honey) |
| 🌡️ | **Records liquid temperature** (°C) |
| 🔢 | Shows each result as **one explicit numeric value** (display, dial or scale) |
| 🎒 | **Portable**, easy to operate, safe, cost-effective |
| ⚠️ | Identifies & quantifies **error sources** and the **limits of validity** (flow regime transitions, instabilities) |
| 🧫 | Tested with **water, glycerin and opaque oil**, compared to known values |
| 💰 | Itemized **BOM in EGP** |

**Displayed quantities**

| Quantity | Unit |
|---|---|
| 🌡️ Liquid temperature | °C |
| 🔄 Rotational / linear velocity | rpm or m/s |
| 💧 Dynamic viscosity | cP |
| 💦 Kinematic viscosity | cSt |

---

## 👥 Subteams

| Subteam | Role | Main Tools | Folder |
|:---:|---|---|:---:|
| ⚙️ **Mechanical** | Designs, fabricates and assembles the physical device: spindle, container, frame, mounts. Controls alignment and tolerances. | SolidWorks / Fusion 360, 3D printing, workshop tools | [`mechanical/`](./mechanical) |
| 🔌 **Hardware** | Designs the electronics: sensors, motor driver, power, display and wiring. | KiCad / Fritzing, Proteus / LTspice, multimeter | [`hardware/`](./hardware) |
| 💻 **Firmware** | Programs the microcontroller: reads sensors, controls the motor, computes viscosity and drives the display. | Arduino IDE / PlatformIO, C/C++ | [`firmware/`](./firmware) |
| 📐 **Theoretical** | Derives governing equations, validity limits, calibration and uncertainty analysis, and CFD checks. | MATLAB / Python, ANSYS / COMSOL, Excel | [`theoretical/`](./theoretical) |
| 📝 **Report** | Compiles the final report, poster and presentation. | LaTeX / Overleaf, Inkscape, PowerPoint | [`viscometer_report/`](./viscometer_report) |

Each folder has its own README with details on responsibilities, tools and deliverables.

---

## 🗂️ Repository Structure

```text
Fluid-Project--Viscometer/
├── ⚙️ mechanical/          # CAD models, drawings, fabrication files, assembly notes
├── 🔌 hardware/            # Schematics, wiring diagrams, component datasheets
├── 💻 firmware/            # Microcontroller source code and calibration data
├── 📐 theoretical/         # Derivations, calculations, simulations, uncertainty analysis
├── 📝 viscometer_report/   # LaTeX report, figures, poster, presentation
└── 📄 README.md            # You are here
```

---

## 🔄 How the Subteams Fit Together

```text
   📐 Theoretical ──── equations, limits, calibration constants ───┐
          │                                                         ▼
          │                                                   💻 Firmware
          ▼                                                         ▲
   ⚙️ Mechanical ──── geometry, mounts, sensor locations ──▶ 🔌 Hardware
          │                                                         │
          └──────────────── test data & photos ───────────▶ 📝 Report
```

- **Theoretical → Firmware:** working equations and calibration constants.
- **Theoretical → Mechanical:** geometry limits (gaps, lengths, speeds) that keep the flow valid.
- **Mechanical ↔ Hardware:** sensor, motor and display mounting points; wiring routes.
- **Hardware ↔ Firmware:** pin mapping, sensor interfaces, power budget.
- **Everyone → Report:** photos, data, drawings, costs and contribution notes.

---

## 🧰 Tools & Software

| Area | Tools |
|---|---|
| CAD & drawings | SolidWorks / Fusion 360 / AutoCAD |
| Simulation | ANSYS Fluent / COMSOL / OpenFOAM |
| Analysis | MATLAB, Python (NumPy, SciPy, Matplotlib), Excel |
| Electronics | KiCad / Fritzing, Proteus / LTspice |
| Firmware | Arduino IDE / PlatformIO |
| Documentation | LaTeX (Overleaf), Inkscape, PowerPoint / Canva (poster) |
| Version control | Git & GitHub |

> 📝 *Update this table to match what the team actually uses.*

---

## 🧫 Testing Plan

Experiments must be performed by the team on three fluids spanning different viscosity ranges:

| Fluid | Type | Purpose |
|---|---|---|
| 💧 Water | Low viscosity, transparent | Lower end of the range |
| 🧴 Glycerin | Medium–high viscosity, transparent | Mid-range, strong temperature dependence |
| 🛢️ Opaque oil (e.g. dark motor oil) | High viscosity, opaque | Proves opaque-fluid capability |

For every test, record **temperature, speed, raw readings, and photos**, then compare to known values and discuss discrepancies. All three liquids must be brought on **submission day** for live testing.

---

## 📦 Deliverables

- 🔧 **Prototype**: functional viscometer meeting all requirements
- 📄 **Report** (7–15 pages): Introduction, Design & Methodology, Cost Analysis & BOM, Sources of Error & Limitations, Testing & Results, Overall Discussion, Conclusion, Team Contributions & Member Photos (final page)
- 🖼️ **Poster** (A1 or A2): design, governing equations, key results, conclusions
- 🎤 **Oral presentation**: 5 minutes plus Q&A

---

## 📊 Evaluation Criteria

| Criterion | Weight |
|---|:---:|
| ⚙️ Functionality | **35%** |
| 💡 Design & Innovation | **20%** |
| 📝 Report & Presentation | **35%** |
| 🤝 Teamwork | **10%** |

> Every member must understand **all** aspects of the project (design, math, testing) and contribute equally.

---

## 🤝 Workflow & Contribution Rules

1. 🌿 Work on a **feature branch** (`mechanical/spindle-v2`, `firmware/display-driver`), not directly on `main`.
2. 💬 Write **clear commit messages**, e.g. `firmware: add DS18B20 temperature reading`.
3. 🔀 Open a **pull request** and have a teammate review before merging.
4. 📁 Keep files in your subteam's folder; shared assets go in `viscometer_report/figures/`.
5. 🏷️ Name files descriptively with versions: `spindle_v2.step`, `schematic_rev_B.pdf`.
6. 🚫 Do not commit large binaries unnecessarily (use exports like `.step`, `.pdf`, `.png`).

---

## 🧑‍🤝‍🧑 Team

| Name | Subteam | Contribution |
|---|---|---|
| _Member 1_ | ⚙️ Mechanical | _..._ |
| _Member 2_ | ⚙️ Mechanical | _..._ |
| _Member 3_ | 🔌 Hardware | _..._ |
| _Member 4_ | 💻 Firmware | _..._ |
| _Member 5_ | 📐 Theoretical | _..._ |
| _Member 6_ | 📝 Report | _..._ |

> Teams must have **6–8 members**. Add or remove rows as needed.

---

## 🎓 Supervision

| | |
|---|---|
| 👨‍🏫 **Dr. Essam Nabil Ahmed** | Course supervisor |
| 👩‍🏫 **Eng. Aya Khaled** | Teaching assistant |
| 👩‍🏫 **Eng. Hagar El Halawani** | Teaching assistant |

---

<div align="center">

*Fluid Mechanics 1 & Engineering Fluid Mechanics, Term 5*

</div>
