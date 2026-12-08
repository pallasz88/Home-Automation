#pragma once

#include "ha/domain/device_measurements.hpp"
#include "ha/domain/result.hpp"

namespace ha::domain
{

class IPowerMeter
{
public:
    IPowerMeter() = default;
    virtual ~IPowerMeter() = default;

    IPowerMeter(const IPowerMeter &) = delete;
    auto operator=(const IPowerMeter &) -> IPowerMeter & = delete;
    IPowerMeter(IPowerMeter &&) = delete;
    auto operator=(IPowerMeter &&) -> IPowerMeter & = delete;

    [[nodiscard]] virtual auto measurements() -> Result<DeviceMeasurements> = 0;
};

} // namespace ha::domain
