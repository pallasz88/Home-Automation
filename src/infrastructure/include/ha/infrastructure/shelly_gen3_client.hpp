#pragma once

#include "ha/domain/power_meter.hpp"
#include "ha/domain/result.hpp"
#include "ha/domain/switch.hpp"
#include "ha/infrastructure/http_client.hpp"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace ha::infrastructure
{

class ShellyGen3Client final : public domain::ISwitch, public domain::IPowerMeter
{
public:
    ShellyGen3Client(IHttpClient &http, std::string host, std::uint16_t port);

    [[nodiscard]] auto turnOn(std::optional<domain::AutoOff> autoOff)
        -> domain::Result<domain::SwitchState> override;
    [[nodiscard]] auto turnOff() -> domain::Result<domain::SwitchState> override;
    [[nodiscard]] auto status() -> domain::Result<domain::SwitchState> override;
    [[nodiscard]] auto measurements()
        -> domain::Result<domain::DeviceMeasurements> override;

private:
    std::reference_wrapper<IHttpClient> http_;
    std::string host_;
    std::uint16_t port_;
};

} // namespace ha::infrastructure
