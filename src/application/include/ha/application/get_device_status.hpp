#pragma once

#include "ha/domain/power_meter.hpp"
#include "ha/domain/switch.hpp"

#include <functional>

namespace ha::application
{

class GetDeviceStatus
{
public:
    GetDeviceStatus(domain::ISwitch &device, domain::IPowerMeter &powerMeter);

    [[nodiscard]] auto execute() const -> domain::Result<domain::DeviceStatus>;

private:
    std::reference_wrapper<domain::ISwitch> device_;
    std::reference_wrapper<domain::IPowerMeter> powerMeter_;
};

} // namespace ha::application
