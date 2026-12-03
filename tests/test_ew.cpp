#include <gtest/gtest.h>
#include <stdexcept>
#include "ew101/ElectronicWarfare.hpp"

using namespace ew101::units;
using namespace ew101::units::literals;
using namespace ew101::ew;

TEST(EWThermalNoise, StandardRoomTemperatureFloor) {
    // B = 1 MHz, NF = 0 dB, T = 290 K -> 10*log10(1.380649e-23 * 290 * 1e6 * 1000) = -113.975188 dBm
    const dBm floor_1mhz = thermal_noise_floor(1.0_MHz, 0.0_dB);
    EXPECT_NEAR(floor_1mhz.value(), -113.975188, 1e-5);

    // NF = 6 dB eklendiginde gürültü tabani tam 6 dB yukselir
    const dBm floor_nf6 = thermal_noise_floor(1.0_MHz, 6.0_dB);
    EXPECT_NEAR((floor_nf6 - floor_1mhz).value(), 6.0, 1e-9);

    // Duyarlilik = Gurultu tabani + gerekli SNR (12 dB)
    const dBm sens = receiver_sensitivity(1.0_MHz, 6.0_dB, 12.0_dB);
    EXPECT_NEAR(sens.value(), -95.975188, 1e-5);
}

TEST(EWCommsJamming, LinkGeometryAndBandwidthLoss) {
    CommsJammingParams params{};
    params.tx_power           = 40.0_dBm;   // 10 W dost verici
    params.tx_gain            = 10.0_dB;
    params.rx_gain_to_tx      = 6.0_dB;
    params.tx_distance        = 20.0_km;

    params.jammer_power       = 50.0_dBm;   // 100 W karistirici (+10 dB guc avantaji)
    params.jammer_gain        = 10.0_dB;
    params.rx_gain_to_jammer  = 6.0_dB;
    params.jammer_distance    = 20.0_km;    // Esit mesafe

    params.frequency          = 300.0_MHz;
    params.receiver_bandwidth = 25.0_kHz;
    params.jammer_bandwidth   = 250.0_kHz;  // 10 kat genis baraj karistirma -> -10 dB bant kaybi

    // Guc avantaji (+10 dB) ve bant genisligi kaybi (-10 dB) birbirini goturur -> J/S = 0 dB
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

    // 100 km menzildeki J/S degerini hesapla
    const dB js_at_100km = self_screening_js(p, 100.0_km);
    EXPECT_GT(js_at_100km.value(), 0.0);

    // Hesaplanan bu J/S degeri esik olarak verildiginde burn-through menzili tam 100 km donmeli
    const Meter bt_range = self_screening_burn_through_range(p, js_at_100km);
    EXPECT_NEAR(bt_range.value(), 100000.0, 1e-6);

    // Menzil yariya dustugunde (50 km) R^2 kurali geregi J/S tam 6.0206 dB dusmeli
    const dB js_at_50km = self_screening_js(p, 50.0_km);
    EXPECT_NEAR((js_at_100km - js_at_50km).value(), 20.0 * std::log10(2.0), 1e-9);
}

TEST(EWEdgeCases, InvalidInputsThrow) {
    EXPECT_THROW((void)thermal_noise_floor(0.0_Hz, 3.0_dB), std::domain_error);
    EXPECT_THROW((void)thermal_noise_floor(1.0_MHz, 3.0_dB, -10.0), std::domain_error);
    EXPECT_THROW((void)bandwidth_mismatch_loss(0.0_Hz, 1.0_MHz), std::domain_error);
}
