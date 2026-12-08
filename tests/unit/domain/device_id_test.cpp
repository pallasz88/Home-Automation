#include "ha/domain/device_id.hpp"

#include "ha/domain/error.hpp"

#include <gtest/gtest.h>

#include <string>

namespace ha::domain
{

TEST(DeviceId, ValidValue_ReturnsDeviceId)
{
    const auto kResult = makeDeviceId("boiler-2_zone");

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(kResult->value(), "boiler-2_zone");
}

TEST(DeviceId, MaximumLength_ReturnsDeviceId)
{
    const std::string kDeviceId{"a" + std::string(31, '0')};
    const auto kResult = makeDeviceId(kDeviceId);

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(kResult->value(), kDeviceId);
}

TEST(DeviceId, EmptyValue_ReturnsInvalidDeviceId)
{
    const auto kResult = makeDeviceId("");

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kInvalidDeviceId);
    EXPECT_EQ(kResult.error().message(), "Device ID does not match the required format");
}

TEST(DeviceId, LeadingDigit_ReturnsInvalidDeviceId)
{
    const auto kResult = makeDeviceId("2boiler");

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kInvalidDeviceId);
}

TEST(DeviceId, UppercaseLetter_ReturnsInvalidDeviceId)
{
    const auto kResult = makeDeviceId("Boiler");

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kInvalidDeviceId);
}

TEST(DeviceId, InvalidCharacter_ReturnsInvalidDeviceId)
{
    const auto kResult = makeDeviceId("boiler.room");

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kInvalidDeviceId);
}

TEST(DeviceId, ExceedsMaximumLength_ReturnsInvalidDeviceId)
{
    const std::string kDeviceId{"a" + std::string(32, '0')};
    const auto kResult = makeDeviceId(kDeviceId);

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kInvalidDeviceId);
}

} // namespace ha::domain
