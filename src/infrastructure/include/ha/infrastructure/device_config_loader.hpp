#pragma once

#include "ha/domain/device_id.hpp"
#include "ha/domain/result.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ha::infrastructure
{

struct DeviceConfig
{
    static constexpr std::uint16_t kDefaultPort{80};
    static constexpr int kDefaultPollingIntervalSeconds{10};
    domain::DeviceId id_;
    std::string name_;
    std::string type_;
    std::string host_;
    std::uint16_t port_{kDefaultPort};
    bool enabled_{false};
    int pollingIntervalSeconds_{kDefaultPollingIntervalSeconds};
};

struct DeviceRegistryConfig
{
    std::vector<DeviceConfig> devices_;
};

class DeviceConfigLoader
{
public:
    [[nodiscard]] static auto loadFromFile(const std::string &path)
        -> domain::Result<DeviceRegistryConfig>;
    [[nodiscard]] static auto loadFromString(const std::string &json)
        -> domain::Result<DeviceRegistryConfig>;
};

class DeviceRegistry
{
public:
    explicit DeviceRegistry(std::vector<DeviceConfig> devices);

    [[nodiscard]] auto find(const domain::DeviceId &deviceId) const
        -> domain::Result<std::reference_wrapper<const DeviceConfig>>;
    [[nodiscard]] auto enabledDevices() const -> std::vector<DeviceConfig>;

private:
    std::vector<DeviceConfig> devices_;
};

} // namespace ha::infrastructure
