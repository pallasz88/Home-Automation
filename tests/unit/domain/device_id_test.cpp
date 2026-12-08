#include "ha/domain/device_id.hpp"

#include <gtest/gtest.h>

#include <string>

namespace ha::domain
{

TEST(DeviceId, ValidValue_ReturnsDeviceId)
{
    const auto result = makeDeviceId("boiler-2_zone");

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->value(), "boiler-2_zone");
}

TEST(DeviceId, EmptyValue_ReturnsInvalidDeviceId)
{
    const auto result = makeDeviceId("");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, ErrorCode::InvalidDeviceId);
}

TEST(DeviceId, LeadingDigit_ReturnsInvalidDeviceId)
{
    const auto result = makeDeviceId("2boiler");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, ErrorCode::InvalidDeviceId);
}

TEST(DeviceId, UppercaseLetter_ReturnsInvalidDeviceId)
{
    const auto result = makeDeviceId("Boiler");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, ErrorCode::InvalidDeviceId);
}

TEST(DeviceId, InvalidCharacter_ReturnsInvalidDeviceId)
{
    const auto result = makeDeviceId("boiler.room");

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, ErrorCode::InvalidDeviceId);
}

TEST(DeviceId, ExceedsMaximumLength_ReturnsInvalidDeviceId)
{
    const std::string deviceId{"a" + std::string(32, '0')};
    const auto result = makeDeviceId(deviceId);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, ErrorCode::InvalidDeviceId);
}

}
