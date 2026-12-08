#pragma once

#include <chrono>

namespace ha::domain
{

namespace detail
{

struct WattsTag
{
};

struct VoltsTag
{
};

struct AmperesTag
{
};

struct HertzTag
{
};

struct WattHoursTag
{
};

struct CelsiusTag
{
};

} // namespace detail

template <typename Unit> class Quantity
{
public:
    explicit constexpr Quantity(double value) noexcept : value_(value) {}

    [[nodiscard]] constexpr auto value() const noexcept -> double
    {
        return value_;
    }

    friend constexpr auto operator==(const Quantity &, const Quantity &) -> bool = default;

private:
    double value_;
};

using Watts = Quantity<detail::WattsTag>;
using Volts = Quantity<detail::VoltsTag>;
using Amperes = Quantity<detail::AmperesTag>;
using Hertz = Quantity<detail::HertzTag>;
using WattHours = Quantity<detail::WattHoursTag>;
using Celsius = Quantity<detail::CelsiusTag>;
using Timestamp = std::chrono::system_clock::time_point;

} // namespace ha::domain
