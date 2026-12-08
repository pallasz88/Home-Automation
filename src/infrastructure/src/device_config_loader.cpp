#include "ha/infrastructure/device_config_loader.hpp"

#include "ha/domain/device_id.hpp"
#include "ha/domain/error.hpp"
#include "ha/domain/result.hpp"

#include <nlohmann/json.hpp>
#include <tl/expected.hpp>

#include <cstdint>
#include <fstream>
#include <functional>
#include <ranges>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ha::infrastructure
{
namespace
{

constexpr int kMinimumPollingSeconds{10};
constexpr int kMaximumPollingSeconds{60};
constexpr std::uint16_t kMinimumPort{1};
constexpr std::uint16_t kMaximumPort{65535};

auto validationFailure(const std::string &message) -> domain::Result<DeviceRegistryConfig>
{
    return domain::Result<DeviceRegistryConfig>{
        tl::make_unexpected(domain::Error{domain::ErrorCode::kInvalidConfiguration, message})};
}

auto hasUnknownDeviceKeys(const nlohmann::json &device) -> bool
{
    static const std::unordered_set<std::string> kKnownKeys{
        "id",
        "name",
        "type",
        "host",
        "port",
        "enabled",
        "polling_interval_seconds",
        "heating_policy",
    };
    return std::ranges::any_of(device.items(),
                               [](const auto &entry) { return !kKnownKeys.contains(entry.key()); });
}

// Configuration validation is intentionally one collected pass over every field.
auto parseDevice(const nlohmann::json &device, std::ostringstream &errors)
    -> bool // NOLINT(readability-function-size,readability-function-cognitive-complexity)
{
    bool valid = true;
    if (!device.contains("id") || !device["id"].is_string())
    {
        errors << "device id is required and string; ";
        valid = false;
    }
    if (!device.contains("name") || !device["name"].is_string())
    {
        errors << "device name is required and string; ";
        valid = false;
    }
    if (!device.contains("host") || !device["host"].is_string())
    {
        errors << "device host is required and string; ";
        valid = false;
    }
    if (!device.contains("port") || !device["port"].is_number_integer())
    {
        errors << "device port is required and integer; ";
        valid = false;
    }
    if (!device.contains("enabled") || !device["enabled"].is_boolean())
    {
        errors << "device enabled is required and boolean; ";
        valid = false;
    }
    if (!device.contains("polling_interval_seconds") ||
        !device["polling_interval_seconds"].is_number_integer())
    {
        errors << "polling_interval_seconds is required and integer; ";
        valid = false;
    }
    if (device.contains("polling_interval_seconds") &&
        device["polling_interval_seconds"].is_number_integer())
    {
        const auto kPolling = device["polling_interval_seconds"].get<int>();
        if (kPolling < kMinimumPollingSeconds || kPolling > kMaximumPollingSeconds)
        {
            errors << "polling_interval_seconds must be in [10,60]; ";
            valid = false;
        }
    }
    if (device.contains("port") && device["port"].is_number_integer())
    {
        const auto kPort = device["port"].get<int>();
        if (kPort < kMinimumPort || kPort > kMaximumPort)
        {
            errors << "device port must be in [1,65535]; ";
            valid = false;
        }
    }
    if (hasUnknownDeviceKeys(device))
    {
        errors << "unknown device keys; ";
        valid = false;
    }
    if (device.contains("type") && device["type"].is_string() &&
        device["type"].get<std::string>() != "shelly_gen3")
    {
        errors << "unknown device type: " << device["type"].get<std::string>() << "; ";
        valid = false;
    }
    return valid;
}

// The registry parser validates the complete array before constructing any devices.
auto parseConfig(const nlohmann::json &json)
    -> domain::Result<DeviceRegistryConfig> // NOLINT(readability-function-size)
{
    if (!json.is_object() || !json.contains("devices") || !json["devices"].is_array())
    {
        return validationFailure("devices must be an array");
    }
    auto errors = std::ostringstream{};
    auto devices = std::vector<DeviceConfig>{};
    auto ids = std::unordered_set<std::string>{};
    for (const auto &device : json["devices"])
    {
        if (!parseDevice(device, errors))
        {
            continue;
        }
        const auto kIdText = device["id"].get<std::string>();
        if (ids.contains(kIdText))
        {
            errors << "duplicate device id: " << kIdText << "; ";
            continue;
        }
        ids.insert(kIdText);
        const auto kId = domain::makeDeviceId(kIdText);
        if (!kId.hasValue())
        {
            errors << "invalid device id: " << kIdText << "; ";
            continue;
        }
        devices.emplace_back(DeviceConfig{
            .id_ = *kId,
            .name_ = device["name"].get<std::string>(),
            .type_ = device["type"].get<std::string>(),
            .host_ = device["host"].get<std::string>(),
            .port_ = static_cast<std::uint16_t>(device["port"].get<int>()),
            .enabled_ = device["enabled"].get<bool>(),
            .pollingIntervalSeconds_ = device["polling_interval_seconds"].get<int>(),
        });
    }
    if (!errors.str().empty())
    {
        return validationFailure(errors.str());
    }
    return domain::Result<DeviceRegistryConfig>{
        DeviceRegistryConfig{.devices_ = std::move(devices)}};
}

} // namespace

auto DeviceConfigLoader::loadFromString(const std::string &jsonText)
    -> domain::Result<DeviceRegistryConfig>
{
    try
    {
        return parseConfig(nlohmann::json::parse(jsonText));
    }
    catch (const nlohmann::json::parse_error &error)
    {
        return validationFailure(std::string{"Invalid JSON: "} + error.what());
    }
}

auto DeviceConfigLoader::loadFromFile(const std::string &path)
    -> domain::Result<DeviceRegistryConfig>
{
    auto file = std::ifstream{path};
    if (!file)
    {
        return validationFailure("Unable to open config file: " + path);
    }
    std::ostringstream text;
    text << file.rdbuf();
    return loadFromString(text.str());
}

DeviceRegistry::DeviceRegistry(std::vector<DeviceConfig> devices) : devices_(std::move(devices)) {}

// Registry lookup is a short linear search over immutable configuration.
auto DeviceRegistry::find(
    const domain::DeviceId &deviceId) const // NOLINT(readability-function-size)
    -> domain::Result<std::reference_wrapper<const DeviceConfig>>
{
    for (const auto &device : devices_)
    {
        if (device.id_.value() == deviceId.value())
        {
            return domain::Result<std::reference_wrapper<const DeviceConfig>>{std::cref(device)};
        }
    }
    return domain::Result<std::reference_wrapper<const DeviceConfig>>{tl::make_unexpected(
        domain::Error{domain::ErrorCode::kUnknownDevice, "Unknown device: " + deviceId.value()})};
}

// Filtering enabled entries is intentionally a direct registry operation.
auto DeviceRegistry::enabledDevices() const
    -> std::vector<DeviceConfig> // NOLINT(readability-function-size)
{
    auto enabled = std::vector<DeviceConfig>{};
    for (const auto &device : devices_)
    {
        if (device.enabled_)
        {
            enabled.push_back(device);
        }
    }
    return enabled;
}

} // namespace ha::infrastructure
