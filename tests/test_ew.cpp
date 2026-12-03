#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>
#include "ew101/ElectronicWarfare.hpp"

using namespace ew101::units;
using namespace ew101::units::literals;
using namespace ew101::ew;

TEST(EWThermalNoise, StandardRoomTemperatureFloor) {
    const dBm floor_1mhz = thermal_noise_floor(1.0_MHz, 0.0_dB);
    EXPECT_NEAR(floor_1mhz.value(), -113.975188, 1e-5);

    const dBm floor_nf6 = thermal_noise_floor(1.0_MHz, 6.0_dB);
    EXPECT_NEAR((floor_nf6 - floor_1mhz).value(), 6.0, 1e-9);

    const dBm sens = receiver_sensitivity(1.0_MHz, 6.0_dB, 12.0_dB);
    EXPECT_NEAR(sens.value(), -95.975188, 1e-5);
}

TEST(EWCommsJamming, LinkGeometryAndBandwidthLoss) {
    CommsJammingParams params{};
    params.tx_power           = 40.0_dBm;
    params.tx_gain            = 10.0_dB;
    params.rx_gain_to_tx      = 6.0_dB;
    params.tx_distance        = 20.0_km;

    params.jammer_power       = 50.0_dBm;
    params.jammer_gain        = 10.0_dB;
    params.rx_gain_to_jammer  = 6.0_dB;
    params.jammer_distance    = 20.0_km;

    params.frequency          = 300.0_MHz;
    params.receiver_bandwidth = 25.0_kHz;
    params.jammer_bandwidth   = 250.0_kHz;

    const dB js = comms_jamming_to_signal(params);
    EXPECT_NEAR(js.value(), 0.0, 1e-9);
}

TEST(EWSelfScreening, JSAndBurnThroughConsistency) {
    SelfScreeningJammingParams p{};
    p.radar_tx_power      = 100.0_kW;
    p.radar_antenna_gain  = 35.0_dB;
    p.target_rcs          = 5.0_m2;
    p.radar_bandwidth     = 2.0_MHz;

    p.jammer_tx_power     = 500.0_W;
    p.jammer_antenna_gain = 10.0_dB;
    p.jammer_bandwidth    = 20.0_MHz;
    p.polarization_loss   = 3.0_dB;

    const dB js_at_100km = self_screening_js(p, 100.0_km);
    EXPECT_GT(js_at_100km.value(), 0.0);

    const Meter bt_range = self_screening_burn_through_range(p, js_at_100km);
    EXPECT_NEAR(bt_range.value(), 100000.0, 1e-6);

    const dB js_at_50km = self_screening_js(p, 50.0_km);
    EXPECT_NEAR((js_at_100km - js_at_50km).value(), 20.0 * std::log10(2.0), 1e-9);
}

TEST(EWStandOffJamming, ScalingLawsAndBurnThroughRoundTrip) {
    StandOffJammingParams soj{};
    soj.radar_tx_power      = 250.0_kW;
    soj.radar_mainlobe_gain = 36.0_dB;
    soj.radar_sidelobe_gain = -4.0_dB;  // 40 dB sidelobe suppression
    soj.target_rcs          = 5.0_m2;
    soj.radar_bandwidth     = 1.0_MHz;

    soj.jammer_tx_power     = 2.0_kW;
    soj.jammer_antenna_gain = 18.0_dB;
    soj.jammer_range        = 150.0_km;
    soj.jammer_bandwidth    = 10.0_MHz;
    soj.polarization_loss   = 3.0_dB;

    // 1. Gidis-donus Burn-Through menzil tutarliligi
    const dB js_at_80km = stand_off_js(soj, 80.0_km);
    const Meter r_bt    = stand_off_burn_through_range(soj, js_at_80km);
    EXPECT_NEAR(r_bt.value(), 80000.0, 1e-6);

    // 2. Hedef menzili R_T 2 katina ciktiginda R_T^4 kurali geregi J/S tam 12.0412 dB artmali
    const dB js_at_40km = stand_off_js(soj, 40.0_km);
    EXPECT_NEAR((js_at_80km - js_at_40km).value(), 10.0 * std::log10(16.0), 1e-9);

    // 3. SOJ menzili R_J yariya dustugunde (75 km) 1/R_J^2 kurali geregi J/S tam 6.0206 dB artmali
    auto closer_jammer = soj;
    closer_jammer.jammer_range = 75.0_km;
    const dB js_closer = stand_off_js(closer_jammer, 80.0_km);
    EXPECT_NEAR((js_closer - js_at_80km).value(), 20.0 * std::log10(2.0), 1e-9);
}

