#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <print>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>

template<typename T>
class NamedType
{
  public:
    using Type = T;
    NamedType() = default;
    constexpr explicit NamedType(const T &value) : m_value(value)
    {}
    constexpr explicit NamedType(T &&value) : m_value(std::move(value))
    {}

    constexpr NamedType &operator=(T value)
    {
        m_value = value;
        return *this;
    }
    constexpr T operator()() const
    {
        return m_value;
    }

  private:
    T m_value{};
};

namespace Math {
constexpr auto EXP_COUNT = 9;

[[nodiscard]] constexpr float pow(float x, int y)
{
    return y == 0 ? 1.0f : x * pow(x, y - 1);
}

[[nodiscard]] constexpr int factorial(int x)
{
    return x == 0 ? 1 : x * factorial(x - 1);
}

[[nodiscard]] constexpr float exp(float x)
{
    float temp = 1.0f + x;
    for (int i = 2; i <= EXP_COUNT; i++) {
        temp += pow(x, i) / static_cast<float>(factorial(i));
    }
    return temp;
}

}// namespace Math

struct Temperature : NamedType<float>
{
    using NamedType::NamedType;
};
struct Ohm : NamedType<float>
{
    using NamedType::NamedType;
};
struct Volt : NamedType<float>
{
    using NamedType::NamedType;
};

namespace unit_literals {
constexpr auto operator""_Temp(long double d)
{
    return Temperature{ static_cast<Temperature::Type>(d) };
}
constexpr auto operator""_Ohm(long double d)
{
    return Ohm{ static_cast<Ohm::Type>(d) };
}
constexpr auto operator""_Volt(long double d)
{
    return Volt{ static_cast<Volt::Type>(d) };
}
}// namespace unit_literals

namespace NTC {
template<typename Config>
concept CircuitConfiguration = requires {
    { Config::MIN_TEMPERATURE() } -> std::convertible_to<float>;
    { Config::MAX_TEMPERATURE() } -> std::convertible_to<float>;
    requires std::integral<std::remove_cv_t<decltype(Config::COUNT)>>;
    { Config::COUNT } -> std::convertible_to<std::size_t>;
    { Config::COUNT > 0 } -> std::same_as<bool>;
    { Config::SUPPLY_VOLTAGE() } -> std::convertible_to<float>;
    { Config::PRE_RESISTANCE() } -> std::convertible_to<float>;
};

template<typename Config>
concept NTCConfiguration = requires {
    { Config::RESISTANCE() } -> std::convertible_to<float>;
    { Config::B_CONSTANT } -> std::convertible_to<float>;
    { Config::REF_TEMPERATURE() } -> std::convertible_to<float>;
    { Config::PULL_DOWN } -> std::convertible_to<bool>;
};

struct OhmTemperature
{
    OhmTemperature() = default;
    constexpr OhmTemperature(const Ohm &resist, const Temperature &temperature) : resistance(resist()), temp(temperature()) {};
    constexpr OhmTemperature(float resist, float temperature) : resistance(resist), temp(temperature) {};
    Ohm resistance;
    Temperature temp;
};

struct VoltTemperature
{
    VoltTemperature() = default;
    constexpr VoltTemperature(const Volt &volt, const Temperature &temperature) : voltage(volt()), temp(temperature()) {};
    constexpr VoltTemperature(float volt, float temperature) : voltage(volt), temp(temperature) {};
    Volt voltage;
    Temperature temp;
};

inline constexpr Temperature OFFSET{ 273.15f };

template<typename CircuitConfig, typename NTCConfig, bool IntegrateOffset = true>
    requires CircuitConfiguration<CircuitConfig> && NTCConfiguration<NTCConfig>
[[nodiscard]] constexpr auto resistance()
{
    std::array<OhmTemperature, CircuitConfig::COUNT> resistances{};
    constexpr auto referenceTemperatureOffset = OFFSET() + NTCConfig::REF_TEMPERATURE();
    constexpr auto temperatureDifference = (CircuitConfig::MAX_TEMPERATURE() - CircuitConfig::MIN_TEMPERATURE()) / CircuitConfig::COUNT;
    const auto indices = std::views::iota(std::size_t{ 0 }, static_cast<std::size_t>(CircuitConfig::COUNT));
    std::ranges::transform(indices, resistances.begin(), [=](const auto i) {
        const float temperatureStep = CircuitConfig::MIN_TEMPERATURE() + static_cast<float>(i) * temperatureDifference;
        const float resistance = NTCConfig::RESISTANCE() * Math::exp(NTCConfig::B_CONSTANT * (1.0f / (OFFSET() + temperatureStep) - 1.0f / referenceTemperatureOffset));
        OhmTemperature temp(resistance, temperatureStep);
        if constexpr (IntegrateOffset) {
            temp.temp = static_cast<Temperature>(OFFSET() + temperatureStep);
        }
        return temp;
    });
    return resistances;
}

template<typename CircuitConfig, typename NTCConfig>
    requires CircuitConfiguration<CircuitConfig> && NTCConfiguration<NTCConfig>
[[nodiscard]] constexpr auto voltage()
{
    std::array<VoltTemperature, CircuitConfig::COUNT> voltages{};
    const auto resistances = resistance<CircuitConfig, NTCConfig>();
    std::ranges::transform(resistances, voltages.begin(), [](const auto &resist) {
        auto voltage = 0.0f;
        if constexpr (NTCConfig::PULL_DOWN) {
            voltage = CircuitConfig::SUPPLY_VOLTAGE() * (CircuitConfig::PRE_RESISTANCE() / (resist.resistance() + CircuitConfig::PRE_RESISTANCE()));
        } else {
            voltage = CircuitConfig::SUPPLY_VOLTAGE() * (resist.resistance() / (resist.resistance() + CircuitConfig::PRE_RESISTANCE()));
        }
        return VoltTemperature(voltage, resist.temp());
    });
    return voltages;
}

template<typename CircuitConfig, typename NTCConfig, uint8_t AdcResolution>
    requires CircuitConfiguration<CircuitConfig> && NTCConfiguration<NTCConfig>
[[nodiscard]] constexpr auto samplingPointCalculator()
{
    constexpr auto powAdc = Math::pow(2, AdcResolution);
    std::array<uint16_t, CircuitConfig::COUNT> samplingPoints{};
    const auto voltages = voltage<CircuitConfig, NTCConfig>();
    std::ranges::transform(
      voltages, samplingPoints.begin(), [powAdc](const auto &volt) { return static_cast<uint16_t>((powAdc * volt.voltage()) / CircuitConfig::SUPPLY_VOLTAGE()); });
    return samplingPoints;
}

namespace Draw {
    constexpr std::string_view NTC = "(NTC)";
    constexpr auto PRE_INDENTATION = 18;
    constexpr auto RESISTOR_HEIGHT = 5;
    constexpr auto RESISTOR_DEFINITION = 2;
    constexpr auto INDENTATION_OFFSET = 20;

