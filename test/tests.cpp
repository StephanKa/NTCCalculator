#include <NTCCalculator.h>
#include <catch2/catch_all.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>

struct NTCConfig
{
    static constexpr auto RESISTANCE = Ohm(10000.0f);
    static constexpr float B_CONSTANT{ 4100.0f };
    static constexpr auto REF_TEMPERATURE = Temperature(25.0f);
    static constexpr bool PULL_DOWN{ false };
};

struct CircuitConfig
{
    static constexpr auto MIN_TEMPERATURE = Temperature(20.0f);
    static constexpr auto MAX_TEMPERATURE = Temperature(100.0f);
    static constexpr uint32_t COUNT{ 24u };
    static constexpr auto SUPPLY_VOLTAGE = Volt(3.3f);
    static constexpr auto PRE_RESISTANCE = Ohm(10000.0f);
};

TEST_CASE("Resistance", "TestCalculation")
{
    constexpr auto ntcPoints = NTC::resistance<CircuitConfig, NTCConfig>();
    std::array<uint32_t, CircuitConfig::COUNT> refValues = {
        12643u, 10803u, 9264u, 7970u, 6880u, 5958u, 5175u, 4508u, 3939u, 3451u, 3031u, 2670u, 2358u, 2087u, 1851u, 1646u, 1467u, 1309u, 1169u, 1046u, 935u, 834u, 742u, 656u
    };
    size_t index = 0u;
    for (const auto &ref : refValues) {
        REQUIRE(static_cast<uint32_t>(ntcPoints.at(index).resistance()) == ref);
        index++;
    }
}

struct ReferenceCircuit
{
    static constexpr auto MIN_TEMPERATURE = Temperature(25.0f);
    static constexpr auto MAX_TEMPERATURE = Temperature(25.0f);
    static constexpr uint32_t COUNT{ 1u };
    static constexpr auto SUPPLY_VOLTAGE = Volt(3.0f);
    static constexpr auto PRE_RESISTANCE = Ohm(20000.0f);
};

struct PullDownNTC : NTCConfig
{
    static constexpr bool PULL_DOWN{ true };
};

TEST_CASE("Sampling excludes the maximum and handles a single point", "TestCalculation")
{
    constexpr auto celsius = NTC::resistance<CircuitConfig, NTCConfig, false>();
    constexpr auto kelvin = NTC::resistance<CircuitConfig, NTCConfig>();
    constexpr auto single = NTC::resistance<ReferenceCircuit, NTCConfig, false>();

    REQUIRE(celsius.front().temp() == 20.0f);
    REQUIRE(celsius.back().temp() == Catch::Approx(100.0f - 80.0f / 24.0f));
    REQUIRE(kelvin.front().temp() == Catch::Approx(20.0f + NTC::OFFSET()));
    REQUIRE(kelvin.back().temp() == Catch::Approx(celsius.back().temp() + NTC::OFFSET()));
    REQUIRE(single.front().temp() == 25.0f);
    REQUIRE(single.front().resistance() == 10000.0f);
}

TEST_CASE("Voltage and ADC samples follow the divider configuration", "TestCalculation")
{
    constexpr auto pullUpVoltage = NTC::voltage<ReferenceCircuit, NTCConfig>();
    constexpr auto pullDownVoltage = NTC::voltage<ReferenceCircuit, PullDownNTC>();
    constexpr auto pullUpSamples = NTC::samplingPointCalculator<ReferenceCircuit, NTCConfig, 12>();
    constexpr auto pullDownSamples = NTC::samplingPointCalculator<ReferenceCircuit, PullDownNTC, 12>();

    REQUIRE(pullUpVoltage.front().voltage() == Catch::Approx(1.0f));
    REQUIRE(pullDownVoltage.front().voltage() == Catch::Approx(2.0f));
    REQUIRE(pullUpVoltage.front().temp() == Catch::Approx(25.0f + NTC::OFFSET()));
    REQUIRE(pullDownVoltage.front().temp() == Catch::Approx(25.0f + NTC::OFFSET()));
    REQUIRE(pullUpSamples.front() == 1365);
    REQUIRE(pullDownSamples.front() == 2730);
}

TEST_CASE("Exponential approximation accuracy on the documented interval", "TestCalculation")
{
    for (int step = -200; step <= 200; ++step) {
        const auto value = static_cast<float>(step) / 100.0f;
        const auto expected = std::exp(value);
        REQUIRE(std::abs(Math::exp(value) - expected) / expected < 0.002f);
    }
}

TEST_CASE("Power and factorial handle their boundary cases", "TestCalculation")
{
    STATIC_REQUIRE(Math::pow(2.0f, -3) == 0.125f);
    STATIC_REQUIRE(Math::pow(1.0f, std::numeric_limits<int>::min()) == 1.0f);
    STATIC_REQUIRE(Math::factorial(0) == 1);
    STATIC_REQUIRE(Math::factorial(12) == 479001600);
    REQUIRE_THROWS_AS(Math::pow(0.0f, -1), std::domain_error);
    REQUIRE_THROWS_AS(Math::factorial(-1), std::out_of_range);
    REQUIRE_THROWS_AS(Math::factorial(13), std::out_of_range);
}