TEST(EWStandOffJamming, LogarithmicOverloadsMatchLinear) {
    StandOffJammingParams lin{};
    lin.radar_tx_power      = 100.0_kW;
    lin.radar_mainlobe_gain = 35.0_dB;
    lin.radar_sidelobe_gain = 0.0_dB;
    lin.target_rcs          = 2.0_m2;
    lin.radar_bandwidth     = 2.0_MHz;
    lin.jammer_tx_power     = 1.0_kW;
    lin.jammer_antenna_gain = 15.0_dB;
    lin.jammer_range        = 120.0_km;
    lin.jammer_bandwidth    = 20.0_MHz;
    lin.polarization_loss   = 3.0_dB;

    StandOffJammingLogParams<dBm> dbm_params{
        to_dBm(lin.radar_tx_power), lin.radar_mainlobe_gain, lin.radar_sidelobe_gain,
        lin.target_rcs, lin.radar_bandwidth,
        to_dBm(lin.jammer_tx_power), lin.jammer_antenna_gain, lin.jammer_range,
        lin.jammer_bandwidth, lin.polarization_loss
    };

    StandOffJammingLogParams<dBW> dbw_params{
        to_dBW(lin.radar_tx_power), lin.radar_mainlobe_gain, lin.radar_sidelobe_gain,
        lin.target_rcs, lin.radar_bandwidth,
        to_dBW(lin.jammer_tx_power), lin.jammer_antenna_gain, lin.jammer_range,
        lin.jammer_bandwidth, lin.polarization_loss
    };

    const dB expected_js = stand_off_js(lin, 60.0_km);
    EXPECT_NEAR(stand_off_js(dbm_params, 60.0_km).value(), expected_js.value(), 1e-9);
    EXPECT_NEAR(stand_off_js(dbw_params, 60.0_km).value(), expected_js.value(), 1e-9);

    const Meter expected_bt = stand_off_burn_through_range(lin, 0.0_dB);
    EXPECT_NEAR(stand_off_burn_through_range(dbm_params, 0.0_dB).value(), expected_bt.value(), 1e-6);
    EXPECT_NEAR(stand_off_burn_through_range(dbw_params, 0.0_dB).value(), expected_bt.value(), 1e-6);
}

TEST(EWEdgeCases, InvalidInputsThrow) {
    EXPECT_THROW((void)thermal_noise_floor(0.0_Hz, 3.0_dB), std::domain_error);
    EXPECT_THROW((void)thermal_noise_floor(1.0_MHz, 3.0_dB, -10.0), std::domain_error);
    EXPECT_THROW((void)bandwidth_mismatch_loss(0.0_Hz, 1.0_MHz), std::domain_error);

    StandOffJammingParams bad{};
    bad.radar_tx_power      = 100.0_kW;
    bad.radar_mainlobe_gain = 35.0_dB;
    bad.radar_sidelobe_gain = 0.0_dB;
    bad.target_rcs          = 5.0_m2;
    bad.radar_bandwidth     = 1.0_MHz;
    bad.jammer_tx_power     = 1.0_kW;
    bad.jammer_antenna_gain = 15.0_dB;
    bad.jammer_range        = 0.0_m;
    bad.jammer_bandwidth    = 10.0_MHz;

    EXPECT_THROW((void)stand_off_js(bad, 50.0_km), std::domain_error);
    EXPECT_THROW((void)stand_off_burn_through_range(bad, 0.0_dB), std::domain_error);

    bad.jammer_range = 100.0_km;
    EXPECT_THROW((void)stand_off_js(bad, 0.0_m), std::domain_error);
    bad.target_rcs = 0.0_m2;
    EXPECT_THROW((void)stand_off_js(bad, 50.0_km), std::domain_error);
}
