#include "ha/infrastructure/device_config_loader.hpp"

#include "ha/domain/device_id.hpp"
#include "ha/domain/error.hpp"
#include "ha/domain/result.hpp"

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <tl/expected.hpp>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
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
    const auto entries = device.items();
    return std::any_of(entries.begin(), entries.end(),
                       [](const auto &entry) { return !kKnownKeys.contains(entry.key()); });
}

auto appendValidationError(bool valid, std::ostringstream &errors, std::string_view message) -> bool
{
    if (!valid)
    {
        errors << message;
    }
    return valid;
}

auto hasStringField(const nlohmann::json &device, std::string_view key) -> bool
{
    const auto field = device.find(std::string{key});
    return field != device.end() && field->is_string();
}

auto hasIntegerField(const nlohmann::json &device, std::string_view key) -> bool
{
    const auto field = device.find(std::string{key});
    return field != device.end() && field->is_number_integer();
}

auto hasBooleanField(const nlohmann::json &device, std::string_view key) -> bool
{
    const auto field = device.find(std::string{key});
    return field != device.end() && field->is_boolean();
}

struct IntegerFieldRange
{
    std::string_view key_;
    int minimum_;
    int maximum_;
    std::string_view error_;
};

auto validateIntegerRange(const nlohmann::json &device, std::ostringstream &errors,
                          const IntegerFieldRange &range) -> bool
{
    if (!hasIntegerField(device, range.key_))
    {
        return true;
    }
    const auto value = device.at(std::string{range.key_}).get<int>();
    return appendValidationError(value >= range.minimum_ && value <= range.maximum_, errors,
                                 range.error_);
}

auto hasSupportedType(const nlohmann::json &device, std::ostringstream &errors) -> bool
{
    if (!device.contains("type") || !device["type"].is_string() ||
        device["type"].get<std::string>() == "shelly_gen3")
    {
        return true;
    }
    errors << "unknown device type: " << device["type"].get<std::string>() << "; ";
    return false;
}

class DeviceValidator
{
public:
    DeviceValidator(const nlohmann::json &device, std::ostringstream &errors)
        : device_(device), errors_(errors)
    {
    }

    auto validate() -> bool
    {
        validateRequiredFields();
        validateRanges();
        validateAdditionalFields();
        return valid_;
    }

private:
    void validateRequiredFields()
    {
        requireString("id", "device id is required and string; ");
        requireString("name", "device name is required and string; ");
        requireString("host", "device host is required and string; ");
        requireInteger("port", "device port is required and integer; ");
        requireBoolean("enabled", "device enabled is required and boolean; ");
        requireInteger("polling_interval_seconds",
                       "polling_interval_seconds is required and integer; ");
    }

    void validateRanges()
    {
        checkRange({.key_ = "polling_interval_seconds",
                    .minimum_ = kMinimumPollingSeconds,
                    .maximum_ = kMaximumPollingSeconds,
                    .error_ = "polling_interval_seconds must be in [10,60]; "});
        checkRange({.key_ = "port",
                    .minimum_ = kMinimumPort,
                    .maximum_ = kMaximumPort,
                    .error_ = "device port must be in [1,65535]; "});
    }

    void validateAdditionalFields()
    {
        valid_ &=
            appendValidationError(!hasUnknownDeviceKeys(device_), errors_, "unknown device keys; ");
        valid_ &= hasSupportedType(device_, errors_);
    }

    void requireString(std::string_view key, std::string_view message)
    {
        valid_ &= appendValidationError(hasStringField(device_, key), errors_, message);
    }

    void requireInteger(std::string_view key, std::string_view message)
    {
        valid_ &= appendValidationError(hasIntegerField(device_, key), errors_, message);
    }

    void requireBoolean(std::string_view key, std::string_view message)
    {
        valid_ &= appendValidationError(hasBooleanField(device_, key), errors_, message);
    }

    void checkRange(const IntegerFieldRange &range)
    {
        valid_ &= validateIntegerRange(device_, errors_, range);
    }

    const nlohmann::json &device_;
    std::ostringstream &errors_;
    bool valid_{true};
};

auto makeDeviceConfig(const nlohmann::json &device, const domain::DeviceId &id) -> DeviceConfig
{
    return DeviceConfig{
        .id_ = id,
        .name_ = device["name"].get<std::string>(),
        .type_ = device["type"].get<std::string>(),
        .host_ = device["host"].get<std::string>(),
        .port_ = static_cast<std::uint16_t>(device["port"].get<int>()),
        .enabled_ = device["enabled"].get<bool>(),
        .pollingIntervalSeconds_ = device["polling_interval_seconds"].get<int>(),
    };
}

struct DeviceParseState
{
    explicit DeviceParseState(std::ostringstream &errors) : errors_(errors) {}

    std::vector<DeviceConfig> devices_;
    std::unordered_set<std::string> ids_;
    std::ostringstream &errors_;
};

auto registerDeviceId(std::string idText, DeviceParseState &state) -> bool
{
    if (state.ids_.contains(idText))
    {
        state.errors_ << "duplicate device id: " << idText << "; ";
        return false;
    }
    state.ids_.insert(idText);
    return true;
}

auto parseDeviceId(const nlohmann::json &device, DeviceParseState &state)
    -> std::optional<domain::DeviceId>
{
    const auto idText = device["id"].get<std::string>();
    if (!registerDeviceId(idText, state))
    {
        return std::nullopt;
    }
    const auto id = domain::makeDeviceId(idText);
    if (!id.hasValue())
    {
        state.errors_ << "invalid device id: " << idText << "; ";
        return std::nullopt;
    }
    return *id;
}

void appendDevice(const nlohmann::json &device, DeviceParseState &state)
{
    if (!DeviceValidator{device, state.errors_}.validate())
    {
        return;
    }
    const auto id = parseDeviceId(device, state);
    if (id)
    {
        state.devices_.emplace_back(makeDeviceConfig(device, *id));
    }
}

auto parseDevices(const nlohmann::json &array, std::ostringstream &errors)
    -> std::vector<DeviceConfig>
{
    auto state = DeviceParseState{errors};
    for (const auto &device : array)
    {
        appendDevice(device, state);
    }
    return std::move(state.devices_);
}

auto parseConfig(const nlohmann::json &json) -> domain::Result<DeviceRegistryConfig>
{
    if (!json.is_object() || !json.contains("devices") || !json["devices"].is_array())
    {
        return validationFailure("devices must be an array");
    }
    auto errors = std::ostringstream{};
    auto devices = parseDevices(json["devices"], errors);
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

auto DeviceRegistry::find(const domain::DeviceId &deviceId) const
    -> domain::Result<std::reference_wrapper<const DeviceConfig>>
{
    const auto found =
        std::find_if(devices_.begin(), devices_.end(), [&deviceId](const auto &device)
                     { return device.id_.value() == deviceId.value(); });
    if (found != devices_.end())
    {
        return domain::Result<std::reference_wrapper<const DeviceConfig>>{std::cref(*found)};
    }
    return domain::Result<std::reference_wrapper<const DeviceConfig>>{tl::make_unexpected(
        domain::Error{domain::ErrorCode::kUnknownDevice, "Unknown device: " + deviceId.value()})};
}

auto DeviceRegistry::enabledDevices() const -> std::vector<DeviceConfig>
{
    auto enabled = std::vector<DeviceConfig>{};
    std::copy_if(devices_.begin(), devices_.end(), std::back_inserter(enabled),
                 [](const auto &device) { return device.enabled_; });
    return enabled;
}

} // namespace ha::infrastructure
