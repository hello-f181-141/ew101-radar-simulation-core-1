#include "ew101/ElectronicWarfare.hpp"

namespace ew101::ew {

namespace {

void validate_positive_finite(double value, const char* message) {
    if (!std::isfinite(value) || value <= 0.0) {
        throw std::domain_error(message);
    }
}

void validate_finite(double value, const char* message) {
    if (!std::isfinite(value)) {
        throw std::domain_error(message);
    }
}

template <typename PowerLogType>
StandOffJammingParams to_linear_soj_params(const StandOffJammingLogParams<PowerLogType>& p) {
    StandOffJammingParams linear{};
    linear.radar_tx_power      = units::to_watt(p.radar_tx_power);
    linear.radar_mainlobe_gain = p.radar_mainlobe_gain;
    linear.radar_sidelobe_gain = p.radar_sidelobe_gain;
    linear.target_rcs          = p.target_rcs;
    linear.radar_bandwidth     = p.radar_bandwidth;
    linear.jammer_tx_power     = units::to_watt(p.jammer_tx_power);
    linear.jammer_antenna_gain = p.jammer_antenna_gain;
    linear.jammer_range        = p.jammer_range;
    linear.jammer_bandwidth    = p.jammer_bandwidth;
    linear.polarization_loss   = p.polarization_loss;
    return linear;
}

}  // namespace

units::Watt thermal_noise_power(
    units::Hz bandwidth,
    units::dB noise_figure,
    double temperature_kelvin) {
    const double bw = bandwidth.value();
    validate_positive_finite(bw, "thermal_noise_power: bandwidth must be finite and strictly positive.");
    validate_positive_finite(temperature_kelvin, "thermal_noise_power: temperature must be finite and strictly positive.");

    const double noise_factor = units::dB_to_linear(noise_figure);
    return units::Watt{BOLTZMANN_J_PER_K * temperature_kelvin * bw * noise_factor};
}

units::dBm thermal_noise_floor(
    units::Hz bandwidth,
    units::dB noise_figure,
    double temperature_kelvin) {
    return units::to_dBm(thermal_noise_power(bandwidth, noise_figure, temperature_kelvin));
}

units::dBm receiver_sensitivity(
    units::Hz bandwidth,
    units::dB noise_figure,
    units::dB required_snr,
    double temperature_kelvin) {
    validate_finite(required_snr.value(), "receiver_sensitivity: required_snr must be finite.");
    return thermal_noise_floor(bandwidth, noise_figure, temperature_kelvin) + required_snr;
}

units::dB bandwidth_mismatch_loss(units::Hz jammer_bw, units::Hz receiver_bw) {
    const double bj = jammer_bw.value();
    const double br = receiver_bw.value();
    validate_positive_finite(bj, "bandwidth_mismatch_loss: jammer_bw must be finite and strictly positive.");
    validate_positive_finite(br, "bandwidth_mismatch_loss: receiver_bw must be finite and strictly positive.");

    if (bj <= br) {
        return units::dB{0.0};
    }
    return units::linear_to_dB(bj / br);
}

units::dB comms_jamming_to_signal(const CommsJammingParams& p) {
    const units::dBm rx_signal = propagation::received_power(
        p.tx_power, p.tx_gain, p.rx_gain_to_tx, p.tx_distance, p.frequency, p.tx_misc_losses);

    const units::dBm rx_jammer = propagation::received_power(
        p.jammer_power, p.jammer_gain, p.rx_gain_to_jammer, p.jammer_distance, p.frequency, p.jammer_misc_losses);

    const units::dB bw_loss = bandwidth_mismatch_loss(p.jammer_bandwidth, p.receiver_bandwidth);
    return (rx_jammer - rx_signal) - bw_loss;
}

units::dB self_screening_js(
    const SelfScreeningJammingParams& p,
    units::Meter range) {
    const double r     = range.value();
    const double pr    = p.radar_tx_power.value();
    const double pj    = p.jammer_tx_power.value();
    const double sigma = p.target_rcs.value();

    validate_positive_finite(r, "self_screening_js: range must be finite and strictly positive.");
    validate_positive_finite(pr, "self_screening_js: radar_tx_power must be finite and strictly positive.");
    validate_positive_finite(pj, "self_screening_js: jammer_tx_power must be finite and strictly positive.");
    validate_positive_finite(sigma, "self_screening_js: target_rcs must be finite and strictly positive.");
    validate_finite(p.polarization_loss.value(), "self_screening_js: polarization_loss must be finite.");

    const double gr_lin = units::dB_to_linear(p.radar_antenna_gain);
    const double gj_lin = units::dB_to_linear(p.jammer_antenna_gain);
    const double l_bw   = units::dB_to_linear(bandwidth_mismatch_loss(p.jammer_bandwidth, p.radar_bandwidth));
    const double l_pol  = units::dB_to_linear(p.polarization_loss);

    const double js_linear = (pj * gj_lin * 4.0 * propagation::PI * r * r) /
                             (pr * gr_lin * sigma * l_bw * l_pol);

    return units::linear_to_dB(js_linear);
}

units::Meter self_screening_burn_through_range(
    const SelfScreeningJammingParams& p,
    units::dB required_js_threshold) {
    const double pr    = p.radar_tx_power.value();
    const double pj    = p.jammer_tx_power.value();
    const double sigma = p.target_rcs.value();

    validate_positive_finite(pr, "self_screening_burn_through_range: radar_tx_power must be finite and strictly positive.");
    validate_positive_finite(pj, "self_screening_burn_through_range: jammer_tx_power must be finite and strictly positive.");
    validate_positive_finite(sigma, "self_screening_burn_through_range: target_rcs must be finite and strictly positive.");
    validate_finite(p.polarization_loss.value(), "self_screening_burn_through_range: polarization_loss must be finite.");

    const double js_lin = units::dB_to_linear(required_js_threshold);
    const double gr_lin = units::dB_to_linear(p.radar_antenna_gain);
    const double gj_lin = units::dB_to_linear(p.jammer_antenna_gain);
    const double l_bw   = units::dB_to_linear(bandwidth_mismatch_loss(p.jammer_bandwidth, p.radar_bandwidth));
    const double l_pol  = units::dB_to_linear(p.polarization_loss);

    const double r_squared = (js_lin * pr * gr_lin * sigma * l_bw * l_pol) /
                             (4.0 * propagation::PI * pj * gj_lin);

    return units::Meter{std::sqrt(r_squared)};
}

units::dB stand_off_js(
    const StandOffJammingParams& p,
    units::Meter target_range) {
    const double rt    = target_range.value();
    const double rj    = p.jammer_range.value();
    const double pr    = p.radar_tx_power.value();
    const double pj    = p.jammer_tx_power.value();
    const double sigma = p.target_rcs.value();

    validate_positive_finite(rt, "stand_off_js: target_range must be finite and strictly positive.");
    validate_positive_finite(rj, "stand_off_js: jammer_range must be finite and strictly positive.");
    validate_positive_finite(pr, "stand_off_js: radar_tx_power must be finite and strictly positive.");
    validate_positive_finite(pj, "stand_off_js: jammer_tx_power must be finite and strictly positive.");
    validate_positive_finite(sigma, "stand_off_js: target_rcs must be finite and strictly positive.");
    validate_finite(p.polarization_loss.value(), "stand_off_js: polarization_loss must be finite.");

    const double gr_lin  = units::dB_to_linear(p.radar_mainlobe_gain);
    const double gsl_lin = units::dB_to_linear(p.radar_sidelobe_gain);
    const double gj_lin  = units::dB_to_linear(p.jammer_antenna_gain);
    const double l_bw    = units::dB_to_linear(bandwidth_mismatch_loss(p.jammer_bandwidth, p.radar_bandwidth));
    const double l_pol   = units::dB_to_linear(p.polarization_loss);

    const double rt_sq = rt * rt;
    const double rt_4  = rt_sq * rt_sq;
    const double rj_sq = rj * rj;

    const double js_linear = (pj * gj_lin * gsl_lin * 4.0 * propagation::PI * rt_4) /
                             (pr * (gr_lin * gr_lin) * sigma * rj_sq * l_bw * l_pol);

    return units::linear_to_dB(js_linear);
}

units::Meter stand_off_burn_through_range(
    const StandOffJammingParams& p,
    units::dB required_js_threshold) {
    const double rj    = p.jammer_range.value();
    const double pr    = p.radar_tx_power.value();
    const double pj    = p.jammer_tx_power.value();
    const double sigma = p.target_rcs.value();

    validate_positive_finite(rj, "stand_off_burn_through_range: jammer_range must be finite and strictly positive.");
    validate_positive_finite(pr, "stand_off_burn_through_range: radar_tx_power must be finite and strictly positive.");
    validate_positive_finite(pj, "stand_off_burn_through_range: jammer_tx_power must be finite and strictly positive.");
    validate_positive_finite(sigma, "stand_off_burn_through_range: target_rcs must be finite and strictly positive.");
    validate_finite(p.polarization_loss.value(), "stand_off_burn_through_range: polarization_loss must be finite.");

    const double js_lin  = units::dB_to_linear(required_js_threshold);
    const double gr_lin  = units::dB_to_linear(p.radar_mainlobe_gain);
    const double gsl_lin = units::dB_to_linear(p.radar_sidelobe_gain);
    const double gj_lin  = units::dB_to_linear(p.jammer_antenna_gain);
    const double l_bw    = units::dB_to_linear(bandwidth_mismatch_loss(p.jammer_bandwidth, p.radar_bandwidth));
    const double l_pol   = units::dB_to_linear(p.polarization_loss);

    const double rj_sq = rj * rj;

    const double r_fourth = (js_lin * pr * (gr_lin * gr_lin) * sigma * rj_sq * l_bw * l_pol) /
                            (4.0 * propagation::PI * pj * gj_lin * gsl_lin);

    return units::Meter{std::sqrt(std::sqrt(r_fourth))};
}

units::dB stand_off_js(
    const StandOffJammingLogParams<units::dBm>& p,
    units::Meter target_range) {
    return stand_off_js(to_linear_soj_params(p), target_range);
}

units::dB stand_off_js(
    const StandOffJammingLogParams<units::dBW>& p,
    units::Meter target_range) {
    return stand_off_js(to_linear_soj_params(p), target_range);
}

units::Meter stand_off_burn_through_range(
    const StandOffJammingLogParams<units::dBm>& p,
    units::dB required_js_threshold) {
    return stand_off_burn_through_range(to_linear_soj_params(p), required_js_threshold);
}

units::Meter stand_off_burn_through_range(
    const StandOffJammingLogParams<units::dBW>& p,
    units::dB required_js_threshold) {
    return stand_off_burn_through_range(to_linear_soj_params(p), required_js_threshold);
}

}  // namespace ew101::ew
