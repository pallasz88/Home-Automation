#pragma once

#include "ha/domain/result.hpp"

#include <string>
#include <string_view>

namespace ha::domain
{

class DeviceId
{
public:
    [[nodiscard]] auto value() const noexcept -> const std::string &;

private:
    explicit DeviceId(std::string value);

    std::string value_;

    friend auto makeDeviceId(std::string_view value) -> Result<DeviceId>;
};

[[nodiscard]] auto makeDeviceId(std::string_view value) -> Result<DeviceId>;

} // namespace ha::domain
