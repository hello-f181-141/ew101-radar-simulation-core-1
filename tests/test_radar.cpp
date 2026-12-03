#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>
#include "ew101/Radar.hpp"

using namespace ew101::units;
using namespace ew101::units::literals;
using namespace ew101::radar;

namespace {

MonostaticRadarParams make_reference_xband_radar() {
    MonostaticRadarParams p{};
    p.peak_tx_power      = 250.0_kW;
    p.antenna_gain       = 36.0_dB;
    p.carrier_frequency  = 10.0_GHz;
    p.receiver_bandwidth = 1.0_MHz;
    p.noise_figure       = 4.0_dB;
    p.system_losses      = 6.0_dB;
    return p;
}

}  // namespace

TEST(RadarRangeEquation, RoundTripRangeAndSNRConsistency) {
    const auto radar = make_reference_xband_radar();
    const SquareMeter target_rcs = 5.0_m2;
    const dB required_snr = 13.0_dB;

    // Maksimum menzili hesapla, ardindan o menzildeki SNR'yi geri olc
    const Meter r_max = max_detection_range(radar, target_rcs, required_snr);
    EXPECT_GT(r_max.value(), 50000.0);

    const dB snr_at_rmax = single_pulse_snr(radar, target_rcs, r_max);
    EXPECT_NEAR(snr_at_rmax.value(), required_snr.value(), 1e-9);

    // O menzildeki minimum algilanabilir RCS, hedef RCS ile eslesmeli
    const SquareMeter sigma_min = min_detectable_rcs(radar, r_max, required_snr);
    EXPECT_NEAR(sigma_min.value(), target_rcs.value(), 1e-9);
}

TEST(RadarRangeEquation, FourthPowerRangeLaw) {
    const auto radar = make_reference_xband_radar();
    const dB snr_50km  = single_pulse_snr(radar, 2.0_m2, 50.0_km);
    const dB snr_100km = single_pulse_snr(radar, 2.0_m2, 100.0_km);

    // Menzil 2 katina ciktiginda SNR tam 10 * log10(16) = 12.0411998 dB dusmeli
    const double expected_drop = 10.0 * std::log10(16.0);
    EXPECT_NEAR((snr_50km - snr_100km).value(), expected_drop, 1e-9);
}

TEST(RadarRangeEquation, RCSScalingLaw) {
    const auto radar = make_reference_xband_radar();
    const dB snr_1m2  = single_pulse_snr(radar, 1.0_m2, 80.0_km);
    const dB snr_10m2 = single_pulse_snr(radar, 10.0_m2, 80.0_km);

    // RCS 10 katina ciktiginda SNR tam 10 dB artmali
    EXPECT_NEAR((snr_10m2 - snr_1m2).value(), 10.0, 1e-9);
}

TEST(RadarEdgeCases, InvalidInputsThrow) {
    auto radar = make_reference_xband_radar();
    EXPECT_THROW((void)echo_power(radar, 0.0_m2, 50.0_km), std::domain_error);
    EXPECT_THROW((void)echo_power(radar, 5.0_m2, 0.0_m), std::domain_error);
    EXPECT_THROW((void)max_detection_range(radar, -1.0_m2, 13.0_dB), std::domain_error);

    radar.peak_tx_power = 0.0_W;
    EXPECT_THROW((void)single_pulse_snr(radar, 5.0_m2, 50.0_km), std::domain_error);
}
