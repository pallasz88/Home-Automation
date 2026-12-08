#include "ha/domain/quantities.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <concepts>
#include <type_traits>

namespace ha::domain
{

static_assert(!std::is_convertible_v<Watts, Volts>);
static_assert(!std::is_convertible_v<Watts, WattHours>);
static_assert(std::same_as<Timestamp, std::chrono::system_clock::time_point>);

TEST(Quantity, Watts_ValuePreserved)
{
    const Watts kPower{125.5};

    EXPECT_DOUBLE_EQ(kPower.value(), 125.5);
}

TEST(Quantity, SameUnit_EqualityComparesValues)
{
    const Watts kFirstPower{125.5};
    const Watts kSecondPower{125.5};

    EXPECT_EQ(kFirstPower, kSecondPower);
}

} // namespace ha::domain
