# NTC calculation during compile time

![C++ workflow](https://github.com/StephanKa/ntc_sample_calculator/actions/workflows/build_cmake.yml/badge.svg)
![CodeQL](https://github.com/StephanKa/ntc_sample_calculator/workflows/CodeQL/badge.svg)

## General

This repository shows a simple sampling point calculator for NTC's which will be executed during compile time.
The project requires CMake 4.0 or newer and defaults to the C++23 language standard.

## Behavior and limitations

- `COUNT` points start at `MIN_TEMPERATURE` with a step of
  `(MAX_TEMPERATURE - MIN_TEMPERATURE) / COUNT`. The maximum is excluded when
  the bounds differ; one point is at the minimum.
- The constexpr exponential is the original ninth-degree Taylor approximation,
  not `std::exp`. Tests check relative error below 0.2% on a 0.01-spaced grid
  over [-2, 2]; errors outside this interval can be substantially larger.
  Check the exponent `B_CONSTANT * (1 / T - 1 / T_ref)` for your configuration.
- `Math::factorial` accepts 0 through 12, and throws `std::out_of_range`
  otherwise. `Math::pow` supports negative integral exponents and throws
  `std::domain_error` for zero raised to a negative exponent.
- Include `NTCCalculator.h` for calculations. Include `NTCDraw.h` to use
  `NTC::Draw`; drawing uses C++23 `<print>`.

Install the executable and headers after building with
`cmake --install <build-directory> --prefix <install-directory>`. When enabled,
the test executable is also installed.

## Development and CI

The Linux CMake presets cover GCC 14–16 and Clang 20–23 in Debug and Release.
Clang presets use the matching version of libc++ and libc++abi for C++23
library support. For example:

```sh
cmake --preset clang-22-debug
cmake --build --preset clang-22-debug
ctest --preset clang-22-debug
cmake --install build/debug/clang-22-debug --prefix install
```

CI additionally runs MSVC 2022 and an AddressSanitizer/UndefinedBehaviorSanitizer
build, uploads CTest results, and tests both Docker images. It pins CMake 4.5.1,
Conan 2.36.0, and the Conan CMake provider; `uv` installs the Python-distributed
tools. The Ubuntu toolchain PPA supplies GCC, and apt.llvm.org supplies Clang
and libc++ (the 20 and 21 repositories are archived). Local presets belong in
the ignored `CMakeUserPresets.json`.

## Examples

### Configuration

#### Type definition

```c++
struct Temperature : public NamedType<float>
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
```

#### NTC configuration

```c++
struct NTCConfig
{
    static constexpr auto REF_TEMPERATURE = Temperature(25.0f); // reference temperature (see datasheet)
    static constexpr auto RESISTANCE = Ohm(10000.0f); // describes the NTC at defined REF_TEMPERATURE
    static constexpr float B_CONSTANT = {4100.0f}; // see datasheet for beta constant
    static constexpr bool PULL_DOWN = {true}; // defines if the NTC is pull-up <false> or pull-down <true>
};
```

#### Circuit configuration

```c++
struct CircuitConfig
{
    static constexpr auto MIN_TEMPERATURE = Temperature(-10.0f); // minimum temperature for sampling points
    static constexpr auto MAX_TEMPERATURE = Temperature(100.0f); // upper bound (not sampled)
    static constexpr uint32_t COUNT = 24; // sampling count, temperature steps will be automatically calculated
    static constexpr auto SUPPLY_VOLTAGE = Volt(3.3f); // defines the voltage given
    static constexpr auto PRE_RESISTANCE = Ohm(10000.0f); // defines the preseries resistor
};

```

#### Return types

```c++
struct OhmTemperature
{
    OhmTemperature() = default;
    constexpr OhmTemperature(const Ohm& resist, const Temperature& temperature) : resistance(resist()), temp(temperature()){};
    constexpr OhmTemperature(float resist, float temperature) : resistance(resist), temp(temperature){};
    Ohm resistance;
    Temperature temp;
};

struct VoltTemperature
{
    VoltTemperature() = default;
    constexpr VoltTemperature(const Volt& volt, const Temperature& temperature) : voltage(volt()), temp(temperature()){};
    constexpr VoltTemperature(float volt, float temperature) : voltage(volt), temp(temperature){};
    Volt voltage;
    Temperature temp;
};
```

#### Methods

```c++
constexpr bool IntegrateTempOffset = true; // defines if temperature shall be compensated to K or leave a °C
// calculate only the resistances for given temperature steps
constexpr auto resistances = NTC::resistance<CircuitConfig, NTCConfig, IntegrateTempOffset>();
// calculate only the volatges for given temperature steps
constexpr auto voltages = NTC::voltage<CircuitConfig, NTCConfig>();
// calculate only the resistances for given temperature steps
constexpr uint8_t ADC_RESOLUTION = 12u;
constexpr auto ntcSamplingPoints = NTC::samplingPointCalculator<CircuitConfig, NTCConfig, ADC_RESOLUTION>();
```

### Example

For this example check out the **source/main.cpp**

```c++
#include "NTCCalculator.h"
#include "NTCDraw.h"

struct NTCConfig
{
    static constexpr auto RESISTANCE = Ohm(10000.0f);
    static constexpr float B_CONSTANT{4100.0f};
    static constexpr auto REF_TEMPERATURE = Temperature(25.0f);
    static constexpr bool PULL_DOWN{true};
};

struct CircuitConfig
{
    static constexpr auto MIN_TEMPERATURE = Temperature(-10.0f);
    static constexpr auto MAX_TEMPERATURE = Temperature(100.0f);
    static constexpr uint32_t COUNT{24u};
    static constexpr auto SUPPLY_VOLTAGE = Volt(3.3f);
    static constexpr auto PRE_RESISTANCE = Ohm(10000.0f);
};

constexpr uint8_t ADC_RESOLUTION = 12u;
constexpr auto CONVERSION = [](auto value) { return static_cast<float>(value) * CircuitConfig::SUPPLY_VOLTAGE() * 1000.0f / Math::pow(2, ADC_RESOLUTION); };

int main()
{
    constexpr auto NTC_POINTS = NTC::samplingPointCalculator<CircuitConfig, NTCConfig, ADC_RESOLUTION>();
    std::print("Count: {}\n", CircuitConfig::COUNT);
    for (const auto& t : NTC_POINTS)
    {
        std::print("{} - {}mV\n", t, CONVERSION(t));
    }

    // dump the circuit as ASCII
    NTC::Draw::dump<CircuitConfig, NTCConfig, ADC_RESOLUTION>();
    return 0;
}

```

## Output

```c++
constexpr auto resistances = NTC::resistance<CircuitConfig, NTCConfig, IntegrateTempOffset>();
```

```c++
constexpr auto voltages = NTC::voltage<CircuitConfig, NTCConfig>();
```

```c++
constexpr uint8_t ADC_RESOLUTION = 12u;
constexpr auto ntcSamplingPoints = NTC::samplingPointCalculator<CircuitConfig, NTCConfig, ADC_RESOLUTION>();
```

```c++
#include "NTCDraw.h"

struct NTCConfig
{
    static constexpr auto RESISTANCE = Ohm(10000.0f);
    static constexpr float B_CONSTANT{4100.0f};
    static constexpr auto REF_TEMPERATURE = Temperature(25.0f);
    static constexpr bool PULL_DOWN{true};
};

struct CircuitConfig
{
    static constexpr auto MIN_TEMPERATURE = Temperature(-10.0f);
    static constexpr auto MAX_TEMPERATURE = Temperature(100.0f);
    static constexpr uint32_t COUNT{24u};
    static constexpr auto SUPPLY_VOLTAGE = Volt(3.3f);
    static constexpr auto PRE_RESISTANCE = Ohm(10000.0f);
};

constexpr uint8_t ADC_RESOLUTION = 12u;

int main()
{
    // dump the circuit as ASCII
    NTC::Draw::dump<CircuitConfig, NTCConfig, ADC_RESOLUTION>();
    return 0;
}
```

Output

```bash
3.3V---------------
                   |
                   |
                   |
                 |   |
                 |   |
                 |   |     R1  = 10000 Ohm
                 |   |
                 |   |
                   |
                   | ---------------------> 12 Bit ADC
                   |
                 |   |
                 |   |
                 |   |     R1 (NTC) = 10000 Ohm
                 |   |
                 |   |
                   |
                   |
                   |
-------------------
```

## To-Do
