#pragma once

#include "NTCCalculator.h"

#include <cstdint>
#include <print>
#include <ranges>
#include <string_view>

namespace NTC::Draw {
constexpr std::string_view NTC = "(NTC)";
constexpr auto PRE_INDENTATION = 18;
constexpr auto RESISTOR_HEIGHT = 5;
constexpr auto RESISTOR_DEFINITION = 2;
constexpr auto INDENTATION_OFFSET = 20;

inline void resistance(Ohm resistor, std::string_view custom = "")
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
void dump()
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
}// namespace NTC::Draw
