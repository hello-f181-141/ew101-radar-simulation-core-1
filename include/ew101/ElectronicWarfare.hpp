#ifndef EW101_ELECTRONIC_WARFARE_HPP
#define EW101_ELECTRONIC_WARFARE_HPP

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "ew101/Propagation.hpp"
#include "ew101/Units.hpp"

namespace ew101::ew {

inline constexpr double BOLTZMANN_J_PER_K = 1.380649e-23;
inline constexpr double STANDARD_TEMP_K   = 290.0;

// Lineer alici termal gurultu gucu: N = k * T * B * F_linear [Watt]
[[nodiscard]] inline units::Watt thermal_noise_power(
    units::Hz bandwidth,
    units::dB noise_figure,
    double temperature_kelvin = STANDARD_TEMP_K) {
    const double bw = bandwidth.value();
    if (!std::isfinite(bw) || bw <= 0.0) {
        throw std::domain_error("thermal_noise_power: bandwidth must be finite and strictly positive.");
    }
    if (!std::isfinite(temperature_kelvin) || temperature_kelvin <= 0.0) {
        throw std::domain_error("thermal_noise_power: temperature must be finite and strictly positive.");
    }
    const double noise_factor = units::dB_to_linear(noise_figure);
    return units::Watt{BOLTZMANN_J_PER_K * temperature_kelvin * bw * noise_factor};
}

// Logaritmik alici termal gurultu tabani [dBm]
[[nodiscard]] inline units::dBm thermal_noise_floor(
    units::Hz bandwidth,
    units::dB noise_figure,
    double temperature_kelvin = STANDARD_TEMP_K) {
    return units::to_dBm(thermal_noise_power(bandwidth, noise_figure, temperature_kelvin));
}

// Alici duyarliligi: S_min = N_floor + SNR_min [dBm]
[[nodiscard]] inline units::dBm receiver_sensitivity(
    units::Hz bandwidth,
    units::dB noise_figure,
    units::dB required_snr,
    double temperature_kelvin = STANDARD_TEMP_K) {
    return thermal_noise_floor(bandwidth, noise_figure, temperature_kelvin) + required_snr;
}

// Karistirici bant genisligi kaybi: B_J > B_R ise L_bw = 10 * log10(B_J / B_R), degilse 0 dB
[[nodiscard]] inline units::dB bandwidth_mismatch_loss(units::Hz jammer_bw, units::Hz receiver_bw) {
    const double bj = jammer_bw.value();
    const double br = receiver_bw.value();
    if (!std::isfinite(bj) || bj <= 0.0 || !std::isfinite(br) || br <= 0.0) {
        throw std::domain_error("bandwidth_mismatch_loss: bandwidths must be finite and strictly positive.");
    }
    if (bj <= br) {
        return units::dB{0.0};
    }
    return units::linear_to_dB(bj / br);
}

// Dogrudan alici girisindeki guclerden J/S hesabi: J[dBm] - S[dBm]
[[nodiscard]] constexpr units::dB jamming_to_signal(
    units::dBm jammer_power_at_rx,
    units::dBm signal_power_at_rx) noexcept {
    return jammer_power_at_rx - signal_power_at_rx;
}

// Haberlesme linki icin tam J/S hesabi (EW 101)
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

[[nodiscard]] inline units::dB comms_jamming_to_signal(const CommsJammingParams& p) {
    const units::dBm rx_signal = propagation::received_power(
        p.tx_power, p.tx_gain, p.rx_gain_to_tx, p.tx_distance, p.frequency, p.tx_misc_losses);

    const units::dBm rx_jammer = propagation::received_power(
        p.jammer_power, p.jammer_gain, p.rx_gain_to_jammer, p.jammer_distance, p.frequency, p.jammer_misc_losses);

    const units::dB bw_loss = bandwidth_mismatch_loss(p.jammer_bandwidth, p.receiver_bandwidth);
    return (rx_jammer - rx_signal) - bw_loss;
}

// Kendini Koruma (Self-Screening) Radar J/S Hesabi (EW 101, s. 182)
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

[[nodiscard]] inline units::dB self_screening_js(
    const SelfScreeningJammingParams& p,
    units::Meter range) {
    const double r = range.value();
    const double pr = p.radar_tx_power.value();
    const double pj = p.jammer_tx_power.value();
    const double sigma = p.target_rcs.value();

    if (!std::isfinite(r) || r <= 0.0) {
        throw std::domain_error("self_screening_js: range must be finite and strictly positive.");
    }
    if (!std::isfinite(pr) || pr <= 0.0 || !std::isfinite(pj) || pj <= 0.0) {
        throw std::domain_error("self_screening_js: transmit powers must be finite and strictly positive.");
    }
    if (!std::isfinite(sigma) || sigma <= 0.0) {
        throw std::domain_error("self_screening_js: target RCS must be finite and strictly positive.");
    }

    const double gr_lin = units::dB_to_linear(p.radar_antenna_gain);
    const double gj_lin = units::dB_to_linear(p.jammer_antenna_gain);
    const double l_bw   = units::dB_to_linear(bandwidth_mismatch_loss(p.jammer_bandwidth, p.radar_bandwidth));
    const double l_pol  = units::dB_to_linear(p.polarization_loss);

    const double js_linear = (pj * gj_lin * 4.0 * propagation::PI * r * r) /
                             (pr * gr_lin * sigma * l_bw * l_pol);

    return units::linear_to_dB(js_linear);
}

// Kendini Koruma Burn-Through Menzili: Hedef J/S esiginin yakalandigi menzil
[[nodiscard]] inline units::Meter self_screening_burn_through_range(
    const SelfScreeningJammingParams& p,
    units::dB required_js_threshold) {
    const double pr = p.radar_tx_power.value();
    const double pj = p.jammer_tx_power.value();
    const double sigma = p.target_rcs.value();

    if (!std::isfinite(pr) || pr <= 0.0 || !std::isfinite(pj) || pj <= 0.0) {
        throw std::domain_error("self_screening_burn_through_range: transmit powers must be finite and strictly positive.");
    }
    if (!std::isfinite(sigma) || sigma <= 0.0) {
        throw std::domain_error("self_screening_burn_through_range: target RCS must be finite and strictly positive.");
    }

    const double js_lin = units::dB_to_linear(required_js_threshold);
    const double gr_lin = units::dB_to_linear(p.radar_antenna_gain);
    const double gj_lin = units::dB_to_linear(p.jammer_antenna_gain);
    const double l_bw   = units::dB_to_linear(bandwidth_mismatch_loss(p.jammer_bandwidth, p.radar_bandwidth));
    const double l_pol  = units::dB_to_linear(p.polarization_loss);

    const double r_squared = (js_lin * pr * gr_lin * sigma * l_bw * l_pol) /
                             (4.0 * propagation::PI * pj * gj_lin);

    return units::Meter{std::sqrt(r_squared)};
}

}  // namespace ew101::ew

#endif  // EW101_ELECTRONIC_WARFARE_HPP
