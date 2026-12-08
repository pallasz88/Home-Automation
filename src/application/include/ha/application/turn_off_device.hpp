#pragma once

#include "ha/domain/switch.hpp"

#include <functional>

namespace ha::application
{

class TurnOffDevice
{
public:
    explicit TurnOffDevice(domain::ISwitch &device);

    [[nodiscard]] auto execute() const -> domain::Result<domain::SwitchState>;

private:
    std::reference_wrapper<domain::ISwitch> device_;
};

} // namespace ha::application