    constexpr void resistance(Ohm resistor, std::string_view custom = "")
    {
        std::print("{0:>{1}}\n", "---", PRE_INDENTATION + 3);
        for (const auto i : std::views::iota(0, RESISTOR_HEIGHT)) {
            if (i == RESISTOR_DEFINITION) {
                std::print("{0:>{1}}{0:>{2}}{3:>{2}} R1 {5} = {4} Ohm\n", "|", PRE_INDENTATION, 4, "", resistor(), custom);
                continue;
            }
            std::print("{0:>{1}}{0:>{2}}\n", "|", PRE_INDENTATION, 4);
        }
        std::print("{0:>{1}}\n", "---", PRE_INDENTATION + 3);
    }

    template<typename CircuitConfig, typename NTCConfig, uint8_t AdcResolution>
    constexpr void dump()
    {
        std::print("{4:.1f}V{0:-^{1}}\n{2:>{3}}\n{2:>{3}}\n{2:>{3}}\n", "", 15, "|", INDENTATION_OFFSET, CircuitConfig::SUPPLY_VOLTAGE());
        if constexpr (NTCConfig::PULL_DOWN) {
            resistance(CircuitConfig::PRE_RESISTANCE);
        } else {
            resistance(NTCConfig::RESISTANCE, NTC);
        }

        std::print("{1:>{0}}\n{1:>{0}} {2:-^{0}}-> {3} Bit ADC\n{1:>{0}}\n", INDENTATION_OFFSET, "|", "", AdcResolution);

        if constexpr (NTCConfig::PULL_DOWN) {
            resistance(NTCConfig::RESISTANCE, NTC);
        } else {
            resistance(CircuitConfig::PRE_RESISTANCE);
        }

        std::print("{2:>{1}}\n{2:>{1}}\n{2:>{1}}\n{0:-^{3}}\n", "", INDENTATION_OFFSET, "|", 19);
    }
}// namespace Draw
}// namespace NTC
