#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>
#include "ew101/Propagation.hpp"

using namespace ew101::units;
using namespace ew101::units::literals;
using namespace ew101::propagation;

TEST(PropagationWavelength, StandardFrequencies) {
    // 1 GHz -> ~0.299792458 m
    const Meter lambda_1ghz = wavelength(1.0_GHz);
    EXPECT_NEAR(lambda_1ghz.value(), 0.299792458, 1e-9);

    // 10 GHz (X-band) -> ~0.0299792458 m
    const Meter lambda_10ghz = wavelength(10.0_GHz);
    EXPECT_NEAR(lambda_10ghz.value(), 0.0299792458, 1e-10);
}

TEST(PropagationFSPL, EW101ReferencePoint) {
    // EW 101 referans noktasi: d = 1 km, f = 1 MHz -> 32.4478 dB
    const dB loss = free_space_path_loss(1.0_km, 1.0_MHz);
    EXPECT_NEAR(loss.value(), 32.44778322, 1e-6);

    // Dogrusal ve logaritmik tutarlilik kontrolu
    const double linear_loss = free_space_path_loss_linear(1.0_km, 1.0_MHz);
    EXPECT_NEAR(linear_to_dB(linear_loss).value(), loss.value(), 1e-9);
}

TEST(PropagationFSPL, DoublingLaws) {
    const dB base_loss = free_space_path_loss(10.0_km, 3.0_GHz);
    const dB double_dist = free_space_path_loss(20.0_km, 3.0_GHz);
    const dB double_freq = free_space_path_loss(10.0_km, 6.0_GHz);

    const double expected_delta = 20.0 * std::log10(2.0);  // ~6.0205999 dB
    EXPECT_NEAR((double_dist - base_loss).value(), expected_delta, 1e-9);
    EXPECT_NEAR((double_freq - base_loss).value(), expected_delta, 1e-9);
}

TEST(PropagationLinkBudget, OneWayReceivedPower) {
    // Ornek Senaryo: P_T = 40 dBm (10 W), G_T = 15 dB, G_R = 10 dB, d = 50 km, f = 10 GHz, L_misc = 3 dB
    // L_FS(50 km, 10 GHz) = 20*log10(50000) + 20*log10(1e10) - 147.55221677 = 93.9794 + 200 - 147.5522 = 146.4272 dB
    // P_R = 40 + 15 + 10 - 146.4272 - 3 = -84.4272 dBm
    const dBm rx_dbm = received_power(40.0_dBm, 15.0_dB, 10.0_dB, 50.0_km, 10.0_GHz, 3.0_dB);
    EXPECT_NEAR(rx_dbm.value(), -84.42718367, 1e-5);

    // dBW asiri yuklemesi tutarliligi
    const dBW rx_dbw = received_power(to_dBW(40.0_dBm), 15.0_dB, 10.0_dB, 50.0_km, 10.0_GHz, 3.0_dB);
    EXPECT_NEAR(to_dBm(rx_dbw).value(), rx_dbm.value(), 1e-9);
}

TEST(PropagationEdgeCases, InvalidInputsThrow) {
    EXPECT_THROW((void)wavelength(0.0_Hz), std::domain_error);
    EXPECT_THROW((void)wavelength(-100.0_MHz), std::domain_error);
    EXPECT_THROW((void)free_space_path_loss(0.0_m, 1.0_GHz), std::domain_error);
    EXPECT_THROW((void)free_space_path_loss(-5.0_km, 1.0_GHz), std::domain_error);
    EXPECT_THROW((void)free_space_path_loss(1.0_km, 0.0_Hz), std::domain_error);
    EXPECT_THROW((void)free_space_path_loss_linear(1.0_km, -1.0_GHz), std::domain_error);
}
