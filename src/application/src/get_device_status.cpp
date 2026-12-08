#include "ha/application/get_device_status.hpp"

#include "ha/domain/device_measurements.hpp"
#include "ha/domain/power_meter.hpp"
#include "ha/domain/result.hpp"
#include "ha/domain/switch.hpp"

#include <tl/expected.hpp>

namespace ha::application
{
namespace
{

auto makeStatus(const domain::SwitchState &switchState,
                const domain::DeviceMeasurements &measurements)
    -> domain::Result<domain::DeviceStatus>
{
    return domain::Result<domain::DeviceStatus>{domain::DeviceStatus{
        .switchState_ = switchState,
        .measurements_ = measurements,
    }};
}

} // namespace

GetDeviceStatus::GetDeviceStatus(domain::ISwitch &device, domain::IPowerMeter &powerMeter)
    : device_(device), powerMeter_(powerMeter)
{
}

auto GetDeviceStatus::execute() const -> domain::Result<domain::DeviceStatus>
{
    const auto kSwitchState = device_.get().status();
    if (!kSwitchState.hasValue())
    {
        return domain::Result<domain::DeviceStatus>{tl::make_unexpected(kSwitchState.error())};
    }
    const auto kMeasurements = powerMeter_.get().measurements();
    if (!kMeasurements.hasValue())
    {
        return domain::Result<domain::DeviceStatus>{tl::make_unexpected(kMeasurements.error())};
    }
    return makeStatus(*kSwitchState, *kMeasurements);
}

} // namespace ha::application
