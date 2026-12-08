#include "ha/infrastructure/shelly_gen3_client.hpp"

#include "ha/domain/device_measurements.hpp"
#include "ha/domain/error.hpp"
#include "ha/domain/result.hpp"
#include "ha/domain/switch.hpp"
#include "ha/infrastructure/http_client.hpp"

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <tl/expected.hpp>

#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

namespace ha::infrastructure
{
namespace
{

constexpr int kSuccessStatusMinimum{200};
constexpr int kSuccessStatusMaximum{300};
constexpr int kServerErrorMinimum{500};

auto communicationFailure(const HttpResponse &response) -> domain::Error
{
    return domain::Error{response.statusCode_ >= kServerErrorMinimum
                             ? domain::ErrorCode::kDeviceUnreachable
                             : domain::ErrorCode::kInvalidDeviceResponse,
                         "Shelly returned HTTP " + std::to_string(response.statusCode_)};
}

auto parseSwitchState(const nlohmann::json &json) -> domain::Result<domain::SwitchState>
{
    if (!json.contains("output") || !json["output"].is_boolean())
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(
            domain::Error{domain::ErrorCode::kInvalidDeviceResponse, "Missing output field"})};
    }
    return domain::Result<domain::SwitchState>{
        json["output"].get<bool>() ? domain::SwitchState::kOn : domain::SwitchState::kOff};
}

} // namespace

ShellyGen3Client::ShellyGen3Client(IHttpClient &http, std::string host, std::uint16_t port)
    : http_(http), host_(std::move(host)), port_(port)
{
}

// A turn-on must verify the resulting state before returning success.
auto ShellyGen3Client::turnOn(
    std::optional<domain::AutoOff> autoOff) // NOLINT(readability-function-size)
    -> domain::Result<domain::SwitchState>
{
    auto url = std::ostringstream{};
    url << "http://" << host_ << ":" << port_ << "/rpc/Switch.Set?id=0&on=true";
    if (autoOff)
    {
        url << "&toggle_after=" << autoOff->count();
    }
    auto request = HttpRequest{};
    request.url_ = url.str();
    request.method_ = HttpMethod::kGet;
    const auto kSetResponse = http_.get().send(request);
    if (!kSetResponse.hasValue())
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(kSetResponse.error())};
    }
    if (kSetResponse->statusCode_ < kSuccessStatusMinimum ||
        kSetResponse->statusCode_ >= kSuccessStatusMaximum)
    {
        return domain::Result<domain::SwitchState>{
            tl::make_unexpected(communicationFailure(*kSetResponse))};
    }
    return status();
}

auto ShellyGen3Client::turnOff()
    -> domain::Result<domain::SwitchState> // NOLINT(readability-function-size)
{
    auto request = HttpRequest{};
    request.url_ =
        "http://" + host_ + ":" + std::to_string(port_) + "/rpc/Switch.Set?id=0&on=false";
    request.method_ = HttpMethod::kGet;
    const auto kSetResponse = http_.get().send(request);
    if (!kSetResponse.hasValue())
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(kSetResponse.error())};
    }
    if (kSetResponse->statusCode_ < kSuccessStatusMinimum ||
        kSetResponse->statusCode_ >= kSuccessStatusMaximum)
    {
        return domain::Result<domain::SwitchState>{
            tl::make_unexpected(communicationFailure(*kSetResponse))};
    }
    return status();
}

auto ShellyGen3Client::status()
    -> domain::Result<domain::SwitchState> // NOLINT(readability-function-size)
{
    auto request = HttpRequest{};
    request.url_ = "http://" + host_ + ":" + std::to_string(port_) + "/rpc/Switch.GetStatus?id=0";
    const auto kResponse = http_.get().send(request);
    if (!kResponse.hasValue())
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(kResponse.error())};
    }
    if (kResponse->statusCode_ < kSuccessStatusMinimum ||
        kResponse->statusCode_ >= kSuccessStatusMaximum)
    {
        return domain::Result<domain::SwitchState>{
            tl::make_unexpected(communicationFailure(*kResponse))};
    }
    try
    {
        return parseSwitchState(nlohmann::json::parse(kResponse->body_));
    }
    catch (const nlohmann::json::parse_error &)
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(
            domain::Error{domain::ErrorCode::kInvalidDeviceResponse, "Invalid JSON response"})};
    }
}

auto ShellyGen3Client::measurements() // NOLINT(readability-function-size)
    -> domain::Result<domain::DeviceMeasurements>
{
    auto request = HttpRequest{};
    request.url_ = "http://" + host_ + ":" + std::to_string(port_) + "/rpc/Switch.GetStatus?id=0";
    const auto kResponse = http_.get().send(request);
    if (!kResponse.hasValue())
    {
        return domain::Result<domain::DeviceMeasurements>{tl::make_unexpected(kResponse.error())};
    }
    if (kResponse->statusCode_ < kSuccessStatusMinimum ||
        kResponse->statusCode_ >= kSuccessStatusMaximum)
    {
        return domain::Result<domain::DeviceMeasurements>{
            tl::make_unexpected(communicationFailure(*kResponse))};
    }
    try
    {
        const auto kJson = nlohmann::json::parse(kResponse->body_);
        auto measurement = domain::DeviceMeasurements{};
        measurement.activePower_ = domain::Watts{kJson.at("apower").get<double>()};
        measurement.voltage_ = domain::Volts{kJson.at("voltage").get<double>()};
        measurement.current_ = domain::Amperes{kJson.at("current").get<double>()};
        measurement.frequency_ = domain::Hertz{kJson.at("freq").get<double>()};
        measurement.totalEnergy_ = domain::WattHours{kJson.at("aenergy").at("total").get<double>()};
        measurement.temperature_ = domain::Celsius{kJson.at("temperature").at("tC").get<double>()};
        return domain::Result<domain::DeviceMeasurements>{measurement};
    }
    catch (const nlohmann::json::exception &)
    {
        return domain::Result<domain::DeviceMeasurements>{
            tl::make_unexpected(domain::Error{domain::ErrorCode::kInvalidDeviceResponse,
                                              "Missing or invalid Shelly measurement fields"})};
    }
}

} // namespace ha::infrastructure
