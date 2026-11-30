<!-- boardrepo-badge:v1 -->
[![View on BoardRepo](https://boardrepo.com/badge/github.svg?v=2)](https://boardrepo.com/b/048dc3a7-22f2-487f-ab61-a92667023f62?ref=github-readme)
<!-- /boardrepo-badge:v1 -->

# Snowflake Compact

A **2-layer, resistorless, 30-LED interactive PCB earring** (`26.2 × 31.8 mm`, `0.8 mm` FR4) driven by a single **ATtiny406** microcontroller and a replaceable **CR1220** coin cell.

<p align="center">
  <img src="zine/snowflake-poster.png" alt="Snowflake Compact Hardware Zine Poster" width="76%" />
</p>

<p align="center">
  <img src="docs/3d-angled-lit-black.png" alt="Snowflake Compact Blender Cycles Lit 3D Render (Black)" width="48%" />
  &nbsp;&nbsp;
  <img src="docs/3d-angled-black.png" alt="Snowflake Compact 3D Perspective (Black)" width="44%" />
</p>

> 📖 **Hardware Zine Poster:** [zine/snowflake-compact-zine.pdf](zine/snowflake-compact-zine.pdf) | [zine/snowflake-poster.png](zine/snowflake-poster.png) | [zine/index.html](zine/index.html)

---

## Highlights

| Spec | Value |
|---|---|
| **Dimensions** | `26.16 × 31.79 mm` (including `1.2 mm` hanger hole) |
| **Stackup** | **2-layer** `0.8 mm` FR4, **HASL** (or Lead-Free HASL), white silkscreen snowflake art |
| **MCU** | Microchip **ATtiny406-MNR / -MFR** (`3 × 3 mm` VQFN-20) |
| **LEDs** | **30** warm-white low-$V_F$ LEDs (`6 × 1206` inner, `6 × 0805` middle, `18 × 0603` tips/branches) |
| **Passives** | **1** capacitor (`4.7 µF` 0603), **0** resistors |
| **Control** | **6-pin Charlieplexing** (`PC3, PC0, PB3, PA7, PA4, PA2`) + `ALPS SKRK` tactile button (`PB1`) |
| **Power** | Replaceable **CR1220** coin cell in a rear **Keystone 3000** SMD retainer |

---

## 3D Views & Schematic

<p align="center">
  <img src="docs/front-black.png" alt="Front 3D (Black)" width="32%" />
  <img src="docs/back-black.png" alt="Back 3D (Black)" width="32%" />
  <img src="docs/schematic.png" alt="Schematic" width="32%" />
</p>

---

## 6 Firmware Lighting Modes

Bare-metal AVR C firmware ([firmware/main.c](firmware/main.c)) running at `1.25 MHz` with `SLEEP_MODE_PWR_DOWN` RTC PIT wakeups and low-battery cutoff (`~2.65 V`):

| Mode | Effect |
|---|---|
| **0** | **Twinkle & Shimmer** — 3 random LEDs multiplexed per frame |
| **1** | **Radial Bloom** — pulses outward from `1206` inner ring → `0805` → branches → `0603` tips |
| **2** | **Comet Spin** — sweeps all 5 LEDs per arm around 360° |
| **3** | **Swirling Spiral** — rotational + radial walk across all 30 LEDs |
| **4** | **Dual-Helix** — spins opposite arm pairs together |
| **5** | **Crystal Avalanche** — rapid bursts alternating rings, branches, and sparkles |

- **Short press `SW1`:** cycle modes
- **Hold `~0.75 s`:** deep sleep (press again to wake)

---

## Repository Structure

- [Snowflake-compact.kicad_pro](Snowflake-compact.kicad_pro), [Snowflake-compact.kicad_pcb](Snowflake-compact.kicad_pcb), [Snowflake-compact.kicad_sch](Snowflake-compact.kicad_sch) — KiCad project
- [Snowflake.pretty/](Snowflake.pretty/) & [3dmodels/](3dmodels/) — local footprints and self-contained `.step` 3D models
- [production/](production/) — ready-to-order [Snowflake-compact-gerbers.zip](production/Snowflake-compact-gerbers.zip), [JLCPCB-BOM.csv](production/JLCPCB-BOM.csv), [JLCPCB-CPL.csv](production/JLCPCB-CPL.csv)
- [gerbers/](gerbers/) — 2-layer HASL Gerbers and Excellon drill file
- [firmware/](firmware/) — `main.c` and `build.sh` (`avr-gcc`)
- [zine/](zine/) — hardware artwork poster (`snowflake-poster.png`, `snowflake-compact-zine.pdf`, `index.html`)
- [docs/](docs/) — Blender Cycles lit 3D render, KiCad 3D renders, and schematic PDF/PNG
- [BOM.csv](BOM.csv) & [LED-map.csv](LED-map.csv) — full bill of materials and Charlieplex matrix

---

## Fabrication & Bring-Up Notes

1. **Order settings:** 2 layers, `0.8 mm` thickness, **Blue** or **Black** solder mask with **White** silkscreen, **HASL** (or **Lead-Free HASL**). Minimum rules: `0.10 mm` (`4 mil`) track/clearance, `0.20 mm` drill / `0.35 mm` via.
2. **LED selection:** Use **low-$V_F$ warm-white LEDs ($V_F \le 2.8\text{ V}$)** so they stay bright on a 3 V CR1220 cell.
3. **Flashing:** Remove the CR1220 cell, power at regulated `3.0 V` via `TP2` (`VCC`) and `TP3` (`GND`), and flash via `TP1` (`UPDI`).
