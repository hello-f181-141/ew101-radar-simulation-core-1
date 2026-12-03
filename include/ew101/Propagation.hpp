#ifndef EW101_PROPAGATION_HPP
#define EW101_PROPAGATION_HPP

#include <cmath>
#include <stdexcept>
#include "ew101/Units.hpp"

namespace ew101::propagation {

inline constexpr double SPEED_OF_LIGHT_MPS = 299792458.0;
inline constexpr double PI = 3.14159265358979323846;

// Dalga boyu: lambda = c / f
[[nodiscard]] inline units::Meter wavelength(units::Hz frequency) {
    const double f = frequency.value();
    if (!std::isfinite(f) || f <= 0.0) {
        throw std::domain_error("wavelength: frequency must be finite and strictly positive.");
    }
    return units::Meter{SPEED_OF_LIGHT_MPS / f};
}

// Dogrusal Serbest Uzay Yayilim Kaybi: L_fs = (4 * pi * d * f / c)^2
[[nodiscard]] inline double free_space_path_loss_linear(units::Meter distance, units::Hz frequency) {
    const double d = distance.value();
    const double f = frequency.value();
    if (!std::isfinite(d) || d <= 0.0) {
        throw std::domain_error("free_space_path_loss_linear: distance must be finite and strictly positive.");
    }
    if (!std::isfinite(f) || f <= 0.0) {
        throw std::domain_error("free_space_path_loss_linear: frequency must be finite and strictly positive.");
    }
    const double ratio = (4.0 * PI * d * f) / SPEED_OF_LIGHT_MPS;
    const double result = ratio * ratio;
    if (!std::isfinite(result)) {
        throw std::overflow_error("free_space_path_loss_linear: result overflows IEEE-754 double.");
    }
    return result;
}

// Logaritmik Serbest Uzay Yayilim Kaybi: L_fs [dB] = 20 * log10(4 * pi * d * f / c)
[[nodiscard]] inline units::dB free_space_path_loss(units::Meter distance, units::Hz frequency) {
    const double d = distance.value();
    const double f = frequency.value();
    if (!std::isfinite(d) || d <= 0.0) {
        throw std::domain_error("free_space_path_loss: distance must be finite and strictly positive.");
    }
    if (!std::isfinite(f) || f <= 0.0) {
        throw std::domain_error("free_space_path_loss: frequency must be finite and strictly positive.");
    }
    const double factor = (4.0 * PI * d * f) / SPEED_OF_LIGHT_MPS;
    return units::dB{20.0 * std::log10(factor)};
}

// EW 101 Tek Yonlu Link Butcesi (dBm): P_R = P_T + G_T + G_R - L_FS - L_misc
[[nodiscard]] inline units::dBm received_power(
    units::dBm tx_power,
    units::dB tx_gain,
    units::dB rx_gain,
    units::Meter distance,
    units::Hz frequency,
    units::dB misc_losses = units::dB{0.0}) {
    const units::dB fspl = free_space_path_loss(distance, frequency);
    return tx_power + tx_gain + rx_gain - fspl - misc_losses;
}

// EW 101 Tek Yonlu Link Butcesi (dBW): P_R = P_T + G_T + G_R - L_FS - L_misc
[[nodiscard]] inline units::dBW received_power(
    units::dBW tx_power,
    units::dB tx_gain,
    units::dB rx_gain,
    units::Meter distance,
    units::Hz frequency,
    units::dB misc_losses = units::dB{0.0}) {
    const units::dB fspl = free_space_path_loss(distance, frequency);
    return tx_power + tx_gain + rx_gain - fspl - misc_losses;
}

}  // namespace ew101::propagation

#endif  // EW101_PROPAGATION_HPP
