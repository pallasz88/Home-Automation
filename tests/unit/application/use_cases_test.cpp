#include "ha/application/get_device_status.hpp"
#include "ha/application/get_energy_measurements.hpp"
#include "ha/application/list_devices.hpp"
#include "ha/application/turn_off_device.hpp"
#include "ha/application/turn_on_device.hpp"
#include "ha/domain/device_id.hpp"
#include "ha/domain/device_measurements.hpp"
#include "ha/domain/error.hpp"
#include "ha/domain/power_meter.hpp"
#include "ha/domain/quantities.hpp"
#include "ha/domain/result.hpp"
#include "ha/domain/switch.hpp"

#include <gtest/gtest.h>
#include <tl/expected.hpp>

#include <chrono>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace ha::application
{
namespace
{

using ha::domain::AutoOff;
using ha::domain::DeviceId;
using ha::domain::DeviceMeasurements;
using ha::domain::Error;
using ha::domain::ErrorCode;
using ha::domain::IPowerMeter;
using ha::domain::ISwitch;
using ha::domain::Result;
using ha::domain::SwitchState;
using ha::domain::Timestamp;
using ha::domain::WattHours;
using ha::domain::Watts;

template <typename T> auto makeCommunicationFailure() -> Result<T>
{
    return Result<T>{tl::make_unexpected(
        Error{ErrorCode::kDeviceCommunicationFailed, "Device communication failed"})};
}

class FakeSwitch final : public ISwitch
{
public:
    FakeSwitch() = default;

    ~FakeSwitch() override
    {
        if (destructionObserved_ != nullptr)
        {
            *destructionObserved_ = true;
        }
    }

    FakeSwitch(const FakeSwitch &) = delete;
    auto operator=(const FakeSwitch &) -> FakeSwitch & = delete;
    FakeSwitch(FakeSwitch &&) = delete;
    auto operator=(FakeSwitch &&) -> FakeSwitch & = delete;

    auto turnOn(std::optional<AutoOff> autoOff) -> Result<SwitchState> override
    {
        receivedAutoOff_ = autoOff;
        if (failedTurnOn_)
        {
            return makeCommunicationFailure<SwitchState>();
        }
        return Result<SwitchState>{SwitchState::kOn};
    }

    auto turnOff() -> Result<SwitchState> override
    {
        if (failedTurnOff_)
        {
            return makeCommunicationFailure<SwitchState>();
        }
        return Result<SwitchState>{SwitchState::kOff};
    }

    auto status() -> Result<SwitchState> override
    {
        ++statusCalls_;
        if (failedStatus_)
        {
            return makeCommunicationFailure<SwitchState>();
        }
        return Result<SwitchState>{SwitchState::kOn};
    }

    void setTurnOnFailure(bool failed) noexcept
    {
        failedTurnOn_ = failed;
    }

    void setTurnOffFailure(bool failed) noexcept
    {
        failedTurnOff_ = failed;
    }

    void setStatusFailure(bool failed) noexcept
    {
        failedStatus_ = failed;
    }

    [[nodiscard]] auto receivedAutoOff() const noexcept -> std::optional<AutoOff>
    {
        return receivedAutoOff_;
    }

    [[nodiscard]] auto statusCalls() const noexcept -> int
    {
        return statusCalls_;
    }

    void observeDestruction(bool &observed) noexcept
    {
        destructionObserved_ = &observed;
    }

private:
    std::optional<AutoOff> receivedAutoOff_;
    bool failedTurnOn_{false};
    bool failedTurnOff_{false};
    bool failedStatus_{false};
    int statusCalls_{0};
    bool *destructionObserved_{nullptr};
};

class FakePowerMeter final : public IPowerMeter
{
public:
    FakePowerMeter() = default;

    ~FakePowerMeter() override
    {
        if (destructionObserved_ != nullptr)
        {
            *destructionObserved_ = true;
        }
    }

    FakePowerMeter(const FakePowerMeter &) = delete;
    auto operator=(const FakePowerMeter &) -> FakePowerMeter & = delete;
    FakePowerMeter(FakePowerMeter &&) = delete;
    auto operator=(FakePowerMeter &&) -> FakePowerMeter & = delete;

    auto measurements() -> Result<DeviceMeasurements> override
    {
        ++calls_;
        if (failed_)
        {
            return makeCommunicationFailure<DeviceMeasurements>();
        }
        return Result<DeviceMeasurements>{measurement_};
    }

    void setMeasurement(DeviceMeasurements measurement)
    {
        measurement_ = measurement;
    }

    void setFailure(bool failed) noexcept
    {
        failed_ = failed;
    }

    [[nodiscard]] auto calls() const noexcept -> int
    {
        return calls_;
    }

    void observeDestruction(bool &observed) noexcept
    {
        destructionObserved_ = &observed;
    }

private:
    DeviceMeasurements measurement_{};
    bool failed_{false};
    int calls_{0};
    bool *destructionObserved_{nullptr};
};

class FakeDeviceCatalog final : public IDeviceCatalog
{
public:
    [[nodiscard]] auto listDevices() const -> std::vector<DeviceId> override
    {
        return devices_;
    }

    void setDevices(std::vector<DeviceId> devices)
    {
        devices_ = std::move(devices);
    }

private:
    std::vector<DeviceId> devices_;
};

TEST(TurnOnDevice, SwitchSucceeds_ReturnsVerifiedStateAndForwardsAutoOff)
{
    FakeSwitch kSwitch;
    constexpr int kAutoOffSeconds{1800};
    const AutoOff kAutoOff{std::chrono::seconds{kAutoOffSeconds}};
    const TurnOnDevice kUseCase{kSwitch};

    const auto kResult = kUseCase.execute(kAutoOff);

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(*kResult, SwitchState::kOn);
    EXPECT_EQ(kSwitch.receivedAutoOff(), kAutoOff);
}

TEST(TurnOnDevice, SwitchFails_PropagatesTypedError)
{
    FakeSwitch kSwitch;
    kSwitch.setTurnOnFailure(true);
    const TurnOnDevice kUseCase{kSwitch};

    const auto kResult = kUseCase.execute(std::nullopt);

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(TurnOffDevice, SwitchSucceeds_ReturnsVerifiedState)
{
    FakeSwitch kSwitch;
    const TurnOffDevice kUseCase{kSwitch};

    const auto kResult = kUseCase.execute();

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(*kResult, SwitchState::kOff);
}

TEST(TurnOffDevice, SwitchFails_PropagatesTypedError)
{
    FakeSwitch kSwitch;
    kSwitch.setTurnOffFailure(true);
    const TurnOffDevice kUseCase{kSwitch};

    const auto kResult = kUseCase.execute();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(GetDeviceStatus, BothPortsSucceed_ReturnsCombinedStatus)
{
    FakeSwitch kSwitch;
    FakePowerMeter kPowerMeter;
    auto kMeasurements = DeviceMeasurements{};
    kMeasurements.activePower_ = Watts{0.0};
    kPowerMeter.setMeasurement(kMeasurements);
    const GetDeviceStatus kUseCase{kSwitch, kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(kResult->switchState_, SwitchState::kOn);
    EXPECT_EQ(kResult->measurements_.activePower_.value(), 0.0);
}

TEST(GetDeviceStatus, SwitchFails_PropagatesTypedError)
{
    FakeSwitch kSwitch;
    FakePowerMeter kPowerMeter;
    kSwitch.setStatusFailure(true);
    const GetDeviceStatus kUseCase{kSwitch, kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
    EXPECT_EQ(kPowerMeter.calls(), 0);
}

TEST(GetDeviceStatus, MeasurementFails_PropagatesTypedError)
{
    FakeSwitch kSwitch;
    FakePowerMeter kPowerMeter;
    kPowerMeter.setFailure(true);
    const GetDeviceStatus kUseCase{kSwitch, kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(GetEnergyMeasurements, MeasurementSucceeds_ReturnsEnergyAndTimestamp)
{
    FakePowerMeter kPowerMeter;
    constexpr double kEnergyWattHours{12500.0};
    auto kMeasurements = DeviceMeasurements{};
    kMeasurements.totalEnergy_ = WattHours{kEnergyWattHours};
    constexpr int kObservationSeconds{1};
    kMeasurements.observedAt_ = Timestamp{std::chrono::seconds{kObservationSeconds}};
    kPowerMeter.setMeasurement(kMeasurements);
    const GetEnergyMeasurements kUseCase{kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(kResult->totalEnergy_.value(), kEnergyWattHours);
    EXPECT_EQ(kResult->observedAt_, Timestamp{std::chrono::seconds{kObservationSeconds}});
}

TEST(GetEnergyMeasurements, MeasurementFails_PropagatesTypedError)
{
    FakePowerMeter kPowerMeter;
    kPowerMeter.setFailure(true);
    const GetEnergyMeasurements kUseCase{kPowerMeter};

    const auto kResult = kUseCase.execute();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), ErrorCode::kDeviceCommunicationFailed);
}

TEST(ListDevices, CatalogContainsDevice_ReturnsItsIdentifier)
{
    FakeDeviceCatalog kCatalog;
    const auto kIdResult = ha::domain::makeDeviceId("boiler");
    ASSERT_TRUE(kIdResult.hasValue());
    kCatalog.setDevices(std::vector<DeviceId>{*kIdResult});
    const ListDevices kUseCase{kCatalog};

    const auto kDevices = kUseCase.execute();

    ASSERT_EQ(kDevices.size(), 1);
    EXPECT_EQ(kDevices.front().value(), "boiler");
}

TEST(DevicePorts, DestroyedThroughInterface_InvokesDerivedDestructor)
{
    bool kSwitchDestroyed{false};
    bool kPowerMeterDestroyed{false};
    {
        auto kSwitch = std::make_unique<FakeSwitch>();
        auto kPowerMeter = std::make_unique<FakePowerMeter>();
        kSwitch->observeDestruction(kSwitchDestroyed);
        kPowerMeter->observeDestruction(kPowerMeterDestroyed);
        const std::unique_ptr<ISwitch> kSwitchPort{std::move(kSwitch)};
        const std::unique_ptr<IPowerMeter> kPowerMeterPort{std::move(kPowerMeter)};
    }

    EXPECT_TRUE(kSwitchDestroyed);
    EXPECT_TRUE(kPowerMeterDestroyed);
}

} // namespace
} // namespace ha::application
