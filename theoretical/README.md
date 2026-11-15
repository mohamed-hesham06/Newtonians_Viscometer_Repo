# 📐 Theoretical Subteam

> The fluid mechanics, equations and error analysis behind every number the device shows.

![Role](https://img.shields.io/badge/role-theory%20%26%20analysis-8A2BE2?style=flat-square)
![Tools](https://img.shields.io/badge/tools-MATLAB%20%2F%20Python-orange?style=flat-square)
![CFD](https://img.shields.io/badge/CFD-ANSYS%20%2F%20COMSOL-blue?style=flat-square)

---

## 🎯 Role

The theoretical subteam provides the **scientific backbone** of the project. It selects and justifies the measurement principle, derives the **working equations**, defines the **limits of validity**, runs **numerical checks**, and carries out the **uncertainty analysis** that proves the accuracy, precision and repeatability of the design.

---

## 🛠️ Responsibilities

- 🧠 **Compare candidate principles** (rotational / concentric cylinder, falling ball, capillary, etc.) and justify the choice for transparent **and** opaque fluids.
- ✍️ **Derive the governing equations** step by step, with assumptions stated clearly.
- 📏 **Size the geometry** (radii, gap, length, ball diameter) and **speed range** so the device covers water to honey-like viscosities.
- 🌀 **Define validity limits**: where the flow regime breaks down, for example
  - Falling ball: **Stokes regime** limit (low particle Reynolds number), wall effects
  - Rotational: **Taylor–Couette instability** onset (critical Taylor number), end effects, viscous heating
- ✅ **Verify operation stays valid** with theoretical checks, **numerical simulation (CFD)** and/or **experimental checks**.
- 🎚️ **Define the calibration method** using fluids of known viscosity.
- 📊 **Uncertainty analysis:** identify and quantify all error sources (mechanical, electrical, software, environmental), propagate them to μ and ν, and discuss accuracy, precision and repeatability.
- 🧪 **Analyze test data**, compare measured values with reference values for water, glycerin and oil, and explain discrepancies.
- 🌡️ **Document temperature dependence** of viscosity and density for each test fluid.
- 📝 Provide the theory, equations and error analysis sections of the **report and poster**.

---

## 📚 Core Equations (to adapt to the chosen principle)

**General definitions**

$$\tau = \mu \frac{du}{dy} \qquad\qquad \nu = \frac{\mu}{\rho}$$

**Unit conversions**

$$1\ \text{cP} = 10^{-3}\ \text{Pa·s} \qquad\qquad 1\ \text{cSt} = 10^{-6}\ \text{m}^2/\text{s}$$

**Rotational (concentric cylinders, inner cylinder rotating, narrow gap or full Couette solution)**

$$\mu = \frac{T\,(R_o^2 - R_i^2)}{4\pi\, L\, \omega\, R_i^2 R_o^2}$$

where $T$ is torque, $\omega$ angular speed, $L$ immersed length, $R_i$ and $R_o$ the inner and outer radii.

**Falling ball (Stokes)**

$$\mu = \frac{2\,(\rho_s - \rho_f)\, g\, r^2}{9\, v}$$

valid only for very low particle Reynolds number, with a wall-effect correction (e.g. Faxén).

**Validity checks**

$$Re_{ball} = \frac{\rho_f\, v\, d}{\mu} \ll 1 \qquad\qquad Ta = \frac{\Omega R_i\, d}{\nu}\sqrt{\frac{d}{R_i}} \ \lesssim\ Ta_{crit}$$

(here $d = R_o - R_i$; $Ta_{crit}$ is about 41 for a narrow gap with only the inner cylinder rotating. **Verify the exact criterion for your geometry.**)

> 📝 *Keep only the equations that match your chosen design and add full derivations in `derivations/`.*

---

## 🧰 Software & Tools

| Purpose | Tools |
|---|---|
| Calculations & plotting | MATLAB, Python (NumPy, SciPy, Matplotlib), Excel |
| CFD / numerical checks | ANSYS Fluent / COMSOL / OpenFOAM |
| Uncertainty analysis | Python / MATLAB (analytical propagation, Monte Carlo) |
| Typesetting equations | LaTeX / Overleaf |
| Reference data | Fluid property tables and datasheets (water, glycerin, motor oil) |

> 📝 *Edit to match the tools your subteam actually uses.*

---

## 📦 Deliverables

- [ ] Principle selection and justification
- [ ] Full derivation of working equations
- [ ] Geometry and speed sizing calculations
- [ ] Validity-limit analysis (regime transitions, instabilities) with checks
- [ ] CFD / numerical verification results
- [ ] Calibration procedure and constants
- [ ] Uncertainty analysis (error budget table and propagation)
- [ ] Reference viscosity and density vs. temperature for the three test fluids
- [ ] Analysis of experimental results and discussion of discrepancies
- [ ] Theory text and figures for the report, poster and presentation

---

## 🗂️ Suggested Folder Structure

```text
theoretical/
├── derivations/        # Equation derivations (PDF / LaTeX)
├── calculations/       # MATLAB / Python scripts and spreadsheets
├── simulation/         # CFD cases, meshes, results
├── uncertainty/        # Error budget and propagation scripts
├── reference_data/     # Known fluid properties vs. temperature
├── results/            # Processed test data and comparison plots
└── README.md
```

---

## 🔗 Interfaces With Other Subteams

| With | What is exchanged |
|---|---|
| ⚙️ Mechanical | Required dimensions, tolerances, maximum speeds |
| 🔌 Hardware | Required sensor range, accuracy and resolution |
| 💻 Firmware | Final equations, calibration constants, validity limits to flag |
| 📝 Report | Theory, error analysis, results and discussion |

---

## 📊 Error Budget Template

| Source | Type | Estimated magnitude | Effect on μ | Mitigation |
|---|---|---|---|---|
| Gap / geometry tolerance | Mechanical | _..._ | _..._ | _..._ |
| Misalignment / eccentricity | Mechanical | _..._ | _..._ | _..._ |
| Speed measurement | Electrical | _..._ | _..._ | _..._ |
| Torque / time measurement | Electrical | _..._ | _..._ | _..._ |
| Temperature measurement | Electrical | _..._ | _..._ | _..._ |
| Density value | Reference data | _..._ | _..._ | _..._ |
| Viscous heating / end effects | Physical | _..._ | _..._ | _..._ |

---

## 🧑‍🤝‍🧑 Members

| Name | Contribution |
|---|---|
| _..._ | _..._ |
