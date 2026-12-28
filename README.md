<div align="center">

# 🧪 Fluid-Project--Viscometer

### Design & Build a Viscometer for Newtonian Fluids

*Engineering Fluid Mechanics 1 · Alexandria University, Faculty of Engineering · Team Newtonians*

![Status](https://img.shields.io/badge/status-in%20development-orange?style=for-the-badge)
![Course](https://img.shields.io/badge/course-Fluid%20Mechanics-1f3a5f?style=for-the-badge)
![Report](https://img.shields.io/badge/report-LaTeX-008080?style=for-the-badge&logo=latex&logoColor=white)
![Firmware](https://img.shields.io/badge/firmware-Arduino%20Nano-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![CAD](https://img.shields.io/badge/CAD-SolidWorks-0696D7?style=for-the-badge)

**A portable, low-cost rotational viscometer that reads temperature, speed, dynamic viscosity (cP) and kinematic viscosity (cSt) of transparent and opaque liquids.**

<img src="documentation/figures/viscometer%20(1).png" alt="CAD model of the final viscometer design" width="450">

*CAD model of the final design*

</div>

---

## 📑 Table of Contents

- [🎯 Project Overview](#-project-overview)
- [⚙️ How It Works](#️-how-it-works)
- [👥 Subteams](#-subteams)
- [🗂️ Repository Structure](#️-repository-structure)
- [🧰 Tools & Components](#-tools--components)
- [🧫 Testing & Results](#-testing--results)
- [💰 Cost](#-cost)
- [🧑‍🤝‍🧑 Team](#-team)
- [🎓 Supervision](#-supervision)

---

## 🎯 Project Overview

We designed and built a viscometer for **Newtonian liquids**, transparent or opaque, such as water, glycerin and motor oil. It is modular, easy to repair and backed by a theoretical derivation and uncertainty analysis.

> **Measurement principle:** rotational, concentric-cylinder (Couette flow, Margules equation)

---

## ⚙️ How It Works

A DC gear motor turns a spindle inside the sample. The fluid's drag produces a reaction torque on the free-to-rotate motor housing, whose lever arm presses on a load cell. This reading is combined with the motor current to estimate the torque Γ:

$$\mu = \frac{\Gamma}{4\pi L \omega}\left(\frac{1}{R_1^2}-\frac{1}{R_2^2}\right), \qquad \nu = \frac{\mu}{\rho}$$

| Parameter | Value |
|---|---|
| Spindle radius R₁ | 31.5 mm |
| Cup radius R₂ | 35.0 mm |
| Spindle length L | 80 mm |
| Low-viscosity speed (water, 60% glycerin) | 13 rpm |
| High-viscosity speed (100% glycerin, oil) | 60 rpm |

A second load cell measures the sample mass, an encoder wheel measures speed and a DS18B20 probe records temperature.

---

## 👥 Subteams

| Subteam | Members | Responsibility |
|---|---|---|
| 📐 **R&D** | Mohamed Zein, Maya El-Mekky | Theory and principle selection, uncertainty analysis, validity-regime checks |
| ⚙️ **Mechanical** | Mohamed Hesham, Ibrahim Nour | Frame and rotating parts, fabrication, alignment |
| 💻 **Hardware & Firmware** | Abdelrahman Elgamal, Abdelrahman Samy | Sensor selection, actuation, wiring, acquisition and calibration |

---

## 🗂️ Repository Structure

```text
Fluid-Project--Viscometer/
├── ⚙️ mechanical/          # CAD models, drawings, fabrication files
├── 🔌 hardware/            # Schematics, wiring diagrams, datasheets
├── 💻 firmware/            # Arduino source code and calibration data
├── 📐 theoretical/         # Derivations and uncertainty analysis
├── 📝 documentation/       # Report and figures
└── 📄 README.md
```

---

## 🧰 Tools & Components

| Area | Used |
|---|---|
| CAD | SolidWorks |
| Circuit design | Proteus |
| Firmware | Arduino IDE (C/C++) |
| Electronics | Arduino Nano, JGA25-370 gear motor, L298N driver, 2 × load cell + HX711, current sensor, LM393 speed sensor, DS18B20, 16×4 I²C LCD, rotary encoder, XL4016 buck converter |
| Structure | Stacked 3 mm MDF, 3D-printed parts |

---

## 🧫 Testing & Results

Testing is **not yet complete**. Readings so far:

| Fluid | T (°C) | Speed (rpm) | Measured µ (cP) | Reference µ (cP) | Error |
|---|:---:|:---:|:---:|:---:|:---:|
| 💧 Water (indicative only) | 20.3 | 13 | 0.97 | 1.002 | 3.19% |
| 🧴 Glycerin 100% | 20.5 | 60 | 1412.3 | 1414 | 0.12% |
| 🛢️ Opaque oil | 20.8 | 60 | 301 | 300 (assumed) | N/A |

Water at 13 rpm is slightly above the estimated Taylor limit and its torque is very small.

---

## 💰 Cost

Total bill of materials: **2005 EGP**. The full itemized list is in the report.

---

## 🧑‍🤝‍🧑 Team

| Name | Subteam |
|---|---|
| Mohamed Zein | 📐 R&D |
| Maya El-Mekky | 📐 R&D |
| Mohamed Hesham | ⚙️ Mechanical |
| Ibrahim Nour | ⚙️ Mechanical |
| Abdelrahman Elgamal | 💻 Hardware & Firmware |
| Abdelrahman Samy | 💻 Hardware & Firmware |

---

## 📬 Contact & Acknowledgments

**Team:**

- **Mohamed Zein**: [LinkedIn](https://www.linkedin.com/in/mohamed-zein-el-din-7617b7316?utm_source=share_via&utm_content=profile&utm_medium=member_ios) 
- **Maya El-Mekky**: [LinkedIn](https://www.linkedin.com/in/maya-elmekky-7a1b61364?utm_source=share_via&utm_content=profile&utm_medium=member_ios) 
- **Mohamed Hesham**: [LinkedIn](https://www.linkedin.com/in/mohamed-hesham-11a46a356/) 
- **Ibrahim Nour**: [LinkedIn](https://www.linkedin.com/in/ibrahim-nour-b05133382/) 
- **Abdelrahman Elgamal**: [LinkedIn](https://www.linkedin.com/in/abdelrahman-elgamal-b55b9a381?utm_source=share_via&utm_content=profile&utm_medium=member_android) 
- **Abdelrahman Samy**: [LinkedIn](https://www.linkedin.com/in/abdelrahman-samy-313a55379?utm_source=share_via&utm_content=profile&utm_medium=member_android) 

Special thanks to Dr. Essam Nabil Ahmed, Eng. Aya Khaled and Eng. Hagar El Halawani for their supervision and support.

## 🎓 Supervision

| | |
|---|---|
| 👨‍🏫 **Dr. Essam Nabil Ahmed** | Course supervisor |
| 👩‍🏫 **Eng. Aya Khaled** | Teaching assistant |
| 👩‍🏫 **Eng. Hagar El Halawani** | Teaching assistant |