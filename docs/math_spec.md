# Mathematical Specification — EW 101 & Monostatic Radar Link Budget Engine

This document defines the exact physical equations, constants, unit conventions, and modeling assumptions implemented across `include/ew101/` and `src/`.

---

## 1. Physical Constants (CODATA SI Exact)

| Symbol | Constant Name | Value | Unit |
| :--- | :--- | :--- | :--- |
| $c$ | Speed of light in vacuum | $299\,792\,458$ | $\text{m/s}$ |
| $k$ | Boltzmann constant | $1.380649 \times 10^{-23}$ | $\text{J/K}$ |
| $T_0$ | Standard IEEE reference noise temperature | $290.0$ | $\text{K}$ |

---

## 2. Unit System & Logarithmic Conversions (`Units.hpp`)

All physical quantities are strongly typed at compile time (`Watt`, `Meter`, `Hz`, `SquareMeter`, `dBW`, `dBm`, `dB`):

$$P\,[\text{dBW}] = 10 \log_{10}\!\left(\frac{P\,[\text{W}]}{1\,\text{W}}\right), \qquad P\,[\text{dBm}] = P\,[\text{dBW}] + 30$$

$$P\,[\text{W}] = 10^{P\,[\text{dBW}]/10} = 10^{(P\,[\text{dBm}] - 30)/10}$$

Relative gain/loss ratios ($G_{\text{lin}} > 0$):

$$G\,[\text{dB}] = 10 \log_{10}(G_{\text{lin}}), \qquad G_{\text{lin}} = 10^{G\,[\text{dB}]/10}$$

---

## 3. Wavelength & Free-Space Path Loss (`Propagation.hpp`)

### 3.1 Wavelength
$$\lambda = \frac{c}{f} \quad [\text{m}]$$

### 3.2 Free-Space Path Loss (FSPL)
Assuming isotropic radiators in lossless, non-dispersive free space ($d > 0$, $f > 0$):

$$L_{\text{FS,lin}} = \left(\frac{4 \pi d f}{c}\right)^2 = \left(\frac{4 \pi d}{\lambda}\right)^2$$

$$L_{\text{FS}}\,[\text{dB}] = 20 \log_{10}\!\left(\frac{4 \pi d f}{c}\right) = 20\log_{10}(d) + 20\log_{10}(f) - 147.55221677\text{ dB}$$

### 3.3 One-Way RF Link Budget
$$P_R\,[\text{dBm}] = P_T\,[\text{dBm}] + G_T\,[\text{dB}] + G_R\,[\text{dB}] - L_{\text{FS}}\,[\text{dB}] - L_{\text{misc}}\,[\text{dB}]$$

---

## 4. Receiver Thermal Noise & Sensitivity (`ElectronicWarfare.hpp`)

### 4.1 Thermal Noise Power & Noise Floor
For receiver noise bandwidth $B\,[\text{Hz}]$, noise figure $\text{NF}\,[\text{dB}]$ ($F_{\text{lin}} = 10^{\text{NF}/10}$), and system temperature $T\,[\text{K}]$:

$$N = k T B F_{\text{lin}} \quad [\text{W}]$$

$$N_{\text{floor}}\,[\text{dBm}] = 10 \log_{10}(N \cdot 1000) \approx -173.9752 + 10\log_{10}(B) + \text{NF}\quad (\text{at } T = 290\,\text{K})$$

### 4.2 Receiver Sensitivity
$$S_{\min}\,[\text{dBm}] = N_{\text{floor}}\,[\text{dBm}] + \text{SNR}_{\min}\,[\text{dB}]$$

### 4.3 Jammer-to-Receiver Bandwidth Mismatch Loss
For barrage jamming where jammer spectral bandwidth $B_J$ exceeds receiver passband $B_R$:

$$L_{\text{bw}}\,[\text{dB}] = \begin{cases} 10 \log_{10}(B_J / B_R), & B_J > B_R \\ 0, & B_J \le B_R \end{cases}$$

---

## 5. Monostatic Radar Range & SNR Equations (`Radar.hpp`)

### 5.1 Two-Way Radar Echo Power
For a monostatic radar with peak transmit power $P_t\,[\text{W}]$, main-lobe antenna gain $G$, carrier wavelength $\lambda\,[\text{m}]$, non-fluctuating target radar cross section $\sigma\,[\text{m}^2]$ at slant range $R\,[\text{m}]$, and total system losses $L_{\text{sys}}$:

$$P_r = \frac{P_t G^2 \lambda^2 \sigma}{(4\pi)^3 R^4 L_{\text{sys}}} \quad [\text{W}]$$

### 5.2 Single-Pulse Signal-to-Noise Ratio (SNR)
$$\text{SNR} = \frac{P_r}{N} = \frac{P_t G^2 \lambda^2 \sigma}{(4\pi)^3 R^4 (k T_0 B F) L_{\text{sys}}}, \qquad \text{SNR}\,[\text{dB}] = 10\log_{10}(\text{SNR})$$

