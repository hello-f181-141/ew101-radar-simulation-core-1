#ifndef EW101_UNITS_HPP
#define EW101_UNITS_HPP

#include <cmath>
#include <stdexcept>
#include <type_traits>

namespace ew101::units {

// ============================================================================
// 1. Lineer Fiziksel Büyüklük Şablonu (Watt, Meter, Hz, SquareMeter)
// ============================================================================
template <typename Tag>
class LinearQuantity {
public:
    using tag_type = Tag;

    constexpr LinearQuantity() noexcept = default;
    constexpr explicit LinearQuantity(double val) noexcept : value_(val) {}

    [[nodiscard]] constexpr double value() const noexcept { return value_; }

    [[nodiscard]] constexpr LinearQuantity operator+(LinearQuantity rhs) const noexcept {
        return LinearQuantity{value_ + rhs.value_};
    }

    [[nodiscard]] constexpr LinearQuantity operator-(LinearQuantity rhs) const noexcept {
        return LinearQuantity{value_ - rhs.value_};
    }

    [[nodiscard]] constexpr LinearQuantity operator-() const noexcept {
        return LinearQuantity{-value_};
    }

    [[nodiscard]] constexpr LinearQuantity operator*(double scalar) const noexcept {
        return LinearQuantity{value_ * scalar};
    }

    [[nodiscard]] constexpr LinearQuantity operator/(double scalar) const {
        if (scalar == 0.0) {
            throw std::domain_error("LinearQuantity: division by zero scalar.");
        }
        return LinearQuantity{value_ / scalar};
    }

    // Aynı birimdeki iki lineer büyüklüğün oranı boyutsuzdur (double)
    [[nodiscard]] constexpr double operator/(LinearQuantity rhs) const {
        if (rhs.value_ == 0.0) {
            throw std::domain_error("LinearQuantity: ratio division by zero.");
        }
        return value_ / rhs.value_;
    }

    constexpr LinearQuantity& operator+=(LinearQuantity rhs) noexcept {
        value_ += rhs.value_;
        return *this;
    }

    constexpr LinearQuantity& operator-=(LinearQuantity rhs) noexcept {
        value_ -= rhs.value_;
        return *this;
    }

    [[nodiscard]] constexpr bool operator==(LinearQuantity rhs) const noexcept { return value_ == rhs.value_; }
    [[nodiscard]] constexpr bool operator!=(LinearQuantity rhs) const noexcept { return value_ != rhs.value_; }
    [[nodiscard]] constexpr bool operator<(LinearQuantity rhs) const noexcept { return value_ < rhs.value_; }
    [[nodiscard]] constexpr bool operator<=(LinearQuantity rhs) const noexcept { return value_ <= rhs.value_; }
    [[nodiscard]] constexpr bool operator>(LinearQuantity rhs) const noexcept { return value_ > rhs.value_; }
    [[nodiscard]] constexpr bool operator>=(LinearQuantity rhs) const noexcept { return value_ >= rhs.value_; }

private:
    double value_{0.0};
};

template <typename Tag>
[[nodiscard]] constexpr LinearQuantity<Tag> operator*(double scalar, LinearQuantity<Tag> q) noexcept {
    return q * scalar;
}

// Tip ayrıştırma etiketleri (derleme zamanında bellek kaplamaz)
struct WattTag {};
struct MeterTag {};
struct HzTag {};
struct SquareMeterTag {};

using Watt        = LinearQuantity<WattTag>;
using Meter       = LinearQuantity<MeterTag>;
using Hz          = LinearQuantity<HzTag>;
using SquareMeter = LinearQuantity<SquareMeterTag>;

// Boyutsal tutarlılık: Meter * Meter -> SquareMeter
[[nodiscard]] constexpr SquareMeter operator*(Meter lhs, Meter rhs) noexcept {
    return SquareMeter{lhs.value() * rhs.value()};
}

// ============================================================================
// 2. Bağıl Logaritmik Büyüklük (dB: Kazanç, Kayıp, SNR, J/S)
// ============================================================================
class dB {
public:
    constexpr dB() noexcept = default;
    constexpr explicit dB(double val) noexcept : value_(val) {}

    [[nodiscard]] constexpr double value() const noexcept { return value_; }

