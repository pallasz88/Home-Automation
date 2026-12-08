#include "ha/application/turn_on_device.hpp"

#include "ha/domain/result.hpp"
#include "ha/domain/switch.hpp"

#include <optional>

namespace ha::application
{

TurnOnDevice::TurnOnDevice(domain::ISwitch &device) : device_(device) {}

auto TurnOnDevice::execute(std::optional<domain::AutoOff> autoOff) const
    -> domain::Result<domain::SwitchState>
{
    return device_.get().turnOn(autoOff);
}

} // namespace ha::application
