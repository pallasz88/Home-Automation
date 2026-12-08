#pragma once

#include "ha/domain/quantities.hpp"
#include "ha/domain/switch.hpp"

namespace ha::domain
{

struct DeviceMeasurements
{
    Watts activePower_{0.0};
    Volts voltage_{0.0};
    Amperes current_{0.0};
    Hertz frequency_{0.0};
    WattHours totalEnergy_{0.0};
    Celsius temperature_{0.0};
    Timestamp observedAt_;
};

struct EnergyMeasurement
{
    WattHours totalEnergy_{0.0};
    Timestamp observedAt_;
};

struct DeviceStatus
{
    SwitchState switchState_{SwitchState::kOff};
    DeviceMeasurements measurements_{};
};

} // namespace ha::domain
