# ⚙️ Mechanical Subteam

> Turning the theory into a physical, accurate and portable device.

![Role](https://img.shields.io/badge/role-mechanical%20design-0696D7?style=flat-square)
![CAD](https://img.shields.io/badge/CAD-SolidWorks%20%2F%20Fusion%20360-orange?style=flat-square)
![Fabrication](https://img.shields.io/badge/fabrication-3D%20printing%20%2F%20workshop-green?style=flat-square)

---

## 🎯 Role

The mechanical subteam designs, fabricates and assembles everything physical in the viscometer. The central job is to **realize the geometry the theory assumes** (concentricity, gap, lengths) while keeping the device **portable, robust, safe and cheap**.

---

## 🛠️ Responsibilities

- 📐 Turn the theoretical geometry (radii, gap, immersion length, ball size, etc.) into a **3D CAD model** and **manufacturing drawings**.
- 🧱 Design the **frame/base**, **motor mount**, **spindle or measuring element**, and **sample container**.
- 🎯 Control **alignment and concentricity**. Misalignment is one of the main error sources, so define tolerances and an alignment procedure.
- 🌡️ Provide a **mounting point for the temperature probe** in contact with the liquid, away from moving parts.
- 🔌 Make room for **electronics, wiring, sensors and the display** in coordination with the hardware team.
- 🧼 Make the device **easy to clean** between fluids (water, glycerin, oil) and **safe** (guards, no sharp edges, spill containment).
- 🏭 Choose **materials and fabrication methods** (3D printing, laser cutting, machining) and keep the **cost** low.
- 💰 Supply **itemized mechanical costs in EGP** for the BOM.
- 🧪 Support **testing**: set-up, assembly, filling, cleaning and photo documentation.

---

## 🧰 Software & Tools

| Purpose | Tools |
|---|---|
| 3D modelling & assembly | SolidWorks / Fusion 360 |
| Technical drawings | SolidWorks Drawings / AutoCAD |
| Structural / fit checks | CAD interference check, simple hand calculations |
| 3D printing | Cura / PrusaSlicer *(if printing parts)* |
| Workshop | Lathe, drill, saw, laser cutter, calipers, dial indicator |

> 📝 *Edit to match the tools your subteam actually uses.*

---

## 📦 Deliverables

- [ ] CAD model of the full assembly (`.step` plus native files)
- [ ] 2D manufacturing drawings with tolerances
- [ ] Exploded view and assembly instructions
- [ ] Fabricated and assembled prototype
- [ ] Mechanical bill of materials with costs (EGP)
- [ ] Alignment / zeroing procedure
- [ ] Photos of fabrication, assembly and testing
- [ ] Mechanical sources-of-error analysis (inputs to the theoretical team)

---

## 🗂️ Suggested Folder Structure

```text
mechanical/
├── cad/              # Native CAD files and .step exports
├── drawings/         # PDF manufacturing drawings
├── fabrication/      # STL / DXF files for printing and cutting
├── assembly/         # Assembly steps, exploded views
├── bom/              # Mechanical BOM with costs (EGP)
├── photos/           # Build and testing photos
└── README.md
```

---

## 🔗 Interfaces With Other Subteams

| With | What is exchanged |
|---|---|
| 📐 Theoretical | Required dimensions, speed limits, tolerances that keep the flow in the valid regime |
| 🔌 Hardware | Motor and sensor mounting, cable routing, enclosure space |
| 💻 Firmware | Fixed geometry constants (radii, lengths) used in the equations |
| 📝 Report | Drawings, renders, photos, costs |

---

## ⚠️ Mechanical Error Sources to Quantify

- Shaft **eccentricity / wobble** and non-concentric mounting
- **Gap tolerance** between rotating and stationary parts
- **Immersion depth** variation and end effects
- **Friction / bearing drag** (zero-load offset)
- **Vibration** from the motor
- **Temperature gradients** in the sample

---

## 📏 Conventions

- Units: **mm** for CAD, **SI** for any calculations.
- File naming: `part_name_vX.ext` (e.g. `spindle_v2.step`).
- Commit exports (`.step`, `.pdf`, `.png`), not temporary or backup files.

---

## 🧑‍🤝‍🧑 Members

| Name | Contribution |
|---|---|
| _..._ | _..._ |
