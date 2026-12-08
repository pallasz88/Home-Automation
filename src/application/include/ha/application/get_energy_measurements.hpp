#pragma once

#include "ha/domain/power_meter.hpp"

#include <functional>

namespace ha::application
{

class GetEnergyMeasurements
{
public:
    explicit GetEnergyMeasurements(domain::IPowerMeter &powerMeter);

    [[nodiscard]] auto execute() const -> domain::Result<domain::EnergyMeasurement>;

private:
    std::reference_wrapper<domain::IPowerMeter> powerMeter_;
};

} // namespace ha::application
