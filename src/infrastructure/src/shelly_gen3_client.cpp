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
#include <string_view>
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

auto makeGetRequest(std::string url) -> HttpRequest
{
    auto request = HttpRequest{};
    request.url_ = std::move(url);
    request.method_ = HttpMethod::kGet;
    return request;
}

auto sendSuccessfulRequest(IHttpClient &http, const HttpRequest &request)
    -> domain::Result<HttpResponse>
{
    const auto response = http.send(request);
    if (!response.hasValue())
    {
        return domain::Result<HttpResponse>{tl::make_unexpected(response.error())};
    }
    if (response->statusCode_ < kSuccessStatusMinimum ||
        response->statusCode_ >= kSuccessStatusMaximum)
    {
        return domain::Result<HttpResponse>{tl::make_unexpected(communicationFailure(*response))};
    }
    return response;
}

auto makeSetRequestUrl(const std::string &host, std::uint16_t port, std::string_view switchValue)
    -> std::string
{
    auto url = std::ostringstream{};
    url << "http://" << host << ":" << port << "/rpc/Switch.Set?id=0&on=" << switchValue;
    return url.str();
}

auto makeTurnOnRequestUrl(const std::string &host, std::uint16_t port,
                          std::optional<domain::AutoOff> autoOff) -> std::string
{
    auto url = makeSetRequestUrl(host, port, "true");
    if (autoOff)
    {
        url += "&toggle_after=" + std::to_string(autoOff->count());
    }
    return url;
}

auto parseMeasurements(const std::string &body) -> domain::Result<domain::DeviceMeasurements>
{
    const auto json = nlohmann::json::parse(body);
    auto measurement = domain::DeviceMeasurements{};
    measurement.activePower_ = domain::Watts{json.at("apower").get<double>()};
    measurement.voltage_ = domain::Volts{json.at("voltage").get<double>()};
    measurement.current_ = domain::Amperes{json.at("current").get<double>()};
    measurement.frequency_ = domain::Hertz{json.at("freq").get<double>()};
    measurement.totalEnergy_ = domain::WattHours{json.at("aenergy").at("total").get<double>()};
    measurement.temperature_ = domain::Celsius{json.at("temperature").at("tC").get<double>()};
    return domain::Result<domain::DeviceMeasurements>{measurement};
}

} // namespace

ShellyGen3Client::ShellyGen3Client(IHttpClient &http, std::string host, std::uint16_t port)
    : http_(http), host_(std::move(host)), port_(port)
{
}

auto ShellyGen3Client::turnOn(std::optional<domain::AutoOff> autoOff)
    -> domain::Result<domain::SwitchState>
{
    const auto url = makeTurnOnRequestUrl(host_, port_, autoOff);
    const auto request = makeGetRequest(url);
    const auto kSetResponse = sendSuccessfulRequest(http_.get(), request);
    if (!kSetResponse.hasValue())
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(kSetResponse.error())};
    }
    return status();
}

auto ShellyGen3Client::turnOff() -> domain::Result<domain::SwitchState>
{
    const auto url = makeSetRequestUrl(host_, port_, "false");
    const auto request = makeGetRequest(url);
    const auto kSetResponse = sendSuccessfulRequest(http_.get(), request);
    if (!kSetResponse.hasValue())
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(kSetResponse.error())};
    }
    return status();
}

auto ShellyGen3Client::status() -> domain::Result<domain::SwitchState>
{
    const auto url = "http://" + host_ + ":" + std::to_string(port_) + "/rpc/Switch.GetStatus?id=0";
    const auto request = makeGetRequest(url);
    const auto kResponse = sendSuccessfulRequest(http_.get(), request);
    if (!kResponse.hasValue())
    {
        return domain::Result<domain::SwitchState>{tl::make_unexpected(kResponse.error())};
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

auto ShellyGen3Client::measurements() -> domain::Result<domain::DeviceMeasurements>
{
    const auto url = "http://" + host_ + ":" + std::to_string(port_) + "/rpc/Switch.GetStatus?id=0";
    const auto request = makeGetRequest(url);
    const auto kResponse = sendSuccessfulRequest(http_.get(), request);
    if (!kResponse.hasValue())
    {
        return domain::Result<domain::DeviceMeasurements>{tl::make_unexpected(kResponse.error())};
    }
    try
    {
        return parseMeasurements(kResponse->body_);
    }
    catch (const nlohmann::json::exception &)
    {
        return domain::Result<domain::DeviceMeasurements>{
            tl::make_unexpected(domain::Error{domain::ErrorCode::kInvalidDeviceResponse,
                                              "Missing or invalid Shelly measurement fields"})};
    }
}

} // namespace ha::infrastructure
