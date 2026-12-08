#include "ha/application/get_energy_measurements.hpp"

#include "ha/domain/device_measurements.hpp"
#include "ha/domain/power_meter.hpp"
#include "ha/domain/result.hpp"

#include <tl/expected.hpp>

namespace ha::application
{

GetEnergyMeasurements::GetEnergyMeasurements(domain::IPowerMeter &powerMeter)
    : powerMeter_(powerMeter)
{
}

auto GetEnergyMeasurements::execute() const -> domain::Result<domain::EnergyMeasurement>
{
    const auto kMeasurements = powerMeter_.get().measurements();
    if (!kMeasurements.hasValue())
    {
        return domain::Result<domain::EnergyMeasurement>{
            tl::make_unexpected(kMeasurements.error())};
    }

    return domain::Result<domain::EnergyMeasurement>{domain::EnergyMeasurement{
        .totalEnergy_ = kMeasurements->totalEnergy_,
        .observedAt_ = kMeasurements->observedAt_,
    }};
}

} // namespace ha::application
