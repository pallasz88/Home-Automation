#include "ha/application/get_device_status.hpp"
#include "ha/application/get_energy_measurements.hpp"
#include "ha/application/list_devices.hpp"
#include "ha/application/turn_off_device.hpp"
#include "ha/application/turn_on_device.hpp"
#include "ha/domain/device_measurements.hpp"
#include "ha/domain/error.hpp"
#include "ha/domain/quantities.hpp"
#include "ha/domain/result.hpp"
#include "ha/domain/switch.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <tl/expected.hpp>

#include <chrono>
#include <optional>
#include <vector>

namespace ha::application
{
namespace
{

using ha::domain::Amperes;
using ha::domain::AutoOff;
using ha::domain::Celsius;
using ha::domain::DeviceId;
using ha::domain::DeviceMeasurements;
using ha::domain::Error;
using ha::domain::ErrorCode;
using ha::domain::Hertz;
using ha::domain::IPowerMeter;
using ha::domain::ISwitch;
using ha::domain::Result;
using ha::domain::SwitchState;
using ha::domain::Timestamp;
using ha::domain::Volts;
using ha::domain::WattHours;
using ha::domain::Watts;
using testing::_;
using testing::Return;

class MockSwitch final : public ISwitch
{
public:
    MOCK_METHOD(Result<SwitchState>, turnOn, (std::optional<AutoOff>), (override));
    MOCK_METHOD(Result<SwitchState>, turnOff, (), (override));
    MOCK_METHOD(Result<SwitchState>, status, (), (override));
};

class MockPowerMeter final : public IPowerMeter
{
public:
    MOCK_METHOD(Result<DeviceMeasurements>, measurements, (), (override));
};

class MockDeviceCatalog final : public IDeviceCatalog
{
public:
    MOCK_METHOD(std::vector<DeviceId>, listDevices, (), (const, override));
};

auto makeMeasurements() -> DeviceMeasurements
{
    return DeviceMeasurements{
        Watts{0.0},
        Volts{230.0},
        Amperes{0.0},
        Hertz{50.0},
        WattHours{12500.0},
        Celsius{45.0},
        Timestamp{std::chrono::seconds{1}},
    };
}

template <typename T> auto makeCommunicationFailure() -> Result<T>
{
    return Result<T>{tl::make_unexpected(
        Error{ErrorCode::kDeviceCommunicationFailed, "Device communication failed"})};
}

TEST(TurnOnDevice, SwitchSucceeds_ReturnsVerifiedStateAndForwardsAutoOff)
{
    MockSwitch kSwitch;
    const AutoOff kAutoOff{std::chrono::seconds{1800}};
    EXPECT_CALL(kSwitch, turnOn(_))
        .WillOnce(
            [&kAutoOff](std::optional<AutoOff> receivedAutoOff)
            {
                EXPECT_EQ(receivedAutoOff, kAutoOff);
                return Result<SwitchState>{SwitchState::kOn};
            });
    const TurnOnDevice kUseCase{kSwitch};

    const auto kResult = kUseCase.execute(kAutoOff);

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(*kResult, SwitchState::kOn);
}

TEST(TurnOnDevice, SwitchFails_PropagatesTypedError)
{
    MockSwitch kSwitch;
    EXPECT_CALL(kSwitch, turnOn(_)).WillOnce(Return(makeCommunicationFailure<SwitchState>()));
    const TurnOnDevice kUseCase{kSwitch};

    const auto kResult = kUseCase.execute(std::nullopt);

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(TurnOffDevice, SwitchSucceeds_ReturnsVerifiedState)
{
    MockSwitch kSwitch;
    EXPECT_CALL(kSwitch, turnOff()).WillOnce(Return(Result<SwitchState>{SwitchState::kOff}));
    const TurnOffDevice kUseCase{kSwitch};

    const auto kResult = kUseCase.execute();

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(*kResult, SwitchState::kOff);
}

TEST(GetDeviceStatus, BothPortsSucceed_ReturnsCombinedStatus)
{
    MockSwitch kSwitch;
    MockPowerMeter kPowerMeter;
    const auto kMeasurements = makeMeasurements();
    EXPECT_CALL(kSwitch, status()).WillOnce(Return(Result<SwitchState>{SwitchState::kOn}));
    EXPECT_CALL(kPowerMeter, measurements())
        .WillOnce(Return(Result<DeviceMeasurements>{kMeasurements}));
    const GetDeviceStatus kUseCase{kSwitch, kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(kResult->switchState_, SwitchState::kOn);
    EXPECT_EQ(kResult->measurements_.activePower_.value(), 0.0);
}

TEST(GetDeviceStatus, SwitchFails_PropagatesTypedError)
{
    MockSwitch kSwitch;
    MockPowerMeter kPowerMeter;
    EXPECT_CALL(kSwitch, status()).WillOnce(Return(makeCommunicationFailure<SwitchState>()));
    EXPECT_CALL(kPowerMeter, measurements()).Times(0);
    const GetDeviceStatus kUseCase{kSwitch, kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(GetDeviceStatus, MeasurementFails_PropagatesTypedError)
{
    MockSwitch kSwitch;
    MockPowerMeter kPowerMeter;
    EXPECT_CALL(kSwitch, status()).WillOnce(Return(Result<SwitchState>{SwitchState::kOn}));
    EXPECT_CALL(kPowerMeter, measurements())
        .WillOnce(Return(makeCommunicationFailure<DeviceMeasurements>()));
    const GetDeviceStatus kUseCase{kSwitch, kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(GetEnergyMeasurements, MeasurementSucceeds_ReturnsEnergyAndTimestamp)
{
    MockPowerMeter kPowerMeter;
    EXPECT_CALL(kPowerMeter, measurements())
        .WillOnce(Return(Result<DeviceMeasurements>{makeMeasurements()}));
    const GetEnergyMeasurements kUseCase{kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(kResult->totalEnergy_.value(), 12500.0);
    EXPECT_EQ(kResult->observedAt_, Timestamp{std::chrono::seconds{1}});
}

TEST(GetEnergyMeasurements, MeasurementFails_PropagatesTypedError)
{
    MockPowerMeter kPowerMeter;
    EXPECT_CALL(kPowerMeter, measurements())
        .WillOnce(Return(makeCommunicationFailure<DeviceMeasurements>()));
    const GetEnergyMeasurements kUseCase{kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(ListDevices, CatalogContainsDevice_ReturnsItsIdentifier)
{
    MockDeviceCatalog kCatalog;
    const auto kIdResult = ha::domain::makeDeviceId("boiler");
    ASSERT_TRUE(kIdResult.hasValue());
    EXPECT_CALL(kCatalog, listDevices()).WillOnce(Return(std::vector<DeviceId>{*kIdResult}));
    const ListDevices kUseCase{kCatalog};

    const auto kDevices = kUseCase.execute();

    ASSERT_EQ(kDevices.size(), 1);
    EXPECT_EQ(kDevices.front().value(), "boiler");
}

} // namespace
} // namespace ha::application
