#include <ew101/Units.hpp>

#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace ew101::units;
using namespace ew101::units::literals;

namespace {

// C++17 SFINAE ile iki tipin toplanabilir olup olmadığını derleme zamanında sorgular
template <typename Lhs, typename Rhs, typename = void>
struct is_addable : std::false_type {};

template <typename Lhs, typename Rhs>
struct is_addable<Lhs, Rhs, std::void_t<decltype(std::declval<Lhs>() + std::declval<Rhs>())>>
    : std::true_type {};

template <typename Lhs, typename Rhs>
inline constexpr bool is_addable_v = is_addable<Lhs, Rhs>::value;

// Derleme zamanı tip güvenliği kanıtları (bu satırlar yanlış olursa proje derlenmez)
static_assert(is_addable_v<Watt, Watt>, "Watt + Watt must be allowed");
static_assert(is_addable_v<dB, dB>, "dB + dB must be allowed");
static_assert(is_addable_v<dBm, dB>, "dBm + dB must be allowed");
static_assert(is_addable_v<dB, dBm>, "dB + dBm must be allowed");
static_assert(is_addable_v<dBW, dB>, "dBW + dB must be allowed");

static_assert(!is_addable_v<Watt, dBW>, "Watt + dBW must be forbidden");
static_assert(!is_addable_v<Watt, dBm>, "Watt + dBm must be forbidden");
static_assert(!is_addable_v<Watt, dB>, "Watt + dB must be forbidden");
static_assert(!is_addable_v<dBm, dBm>, "dBm + dBm must be forbidden (non-physical)");
static_assert(!is_addable_v<dBW, dBW>, "dBW + dBW must be forbidden (non-physical)");
static_assert(!is_addable_v<dBW, dBm>, "dBW + dBm must be forbidden");
static_assert(!is_addable_v<Meter, Hz>, "Meter + Hz must be forbidden");
static_assert(!is_addable_v<Meter, SquareMeter>, "Meter + SquareMeter must be forbidden");

static_assert(std::is_same_v<decltype(std::declval<dBm>() - std::declval<dBm>()), dB>,
              "dBm - dBm must yield dB");
static_assert(std::is_same_v<decltype(std::declval<dBW>() - std::declval<dBW>()), dB>,
              "dBW - dBW must yield dB");
static_assert(std::is_same_v<decltype(std::declval<Meter>() * std::declval<Meter>()), SquareMeter>,
              "Meter * Meter must yield SquareMeter");

}  // namespace

TEST(UnitsPowerConversions, ExactDecadeAndReferenceValues) {
    constexpr double kTol = 1e-12;

    EXPECT_NEAR(to_dBW(1_W).value(), 0.0, kTol);
    EXPECT_NEAR(to_dBm(1_W).value(), 30.0, kTol);

    EXPECT_NEAR(to_dBW(1_mW).value(), -30.0, kTol);
    EXPECT_NEAR(to_dBm(1_mW).value(), 0.0, kTol);

    EXPECT_NEAR(to_dBW(100_kW).value(), 50.0, kTol);
    EXPECT_NEAR(to_dBm(100_kW).value(), 80.0, kTol);

    // 1 pW = 1e-12 W -> -120 dBW / -90 dBm (tipik alıcı eşiği)
    EXPECT_NEAR(to_dBW(Watt{1e-12}).value(), -120.0, kTol);
    EXPECT_NEAR(to_dBm(Watt{1e-12}).value(), -90.0, kTol);

    // 2 W -> ~3.010299956640 dBW (NumPy referans)
    EXPECT_NEAR(to_dBW(2_W).value(), 3.010299956639812, kTol);
    EXPECT_NEAR(to_dBm(2_W).value(), 33.010299956639812, kTol);
}

TEST(UnitsPowerConversions, RoundTripAccuracy) {
    constexpr double kRelTol = 1e-12;

    const Watt p_in{42.75};
    const Watt p_from_dbw = to_watt(to_dBW(p_in));
    const Watt p_from_dbm = to_watt(to_dBm(p_in));

    EXPECT_NEAR(p_from_dbw.value(), p_in.value(), p_in.value() * kRelTol);
    EXPECT_NEAR(p_from_dbm.value(), p_in.value(), p_in.value() * kRelTol);
}

TEST(UnitsDecibelArithmetic, LinkBudgetSemantics) {
    constexpr double kTol = 1e-12;

    const dBm tx_power = 40.0_dBm;
    const dB tx_gain   = 15.5_dB;
    const dB fspl      = 120.5_dB;
    const dBm rx_power = tx_power + tx_gain - fspl;

    EXPECT_NEAR(rx_power.value(), -65.0, kTol);

    const dBm noise_floor = -95.0_dBm;
    const dB snr          = rx_power - noise_floor;
    EXPECT_NEAR(snr.value(), 30.0, kTol);

    // 30 dB = 1000x doğrusal oran
    EXPECT_NEAR(dB_to_linear(snr), 1000.0, 1e-9);
    EXPECT_NEAR(linear_to_dB(2.0).value(), 3.010299956639812, kTol);
}

TEST(UnitsLiterals, ScalingAndDimensions) {
    EXPECT_DOUBLE_EQ((10_km).value(), 10000.0);
    EXPECT_DOUBLE_EQ((9.4_GHz).value(), 9.4e9);
    EXPECT_DOUBLE_EQ((25_MHz).value(), 25.0e6);
    EXPECT_DOUBLE_EQ((5_m * 4_m).value(), 20.0);
    EXPECT_DOUBLE_EQ((10_m / 2_m), 5.0);
}

TEST(UnitsEdgeCases, InvalidInputsThrowExceptions) {
    const double kNan = std::numeric_limits<double>::quiet_NaN();
    const double kInf = std::numeric_limits<double>::infinity();

    // Sıfır, negatif ve NaN/Inf güçler logaritmaya giremez
    EXPECT_THROW(static_cast<void>(to_dBW(Watt{0.0})), std::domain_error);
    EXPECT_THROW(static_cast<void>(to_dBW(Watt{-1.0})), std::domain_error);
    EXPECT_THROW(static_cast<void>(to_dBm(Watt{0.0})), std::domain_error);
    EXPECT_THROW(static_cast<void>(to_dBW(Watt{kNan})), std::domain_error);
    EXPECT_THROW(static_cast<void>(to_dBW(Watt{kInf})), std::domain_error);

    // Lineer oran pozitif ve sonlu olmalıdır
    EXPECT_THROW(static_cast<void>(linear_to_dB(0.0)), std::domain_error);
    EXPECT_THROW(static_cast<void>(linear_to_dB(-5.0)), std::domain_error);
    EXPECT_THROW(static_cast<void>(linear_to_dB(kNan)), std::domain_error);

    // Aşırı büyük dBW değeri IEEE-754 double taşmasına yol açar (> ~3082 dBW)
    EXPECT_THROW(static_cast<void>(to_watt(dBW{4000.0})), std::overflow_error);
    EXPECT_THROW(static_cast<void>(dB_to_linear(dB{4000.0})), std::overflow_error);
    EXPECT_THROW(static_cast<void>(to_watt(dBW{kNan})), std::domain_error);

    // Sıfıra bölme koruması
    EXPECT_THROW(static_cast<void>(10_W / 0.0), std::domain_error);
    EXPECT_THROW(static_cast<void>(10_W / 0_W), std::domain_error);
    EXPECT_THROW(static_cast<void>(10_dB / 0.0), std::domain_error);
}
