#ifndef EW101_RADAR_HPP
#define EW101_RADAR_HPP

#include <cmath>
#include <stdexcept>
#include "ew101/ElectronicWarfare.hpp"
#include "ew101/Propagation.hpp"
#include "ew101/Units.hpp"

namespace ew101::radar {

struct MonostaticRadarParams {
    units::Watt peak_tx_power;
    units::dB   antenna_gain;
    units::Hz   carrier_frequency;
    units::Hz   receiver_bandwidth;
    units::dB   noise_figure;
    units::dB   system_losses{0.0};
    double      noise_temperature_kelvin{ew::STANDARD_TEMP_K};
};

// Monostatik radar alici yanki gucu: P_r = (P_t * G^2 * lambda^2 * sigma) / ((4*pi)^3 * R^4 * L_sys)
[[nodiscard]] inline units::Watt echo_power(
    const MonostaticRadarParams& p,
    units::SquareMeter target_rcs,
    units::Meter range) {
    const double pt    = p.peak_tx_power.value();
    const double sigma = target_rcs.value();
    const double r     = range.value();

    if (!std::isfinite(pt) || pt <= 0.0) {
        throw std::domain_error("echo_power: peak_tx_power must be finite and strictly positive.");
    }
    if (!std::isfinite(sigma) || sigma <= 0.0) {
        throw std::domain_error("echo_power: target_rcs must be finite and strictly positive.");
    }
    if (!std::isfinite(r) || r <= 0.0) {
        throw std::domain_error("echo_power: range must be finite and strictly positive.");
    }

    const double g_lin      = units::dB_to_linear(p.antenna_gain);
    const double loss_lin   = units::dB_to_linear(p.system_losses);
    const double lambda     = propagation::wavelength(p.carrier_frequency).value();
    const double four_pi_3  = std::pow(4.0 * propagation::PI, 3.0);
    const double r_squared  = r * r;
    const double r_fourth   = r_squared * r_squared;

    const double numerator   = pt * (g_lin * g_lin) * (lambda * lambda) * sigma;
    const double denominator = four_pi_3 * r_fourth * loss_lin;

    return units::Watt{numerator / denominator};
}

// Monostatik radar tek darbe SNR [dB]
[[nodiscard]] inline units::dB single_pulse_snr(
    const MonostaticRadarParams& p,
    units::SquareMeter target_rcs,
    units::Meter range) {
    const units::Watt pr    = echo_power(p, target_rcs, range);
    const units::Watt noise = ew::thermal_noise_power(
        p.receiver_bandwidth, p.noise_figure, p.noise_temperature_kelvin);

    return units::linear_to_dB(pr / noise);
}

// Belirli bir SNR_min esigi icin maksimum tespit menzili R_max [m]
[[nodiscard]] inline units::Meter max_detection_range(
    const MonostaticRadarParams& p,
    units::SquareMeter target_rcs,
    units::dB required_snr) {
    const double pt    = p.peak_tx_power.value();
    const double sigma = target_rcs.value();

    if (!std::isfinite(pt) || pt <= 0.0) {
        throw std::domain_error("max_detection_range: peak_tx_power must be finite and strictly positive.");
    }
    if (!std::isfinite(sigma) || sigma <= 0.0) {
        throw std::domain_error("max_detection_range: target_rcs must be finite and strictly positive.");
    }

    const double g_lin     = units::dB_to_linear(p.antenna_gain);
    const double loss_lin  = units::dB_to_linear(p.system_losses);
    const double snr_lin   = units::dB_to_linear(required_snr);
    const double lambda    = propagation::wavelength(p.carrier_frequency).value();
    const double noise_w   = ew::thermal_noise_power(
        p.receiver_bandwidth, p.noise_figure, p.noise_temperature_kelvin).value();
    const double four_pi_3 = std::pow(4.0 * propagation::PI, 3.0);

    const double r_fourth = (pt * (g_lin * g_lin) * (lambda * lambda) * sigma) /
                            (four_pi_3 * noise_w * loss_lin * snr_lin);

    return units::Meter{std::sqrt(std::sqrt(r_fourth))};
}

// Belirli bir menzilde tespit edilebilecek minimum RCS [m^2]
[[nodiscard]] inline units::SquareMeter min_detectable_rcs(
    const MonostaticRadarParams& p,
    units::Meter range,
    units::dB required_snr) {
    const double pt = p.peak_tx_power.value();
    const double r  = range.value();

    if (!std::isfinite(pt) || pt <= 0.0) {
        throw std::domain_error("min_detectable_rcs: peak_tx_power must be finite and strictly positive.");
    }
    if (!std::isfinite(r) || r <= 0.0) {
        throw std::domain_error("min_detectable_rcs: range must be finite and strictly positive.");
    }

    const double g_lin     = units::dB_to_linear(p.antenna_gain);
    const double loss_lin  = units::dB_to_linear(p.system_losses);
    const double snr_lin   = units::dB_to_linear(required_snr);
    const double lambda    = propagation::wavelength(p.carrier_frequency).value();
    const double noise_w   = ew::thermal_noise_power(
        p.receiver_bandwidth, p.noise_figure, p.noise_temperature_kelvin).value();
    const double four_pi_3 = std::pow(4.0 * propagation::PI, 3.0);
    const double r_squared = r * r;
    const double r_fourth  = r_squared * r_squared;

    const double sigma_min = (four_pi_3 * r_fourth * noise_w * loss_lin * snr_lin) /
                             (pt * (g_lin * g_lin) * (lambda * lambda));

    return units::SquareMeter{sigma_min};
}

}  // namespace ew101::radar

#endif  // EW101_RADAR_HPP
