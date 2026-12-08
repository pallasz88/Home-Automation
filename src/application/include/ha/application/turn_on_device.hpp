#pragma once

#include "ha/domain/switch.hpp"

#include <functional>
#include <optional>

namespace ha::application
{

class TurnOnDevice
{
public:
    explicit TurnOnDevice(domain::ISwitch &device);

    [[nodiscard]] auto execute(std::optional<domain::AutoOff> autoOff) const
        -> domain::Result<domain::SwitchState>;

private:
    std::reference_wrapper<domain::ISwitch> device_;
};

} // namespace ha::application