    [[nodiscard]] constexpr dB operator+(dB rhs) const noexcept { return dB{value_ + rhs.value_}; }
    [[nodiscard]] constexpr dB operator-(dB rhs) const noexcept { return dB{value_ - rhs.value_}; }
    [[nodiscard]] constexpr dB operator-() const noexcept { return dB{-value_}; }
    [[nodiscard]] constexpr dB operator*(double scalar) const noexcept { return dB{value_ * scalar}; }
    [[nodiscard]] constexpr dB operator/(double scalar) const {
        if (scalar == 0.0) {
            throw std::domain_error("dB: division by zero scalar.");
        }
        return dB{value_ / scalar};
    }

    constexpr dB& operator+=(dB rhs) noexcept {
        value_ += rhs.value_;
        return *this;
    }

    constexpr dB& operator-=(dB rhs) noexcept {
        value_ -= rhs.value_;
        return *this;
    }

    [[nodiscard]] constexpr bool operator==(dB rhs) const noexcept { return value_ == rhs.value_; }
    [[nodiscard]] constexpr bool operator!=(dB rhs) const noexcept { return value_ != rhs.value_; }
    [[nodiscard]] constexpr bool operator<(dB rhs) const noexcept { return value_ < rhs.value_; }
    [[nodiscard]] constexpr bool operator<=(dB rhs) const noexcept { return value_ <= rhs.value_; }
    [[nodiscard]] constexpr bool operator>(dB rhs) const noexcept { return value_ > rhs.value_; }
    [[nodiscard]] constexpr bool operator>=(dB rhs) const noexcept { return value_ >= rhs.value_; }

private:
    double value_{0.0};
};

[[nodiscard]] constexpr dB operator*(double scalar, dB q) noexcept {
    return q * scalar;
}

// ============================================================================
// 3. Mutlak Logaritmik Güç Büyüklüğü Şablonu (dBW, dBm)
// ============================================================================
template <typename Tag>
class AbsoluteLogQuantity {
public:
    using tag_type = Tag;

    constexpr AbsoluteLogQuantity() noexcept = default;
    constexpr explicit AbsoluteLogQuantity(double val) noexcept : value_(val) {}

    [[nodiscard]] constexpr double value() const noexcept { return value_; }

    // Mutlak iki dB gücünün doğrudan toplanması fiziksel olarak yanlıştır (derleme hatası)
    AbsoluteLogQuantity operator+(AbsoluteLogQuantity) const = delete;

    // Mutlak güç + bağıl kazanç/kayıp -> Mutlak güç
    [[nodiscard]] constexpr AbsoluteLogQuantity operator+(dB delta) const noexcept {
        return AbsoluteLogQuantity{value_ + delta.value()};
    }

    [[nodiscard]] constexpr AbsoluteLogQuantity operator-(dB delta) const noexcept {
        return AbsoluteLogQuantity{value_ - delta.value()};
    }

    // İki mutlak gücün farkı bağıl orandır (dB) -> örn. J[dBm] - S[dBm] = J/S[dB]
    [[nodiscard]] constexpr dB operator-(AbsoluteLogQuantity rhs) const noexcept {
        return dB{value_ - rhs.value_};
    }

    constexpr AbsoluteLogQuantity& operator+=(dB delta) noexcept {
        value_ += delta.value_;
        return *this;
    }

    constexpr AbsoluteLogQuantity& operator-=(dB delta) noexcept {
        value_ -= delta.value_;
        return *this;
    }
    // C++'ta -95.0_dBm ifadesi -(95.0_dBm) olarak ayrıştırılır.
    // Negatif alıcı gücü ve gürültü tabanı sabitleri için tekli operatörler tanımlanır.
    [[nodiscard]] constexpr AbsoluteLogQuantity operator+() const noexcept {
        return *this;
    }

    [[nodiscard]] constexpr AbsoluteLogQuantity operator-() const noexcept {
        return AbsoluteLogQuantity{ -value_ };
    }

