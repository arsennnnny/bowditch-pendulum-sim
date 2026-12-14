<div align="center">

# Bowditch Pendulum (Y-Pendulum) — 3D RK4 Simulator

**Nonlinear 3D physics simulator of the Bowditch / Blackburn Y-Pendulum in C++17 with an interactive 3D/2D HTML5 Canvas web app**

[![Author](https://img.shields.io/badge/Author-Arseny%20(@arsennnnny)-1f6feb?style=flat-square&logo=github)](https://github.com/arsennnnny)
[![C++17](https://img.shields.io/badge/C%2B%2B-17%20(0%20deps)-00599C?style=flat-square&logo=cplusplus&logoColor=white)](#build-from-source)
[![Release](https://img.shields.io/badge/Release-v1.0.0-brightgreen?style=flat-square)](https://github.com/arsennnnny/bowditch-pendulum-sim/releases/latest)
[![Platforms](https://img.shields.io/badge/OS-Windows%20%7C%20Linux%20%7C%20macOS%20%7C%20Browser-blue?style=flat-square)](#download--quick-start)
[![License: MIT](https://img.shields.io/badge/License-MIT-lightgrey?style=flat-square)](./LICENSE)

[Download Release (Windows / Linux)](https://github.com/arsennnnny/bowditch-pendulum-sim/releases/latest) · [Live 3D Simulator](https://arsennnnny.github.io/bowditch-pendulum-sim/) · [Full Formula Derivations (FORMULAS.md)](./docs/FORMULAS.md)

<br>

<img src="./assets/gifs/anim_hero_3d.gif" alt="3D Y-Pendulum RK4 Simulation" width="780" />

</div>

---

## About

- **Author:** **Arseny** ([`@arsennnnny`](https://github.com/arsennnnny))
- **Stack:** Pure **C++17** (zero external dependencies) + standalone interactive **HTML5 Canvas** 3D/2D web simulator (`report.html`).

This project simulates the full nonlinear 3D dynamics of a Y-pendulum with independent clamp heights $z_A, z_B$, tabletop coordinate release $(x_0, y_0)$, linear/quadratic damping $(\gamma, \beta)$, and $C^1$-smooth hybrid **Taut $\leftrightarrow$ Slack** string transitions integrated via 4th-order Runge–Kutta (`RK4`, $\Delta t = 1\text{ ms}$, energy drift $\Delta E / E_0 \sim 10^{-12}$).

---

## Simulation Demos

### 1. Lissajous Figures Across Frequency Ratios $\omega_x : \omega_y$
<p align="center">
  <img src="./assets/gifs/anim_lissajous_ratios.gif" alt="Lissajous figures across frequency ratios" width="760" />
</p>

### 2. String Slackening & Asymmetric Clamp Heights ($z_A \neq z_B$)
<table>
  <tr>
    <td align="center" width="50%">
      <img src="./assets/gifs/anim_slackening_3d.gif" alt="3D upper-string slackening transition" width="100%" /><br>
      <sub><b>3D String Slackening</b> (exact transition at $|\varphi| = \arctan(D/h)$)</sub>
    </td>
    <td align="center" width="50%">
      <img src="./assets/gifs/anim_clamps_3d.gif" alt="Asymmetric clamp heights zA != zB" width="100%" /><br>
      <sub><b>Independent Clamp Heights $z_A, z_B$</b> (axis tilt $\alpha$, equilibrium shift $x_{\text{eq}}$)</sub>
    </td>
  </tr>
</table>

### 3. Large-Amplitude Nonlinear Precession
<p align="center">
  <img src="./assets/gifs/anim_precession_xy.gif" alt="Nonlinear precession at large amplitudes" width="700" />
</p>

---

## Mathematical Model & Formula Derivations

Every equation implemented in the C++17 engine is derived step by step in [**`docs/FORMULAS.md`**](./docs/FORMULAS.md):
- Tilted suspension axis $AB$ ($z_A \neq z_B$), 3D half-span $D$, tilt angle $\alpha$, and knot radius $h = \sqrt{l_1^2 - D^2}$
- Orthonormal tilted basis and exact 3D bob coordinates $(x, y, z)$
- Lagrangian $L = T - V$ and coupled Euler–Lagrange equations for $\ddot\theta, \ddot\varphi$ with drag $(\gamma, \beta)$
- Equilibrium shift $x_{\text{eq}} = h\sin\alpha$, small-angle frequencies $\omega_x, \omega_y$, and non-monotonic peak at $D^* = l_1 / \sqrt{2}$
- String tensions $T_2, T_A, T_B$, exact slackening boundary $\varphi_{\text{crit}} = \arctan(D/h)$, and $C^1$ hybrid spherical-pendulum switching
- Tabletop inverse kinematics $(x_0, y_0) \to (\theta_0, \varphi_0)$ and RK4 accuracy verification

---

## Download & Quick Start

### Option 1 — Run Immediately in Browser (No Install)
1. Open the live web simulator: **[https://arsennnnny.github.io/bowditch-pendulum-sim/](https://arsennnnny.github.io/bowditch-pendulum-sim/)**
2. Or download `report.html` (or an archive) from [**Releases**](https://github.com/arsennnnny/bowditch-pendulum-sim/releases/latest) and double-click **`report.html`** to run completely offline.

### Option 2 — Prebuilt Binaries from GitHub Releases (Windows / Linux)
Open [**Releases → v1.0.0**](https://github.com/arsennnnny/bowditch-pendulum-sim/releases/latest):
- **Windows 10 / 11:** download `bowditch-pendulum-windows-v1.0.0.zip`, extract, and run `bowditch_sim.exe` (generates `data/*.csv`, `figures/*.svg`, and `report.html`) or open `report.html` directly.
- **Linux (x86-64):** download `bowditch-pendulum-linux-v1.0.0.tar.gz`, extract, and run:
  ```bash
  chmod +x bowditch_sim
  ./bowditch_sim
  xdg-open report.html
  ```

### Option 3 — Build from Source (C++17, Zero Dependencies)
**Linux / macOS:**
```bash
git clone https://github.com/arsennnnny/bowditch-pendulum-sim.git
cd bowditch-pendulum-sim
make run
```

**Windows (MSYS2 / MinGW-w64):**
```powershell
git clone https://github.com/arsennnnny/bowditch-pendulum-sim.git
cd bowditch-pendulum-sim
g++ -O2 -std=c++17 -static main.cpp -o bowditch_sim.exe
.\bowditch_sim.exe
start .\report.html
```

---

## How to Use the Interactive Simulator

| Control | Function |
| --- | --- |
| **Left Viewport (3D Apparatus)** | **Left-drag** to orbit · **Scroll** to zoom · **Right-drag** to pan · Buttons `3D`, `X–Z`, `Y–Z`, `X–Y`, and `3D trail` switch camera presets. |
| **Right Viewport (2D Table `X–Y`)** | **Click or drag** anywhere on the coordinate grid to set the release position `(x₀, y₀)` from rest (`Δψ = 0°`). |
| **Geometry Sliders** | Adjust upper string `l₁`, half-span `d`, lower string `l₂`, and independent clamp heights `z_A`, `z_B`. |
| **Damping & Energy Pumping** | Linear drag `γ` and quadratic drag `β`; negative values enable energy pumping (`efficiency > 100%`). |
| **Frequency Presets** | Instant geometry presets for `2:1`, `3:2`, `4:3`, `5:4`, `5:3`, `√2:1`, clamp leveling, and an easter-egg mode. |
| **Live Telemetry** | Displays $h / h_{\text{eff}}$, tilt $\Delta z / \alpha$, theoretical $\omega_x/\omega_y$, critical angle $\varphi_{\text{crit}}$, energy $E/E_0$, string tensions $T_2, T_A, T_B$, and live **TAUT / SLACK A / SLACK B** status. |

Below the simulator, `report.html` also includes the schematic diagram, 5 series of vector SVG plots, and a summary table of all 22 C++ simulation runs.

---

## Repository Structure

```text
bowditch-pendulum-sim/
├── main.cpp              # 5-series RK4 experiment driver (22 runs) → CSV, SVG, HTML
├── pendulum.hpp          # Header-only C++17 3D physics core (Lagrangian, Taut↔Slack, RK4)
├── svg_writer.hpp        # Vector SVG schematic & trajectory grid generator
├── html_report.hpp       # Standalone interactive 3D/2D HTML5 simulator generator
├── Makefile              # Linux/macOS & Windows MinGW build targets
├── report.html           # Ready-to-run interactive 3D/2D web simulator
├── figures/              # 6 generated SVG plots (schematic + 5 series)
├── docs/
│   └── FORMULAS.md       # Complete step-by-step mathematical derivations (LaTeX)
├── assets/gifs/          # Simulation demo GIFs
└── LICENSE               # MIT License — Arseny (@arsennnnny)
```

---

## License

[MIT](./LICENSE) — © 2026 **Arseny** ([`@arsennnnny`](https://github.com/arsennnnny))
