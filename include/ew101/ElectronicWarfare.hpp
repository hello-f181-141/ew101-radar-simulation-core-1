#ifndef EW101_ELECTRONIC_WARFARE_HPP
#define EW101_ELECTRONIC_WARFARE_HPP

#include <cmath>
#include <stdexcept>
#include "ew101/Propagation.hpp"
#include "ew101/Units.hpp"

namespace ew101::ew {

inline constexpr double BOLTZMANN_J_PER_K = 1.380649e-23;
inline constexpr double STANDARD_TEMP_K   = 290.0;

// Lineer alici termal gurultu gucu: N = k * T * B * F_linear [Watt]
[[nodiscard]] units::Watt thermal_noise_power(
    units::Hz bandwidth,
    units::dB noise_figure,
    double temperature_kelvin = STANDARD_TEMP_K);

// Logaritmik alici termal gurultu tabani [dBm]
[[nodiscard]] units::dBm thermal_noise_floor(
    units::Hz bandwidth,
    units::dB noise_figure,
    double temperature_kelvin = STANDARD_TEMP_K);

// Alici duyarliligi: S_min = N_floor + SNR_min [dBm]
[[nodiscard]] units::dBm receiver_sensitivity(
    units::Hz bandwidth,
    units::dB noise_figure,
    units::dB required_snr,
    double temperature_kelvin = STANDARD_TEMP_K);

// Karistirici bant genisligi kaybi: B_J > B_R ise L_bw = 10 * log10(B_J / B_R), degilse 0 dB
[[nodiscard]] units::dB bandwidth_mismatch_loss(units::Hz jammer_bw, units::Hz receiver_bw);

// Dogrudan alici girisindeki guclerden J/S hesabi: J[dBm] - S[dBm]
[[nodiscard]] constexpr units::dB jamming_to_signal(
    units::dBm jammer_power_at_rx,
    units::dBm signal_power_at_rx) noexcept {
    return jammer_power_at_rx - signal_power_at_rx;
}

// ============================================================================
// Haberlesme (Comms) Karistirma Parametreleri ve J/S Cozucu
// ============================================================================
struct CommsJammingParams {
    units::dBm tx_power;
    units::dB  tx_gain;
    units::dB  rx_gain_to_tx;
    units::Meter tx_distance;
    units::dB  tx_misc_losses{0.0};

    units::dBm jammer_power;
    units::dB  jammer_gain;
    units::dB  rx_gain_to_jammer;
    units::Meter jammer_distance;
    units::dB  jammer_misc_losses{0.0};

    units::Hz  frequency;
    units::Hz  receiver_bandwidth;
    units::Hz  jammer_bandwidth;
};

[[nodiscard]] units::dB comms_jamming_to_signal(const CommsJammingParams& p);

// ============================================================================
// Kendini Koruma (Self-Screening Jamming - SSJ) Parametreleri ve Cozuculeri
// ============================================================================
struct SelfScreeningJammingParams {
    units::Watt radar_tx_power;
    units::dB   radar_antenna_gain;
    units::SquareMeter target_rcs;
    units::Hz   radar_bandwidth;

    units::Watt jammer_tx_power;
    units::dB   jammer_antenna_gain;
    units::Hz   jammer_bandwidth;
    units::dB   polarization_loss{3.0};
};

[[nodiscard]] units::dB self_screening_js(
    const SelfScreeningJammingParams& p,
    units::Meter range);

[[nodiscard]] units::Meter self_screening_burn_through_range(
    const SelfScreeningJammingParams& p,
    units::dB required_js_threshold);

// ============================================================================
// Uzaktan Destek Karistirmasi (Stand-Off Jamming - SOJ)
// Fiziksel Turetim:
//   Radar yanki gucu (ana huzme):   S = (P_R * G_R^2 * lambda^2 * sigma) / ((4*pi)^3 * R_T^4)
//   SOJ karistirma gucu (yan kulak): J = (P_J * G_J * G_SL * lambda^2) / ((4*pi)^2 * R_J^2 * L_bw * L_pol)
//   Oran (J/S)_SOJ = (P_J * G_J * G_SL * 4 * pi * R_T^4) / (P_R * G_R^2 * sigma * R_J^2 * L_bw * L_pol)
// ============================================================================
struct StandOffJammingParams {
    units::Watt radar_tx_power;
    units::dB   radar_mainlobe_gain;
    units::dB   radar_sidelobe_gain;
    units::SquareMeter target_rcs;
    units::Hz   radar_bandwidth;

    units::Watt jammer_tx_power;
    units::dB   jammer_antenna_gain;
    units::Meter jammer_range;
    units::Hz   jammer_bandwidth;
    units::dB   polarization_loss{3.0};
};

template <typename PowerLogType>
struct StandOffJammingLogParams {
    PowerLogType radar_tx_power;
    units::dB    radar_mainlobe_gain;
    units::dB    radar_sidelobe_gain;
    units::SquareMeter target_rcs;
    units::Hz    radar_bandwidth;

    PowerLogType jammer_tx_power;
    units::dB    jammer_antenna_gain;
    units::Meter jammer_range;
    units::Hz    jammer_bandwidth;
    units::dB    polarization_loss{3.0};
};

// Lineer Watt girisli Stand-Off J/S ve Burn-Through cozumleri
[[nodiscard]] units::dB stand_off_js(
    const StandOffJammingParams& p,
    units::Meter target_range);

[[nodiscard]] units::Meter stand_off_burn_through_range(
    const StandOffJammingParams& p,
    units::dB required_js_threshold);

// Logaritmik (dBm / dBW) girisli Stand-Off J/S ve Burn-Through asiri yuklemeleri
[[nodiscard]] units::dB stand_off_js(
    const StandOffJammingLogParams<units::dBm>& p,
    units::Meter target_range);

[[nodiscard]] units::dB stand_off_js(
    const StandOffJammingLogParams<units::dBW>& p,
    units::Meter target_range);

[[nodiscard]] units::Meter stand_off_burn_through_range(
    const StandOffJammingLogParams<units::dBm>& p,
    units::dB required_js_threshold);

[[nodiscard]] units::Meter stand_off_burn_through_range(
    const StandOffJammingLogParams<units::dBW>& p,
    units::dB required_js_threshold);

}  // namespace ew101::ew

#endif  // EW101_ELECTRONIC_WARFARE_HPP
