#include "ha/application/turn_off_device.hpp"

#include "ha/domain/result.hpp"
#include "ha/domain/switch.hpp"

namespace ha::application
{

TurnOffDevice::TurnOffDevice(domain::ISwitch &device) : device_(device) {}

auto TurnOffDevice::execute() const -> domain::Result<domain::SwitchState>
{
    return device_.get().turnOff();
}

} // namespace ha::application
