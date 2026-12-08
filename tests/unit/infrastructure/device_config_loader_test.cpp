#include "ha/infrastructure/device_config_loader.hpp"

#include <gtest/gtest.h>

namespace ha::infrastructure
{
namespace
{

TEST(DeviceConfigLoader, ValidConfig_LoadsEnabledDevice)
{
    const auto *const kJson =
        R"({"devices":[{"id":"boiler","name":"Boiler","type":"shelly_gen3","host":"192.168.0.24","port":80,"enabled":true,"polling_interval_seconds":10}]})";

    const auto kResult = DeviceConfigLoader::loadFromString(kJson);

    ASSERT_TRUE(kResult.hasValue());
    ASSERT_EQ(kResult->devices_.size(), 1);
    EXPECT_EQ(kResult->devices_.front().id_.value(), "boiler");
    EXPECT_EQ(kResult->devices_.front().pollingIntervalSeconds_, 10);
}

TEST(DeviceConfigLoader, DuplicateId_ReportsAllDuplicateValidationError)
{
    const auto *const kJson =
        R"({"devices":[{"id":"boiler","name":"Boiler","type":"shelly_gen3","host":"x","port":80,"enabled":true,"polling_interval_seconds":10},{"id":"boiler","name":"Boiler 2","type":"shelly_gen3","host":"y","port":81,"enabled":true,"polling_interval_seconds":11}]})";

    const auto kResult = DeviceConfigLoader::loadFromString(kJson);

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_NE(kResult.error().message().find("duplicate"), std::string::npos);
}

TEST(DeviceConfigLoader, InvalidPollingRange_ReportsRangeError)
{
    const auto *const kJson =
        R"({"devices":[{"id":"boiler","name":"Boiler","type":"shelly_gen3","host":"x","port":80,"enabled":true,"polling_interval_seconds":5}]})";

    const auto kResult = DeviceConfigLoader::loadFromString(kJson);

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_NE(kResult.error().message().find("polling_interval_seconds"), std::string::npos);
}

} // namespace
} // namespace ha::infrastructure