    [[nodiscard]] constexpr bool operator==(AbsoluteLogQuantity rhs) const noexcept { return value_ == rhs.value_; }
    [[nodiscard]] constexpr bool operator!=(AbsoluteLogQuantity rhs) const noexcept { return value_ != rhs.value_; }
    [[nodiscard]] constexpr bool operator<(AbsoluteLogQuantity rhs) const noexcept { return value_ < rhs.value_; }
    [[nodiscard]] constexpr bool operator<=(AbsoluteLogQuantity rhs) const noexcept { return value_ <= rhs.value_; }
    [[nodiscard]] constexpr bool operator>(AbsoluteLogQuantity rhs) const noexcept { return value_ > rhs.value_; }
    [[nodiscard]] constexpr bool operator>=(AbsoluteLogQuantity rhs) const noexcept { return value_ >= rhs.value_; }

private:
    double value_{0.0};
};

// Değişme özelliği: gain_dB + power_dBm -> power_dBm
template <typename Tag>
[[nodiscard]] constexpr AbsoluteLogQuantity<Tag> operator+(dB delta, AbsoluteLogQuantity<Tag> power) noexcept {
    return power + delta;
}

struct dBWTag {};
struct dBmTag {};

using dBW = AbsoluteLogQuantity<dBWTag>;
using dBm = AbsoluteLogQuantity<dBmTag>;

// Sıfır bellek yükü garantisi (compile-time)
static_assert(sizeof(Watt) == sizeof(double), "Watt must have zero memory overhead.");
static_assert(sizeof(dBW) == sizeof(double), "dBW must have zero memory overhead.");
static_assert(sizeof(dBm) == sizeof(double), "dBm must have zero memory overhead.");
static_assert(sizeof(dB) == sizeof(double), "dB must have zero memory overhead.");
static_assert(sizeof(Meter) == sizeof(double), "Meter must have zero memory overhead.");
static_assert(sizeof(Hz) == sizeof(double), "Hz must have zero memory overhead.");
static_assert(sizeof(SquareMeter) == sizeof(double), "SquareMeter must have zero memory overhead.");

// ============================================================================
// 4. Birim Dönüşüm Fonksiyonları (Sınır Kontrollü)
// ============================================================================

// dBW <-> dBm: 1 W = 1000 mW -> 0 dBW = +30 dBm
[[nodiscard]] constexpr dBm to_dBm(dBW power) noexcept {
    return dBm{power.value() + 30.0};
}

[[nodiscard]] constexpr dBW to_dBW(dBm power) noexcept {
    return dBW{power.value() - 30.0};
}

// Watt -> dBW: P_dBW = 10 * log10(P_W)
[[nodiscard]] inline dBW to_dBW(Watt power) {
    const double val = power.value();
    if (!std::isfinite(val) || val <= 0.0) {
        throw std::domain_error("to_dBW(Watt): power must be finite and strictly positive.");
    }
    return dBW{10.0 * std::log10(val)};
}

// Watt -> dBm: P_dBm = 10 * log10(P_W) + 30
[[nodiscard]] inline dBm to_dBm(Watt power) {
    return to_dBm(to_dBW(power));
}

// dBW -> Watt: P_W = 10^(P_dBW / 10)
[[nodiscard]] inline Watt to_watt(dBW power) {
    const double val = power.value();
    if (!std::isfinite(val)) {
        throw std::domain_error("to_watt(dBW): input must be finite.");
    }
    const double result = std::pow(10.0, val / 10.0);
    if (!std::isfinite(result)) {
        throw std::overflow_error("to_watt(dBW): result overflows IEEE-754 double.");
    }
    return Watt{result};
}

// dBm -> Watt: P_W = 10^((P_dBm - 30) / 10)
[[nodiscard]] inline Watt to_watt(dBm power) {
    return to_watt(to_dBW(power));
}

// Lineer güç oranı -> dB: G_dB = 10 * log10(ratio)
[[nodiscard]] inline dB linear_to_dB(double ratio) {
    if (!std::isfinite(ratio) || ratio <= 0.0) {
        throw std::domain_error("linear_to_dB: ratio must be finite and strictly positive.");
    }
    return dB{10.0 * std::log10(ratio)};
}

// dB -> Lineer güç oranı: ratio = 10^(G_dB / 10)
[[nodiscard]] inline double dB_to_linear(dB gain) {
    const double val = gain.value();
    if (!std::isfinite(val)) {
        throw std::domain_error("dB_to_linear: input must be finite.");
    }
    const double result = std::pow(10.0, val / 10.0);
    if (!std::isfinite(result)) {
        throw std::overflow_error("dB_to_linear: result overflows IEEE-754 double.");
    }
    return result;
}

// ============================================================================
// 5. Kullanıcı Tanımlı Birim Sabitleri (User-Defined Literals)
// ============================================================================
namespace literals {

[[nodiscard]] constexpr Watt operator""_W(long double v) noexcept { return Watt{static_cast<double>(v)}; }
[[nodiscard]] constexpr Watt operator""_W(unsigned long long v) noexcept { return Watt{static_cast<double>(v)}; }
[[nodiscard]] constexpr Watt operator""_mW(long double v) noexcept { return Watt{static_cast<double>(v) * 1e-3}; }
[[nodiscard]] constexpr Watt operator""_mW(unsigned long long v) noexcept { return Watt{static_cast<double>(v) * 1e-3}; }
[[nodiscard]] constexpr Watt operator""_kW(long double v) noexcept { return Watt{static_cast<double>(v) * 1e3}; }
[[nodiscard]] constexpr Watt operator""_kW(unsigned long long v) noexcept { return Watt{static_cast<double>(v) * 1e3}; }

[[nodiscard]] constexpr dBW operator""_dBW(long double v) noexcept { return dBW{static_cast<double>(v)}; }
[[nodiscard]] constexpr dBW operator""_dBW(unsigned long long v) noexcept { return dBW{static_cast<double>(v)}; }
[[nodiscard]] constexpr dBm operator""_dBm(long double v) noexcept { return dBm{static_cast<double>(v)}; }
[[nodiscard]] constexpr dBm operator""_dBm(unsigned long long v) noexcept { return dBm{static_cast<double>(v)}; }
[[nodiscard]] constexpr dB  operator""_dB(long double v) noexcept { return dB{static_cast<double>(v)}; }
[[nodiscard]] constexpr dB  operator""_dB(unsigned long long v) noexcept { return dB{static_cast<double>(v)}; }

[[nodiscard]] constexpr Meter operator""_m(long double v) noexcept { return Meter{static_cast<double>(v)}; }
[[nodiscard]] constexpr Meter operator""_m(unsigned long long v) noexcept { return Meter{static_cast<double>(v)}; }
[[nodiscard]] constexpr Meter operator""_km(long double v) noexcept { return Meter{static_cast<double>(v) * 1e3}; }
[[nodiscard]] constexpr Meter operator""_km(unsigned long long v) noexcept { return Meter{static_cast<double>(v) * 1e3}; }

[[nodiscard]] constexpr Hz operator""_Hz(long double v) noexcept { return Hz{static_cast<double>(v)}; }
[[nodiscard]] constexpr Hz operator""_Hz(unsigned long long v) noexcept { return Hz{static_cast<double>(v)}; }
[[nodiscard]] constexpr Hz operator""_kHz(long double v) noexcept { return Hz{static_cast<double>(v) * 1e3}; }
[[nodiscard]] constexpr Hz operator""_kHz(unsigned long long v) noexcept { return Hz{static_cast<double>(v) * 1e3}; }
[[nodiscard]] constexpr Hz operator""_MHz(long double v) noexcept { return Hz{static_cast<double>(v) * 1e6}; }
[[nodiscard]] constexpr Hz operator""_MHz(unsigned long long v) noexcept { return Hz{static_cast<double>(v) * 1e6}; }
[[nodiscard]] constexpr Hz operator""_GHz(long double v) noexcept { return Hz{static_cast<double>(v) * 1e9}; }
[[nodiscard]] constexpr Hz operator""_GHz(unsigned long long v) noexcept { return Hz{static_cast<double>(v) * 1e9}; }

[[nodiscard]] constexpr SquareMeter operator""_m2(long double v) noexcept { return SquareMeter{static_cast<double>(v)}; }
[[nodiscard]] constexpr SquareMeter operator""_m2(unsigned long long v) noexcept { return SquareMeter{static_cast<double>(v)}; }

}  // namespace literals
}  // namespace ew101::units

#endif  // EW101_UNITS_HPP