### 5.3 Maximum Detection Range & Minimum Detectable RCS
Given required detection threshold $\text{SNR}_{\min}$:

$$R_{\max} = \left( \frac{P_t G^2 \lambda^2 \sigma}{(4\pi)^3 k T_0 B F L_{\text{sys}} \text{SNR}_{\min}} \right)^{1/4} \quad [\text{m}]$$

$$\sigma_{\min} = \frac{(4\pi)^3 R^4 k T_0 B F L_{\text{sys}} \text{SNR}_{\min}}{P_t G^2 \lambda^2} \quad [\text{m}^2]$$

---

## 6. Electronic Warfare Jamming Equations (`ElectronicWarfare.hpp`)

### 6.1 Communications Link Jamming-to-Signal Ratio
$$\left(\frac{J}{S}\right)_{\text{comms}}\,[\text{dB}] = P_{R,J}\,[\text{dBm}] - P_{R,S}\,[\text{dBm}] - L_{\text{bw}}\,[\text{dB}]$$

### 6.2 Self-Screening Jamming (SSJ) Derivation & Burn-Through Range
When the jammer is co-located on the target platform ($R_J = R_T = R$) and illuminates the radar main lobe ($G_R$):

* **Target echo power at radar receiver:**
  $$S = \frac{P_R G_R^2 \lambda^2 \sigma}{(4\pi)^3 R^4}$$
* **One-way jammer power entering radar main lobe (including bandwidth mismatch $L_{\text{bw}}$ and polarization loss $L_{\text{pol}}$):**
  $$J = \frac{P_J G_J G_R \lambda^2}{(4\pi)^2 R^2 L_{\text{bw}} L_{\text{pol}}}$$
* **Ratio $(J/S)_{\text{SSJ}}$:**
  $$\left(\frac{J}{S}\right)_{\text{SSJ}} = \frac{J}{S} = \frac{P_J G_J \cdot 4\pi R^2}{P_R G_R \sigma L_{\text{bw}} L_{\text{pol}}}$$
* **Burn-Through Range $R_{\text{BT}}$** (solving for $R$ at threshold $(J/S)_{\text{req}}$):
  $$R_{\text{BT}} = \sqrt{\frac{(J/S)_{\text{req}} \cdot P_R G_R \sigma L_{\text{bw}} L_{\text{pol}}}{4\pi P_J G_J}} \quad [\text{m}]$$

### 6.3 Stand-Off Jamming (SOJ) Derivation & Burn-Through Range
When a dedicated support jammer operates at standoff range $R_J \neq R_T$ outside the radar's main beam, coupling into the radar receiver through antenna sidelobe gain $G_{\text{SL}}$:

* **Target echo power at radar receiver (from target at range $R_T$):**
  $$S = \frac{P_R G_R^2 \lambda^2 \sigma}{(4\pi)^3 R_T^4}$$
* **One-way SOJ power entering radar sidelobe (from jammer at range $R_J$):**
  $$J = \frac{P_J G_J G_{\text{SL}} \lambda^2}{(4\pi)^2 R_J^2 L_{\text{bw}} L_{\text{pol}}}$$
* **Ratio $(J/S)_{\text{SOJ}}$:**
  $$\left(\frac{J}{S}\right)_{\text{SOJ}} = \frac{J}{S} = \frac{P_J G_J G_{\text{SL}} \lambda^2 / \left((4\pi)^2 R_J^2 L_{\text{bw}} L_{\text{pol}}\right)}{P_R G_R^2 \lambda^2 \sigma / \left((4\pi)^3 R_T^4\right)} = \frac{P_J G_J G_{\text{SL}} \cdot 4\pi R_T^4}{P_R G_R^2 \sigma R_J^2 L_{\text{bw}} L_{\text{pol}}}$$
* **Stand-Off Burn-Through Range $R_{\text{BT}}$** (target range $R_T$ at which $(J/S)_{\text{SOJ}} = (J/S)_{\text{req}}$):
  $$R_{\text{BT}} = \left( \frac{(J/S)_{\text{req}} \cdot P_R G_R^2 \sigma R_J^2 L_{\text{bw}} L_{\text{pol}}}{4\pi P_J G_J G_{\text{SL}}} \right)^{1/4} \quad [\text{m}]$$

### Modeling Assumptions
1. Free-space line-of-sight propagation (atmospheric attenuation, multipath, and Earth curvature horizon limits are excluded in the baseline engine).
2. Non-fluctuating (Swerling 0) target RCS $\sigma$.
3. Uniform spectral power density across jammer bandwidth $B_J$.
4. Common internal radar RF front-end losses cancel identically between $J$ and $S$ paths.
