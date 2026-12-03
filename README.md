# EW 101 & Monostatic Radar Link Budget Engine (C++17 / Python)

A zero-overhead, compile-time unit-safe C++17 simulation core and verification suite modeling Electronic Warfare (EW) link budgets, thermal noise floors, self-screening jamming ($J/S$), burn-through range, and monostatic radar detection equations.

Formulations and numerical test baselines are derived from David Adamy's *EW 101: A First Course in Electronic Warfare* and Merrill Skolnik's *Introduction to Radar Systems*.

## Key Engineering Features

* **Compile-Time Dimensional & Unit Safety (`include/ew101/Units.hpp`):**
  * Strongly typed linear (`Watt`, `Meter`, `Hz`, `SquareMeter`) and logarithmic (`dBW`, `dBm`, `dB`) quantities with `static_assert(sizeof(T) == sizeof(double))` zero-overhead guarantees.
  * Prohibits non-physical operations at compile time (e.g., adding two absolute `dBm` powers or mixing `Watt` with `dB`) while enforcing valid link-budget algebra (`dBm + dB -> dBm`, `dBm - dBm -> dB`).
  * Custom SI literals (`_W`, `_kW`, `_dBm`, `_dB`, `_km`, `_MHz`, `_GHz`, `_m2`).
* **RF Propagation & Link Budget (`include/ew101/Propagation.hpp`):**
  * Exact SI wavelength ($\lambda = c / f$), linear and logarithmic Free-Space Path Loss ($L_{\text{FS}}$), and one-way link budgets.
* **Electronic Warfare & Jamming (`include/ew101/ElectronicWarfare.hpp`):**
  * Receiver thermal noise power ($k T_0 B F$), noise floor ($\text{dBm}$), receiver sensitivity ($S_{\min}$), and jammer-to-receiver bandwidth mismatch loss ($L_{\text{bw}}$).
  * Communications $J/S$ analysis and Self-Screening Jamming (SSJ) $J/S$ & burn-through range ($R_{\text{BT}}$) solvers.
* **Monostatic Radar Range Engine (`include/ew101/Radar.hpp`):**
  * Two-way radar echo power ($1/R^4$), single-pulse $\text{SNR}$, maximum detection range ($R_{\max}$), and minimum detectable RCS ($\sigma_{\min}$).
* **Automated Unit Verification (`tests/`):**
  * 18 GoogleTest unit tests covering decade conversions, doubling/fourth-power scaling laws, round-trip inverse consistency, and domain exception handling under strict compiler flags (`/W4 /WX /permissive-`).

## Engagement Analysis Output

Simulated X-Band ($10\text{ GHz}$) monostatic radar ($P_t = 250\text{ kW}, G = 36\text{ dB}, \text{SNR}_{\min} = 13\text{ dB}$) engaging a $\sigma = 5\text{ m}^2$ target protected by a $500\text{ W}$ self-screening jammer:

* **Clear-Sky Max Detection Range ($R_{\max}$):** `57.89 km`
* **Self-Screening Burn-Through Range ($R_{\text{BT}}$ at $J/S = 0\text{ dB}$):** `1.78 km`

![Engagement Analysis](docs/engagement_analysis.png)

## Build, Test & Run

### Prerequisites
* CMake >= 3.25
* C++17 compliant compiler (MSVC 2022/2026, GCC, or Clang)
* Python 3 with `numpy` and `matplotlib`

### Configure, Build & Run Unit Tests
    cmake -S . -B build
    cmake --build build --config Debug
    ctest --test-dir build -C Debug --output-on-failure

### Run Engagement Simulation & Plot
    ./build/Debug/simulate_engagement.exe
    python scripts/plot_engagement.py
