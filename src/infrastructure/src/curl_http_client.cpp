#include "ha/infrastructure/curl_http_client.hpp"

#include "ha/domain/error.hpp"
#include "ha/domain/result.hpp"
#include "ha/infrastructure/http_client.hpp"

#include <curl/curl.h>
#include <curl/easy.h>
#include <curl/system.h>
#include <spdlog/spdlog.h>
#include <tl/expected.hpp>

#include <chrono>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>

namespace ha::infrastructure
{
namespace
{

class CurlRuntime
{
public:
    CurlRuntime() noexcept : result_(curl_global_init(CURL_GLOBAL_DEFAULT)) {}
    ~CurlRuntime()
    {
        if (result_ == CURLE_OK)
        {
            curl_global_cleanup();
        }
    }
    CurlRuntime(const CurlRuntime &) = delete;
    auto operator=(const CurlRuntime &) -> CurlRuntime & = delete;
    CurlRuntime(CurlRuntime &&) = delete;
    auto operator=(CurlRuntime &&) -> CurlRuntime & = delete;

    [[nodiscard]] auto initialized() const noexcept -> bool
    {
        return result_ == CURLE_OK;
    }

private:
    CURLcode result_;
};

struct CurlHandleDeleter
{
    void operator()(CURL *handle) const noexcept
    {
        curl_easy_cleanup(handle);
    }
};

using CurlHandle = std::unique_ptr<CURL, CurlHandleDeleter>;

auto curlRuntime() -> const CurlRuntime &
{
    static const CurlRuntime kRuntime;
    return kRuntime;
}

template <typename Value>
auto setOption(CURL *handle, CURLoption option, Value value) -> bool
{
    return curl_easy_setopt(handle, option, value) == CURLE_OK;
}

// The libcurl callback contract requires four parameters.
auto appendResponseBody(char *data, std::size_t size, std::size_t count, void *target)  // NOLINT(readability-function-size)
    -> std::size_t
{
    const auto kBytes = size * count;
    static_cast<std::string *>(target)->append(data, kBytes);
    return kBytes;
}

auto configureAuthentication(CURL *handle, const HttpRequest &request) -> bool
{
    if (!request.credentials_)
    {
        return true;
    }
    return setOption(handle, CURLOPT_HTTPAUTH, CURLAUTH_DIGEST) &&
           setOption(handle, CURLOPT_USERNAME, request.credentials_->username_.c_str()) &&
           setOption(handle, CURLOPT_PASSWORD, request.credentials_->password_.c_str());
}

auto configureMethod(CURL *handle, const HttpRequest &request) -> bool
{
    if (request.method_ == HttpMethod::kGet)
    {
        return setOption(handle, CURLOPT_HTTPGET, 1L);
    }
    return setOption(handle, CURLOPT_POST, 1L) &&
           setOption(handle, CURLOPT_POSTFIELDS, request.body_.c_str()) &&
           setOption(handle, CURLOPT_POSTFIELDSIZE_LARGE,
                     static_cast<curl_off_t>(request.body_.size()));
}

auto configureRequest(CURL *handle, const HttpRequest &request, std::string &responseBody) -> bool
{
    const auto kCommonOptionsValid =
        setOption(handle, CURLOPT_URL, request.url_.c_str()) &&
        setOption(handle, CURLOPT_NOSIGNAL, 1L) &&
        setOption(handle, CURLOPT_CONNECTTIMEOUT_MS,
                  static_cast<long>(request.timeouts_.connectTimeout_.count())) &&
        setOption(handle, CURLOPT_TIMEOUT_MS,
                  static_cast<long>(request.timeouts_.requestTimeout_.count())) &&
        setOption(handle, CURLOPT_WRITEFUNCTION, &appendResponseBody) &&
        setOption(handle, CURLOPT_WRITEDATA, &responseBody);
    if (!kCommonOptionsValid)
    {
        return false;
    }
    return configureMethod(handle, request) && configureAuthentication(handle, request);
}

auto validTimeouts(const HttpTimeouts &timeouts) -> bool
{
    return timeouts.connectTimeout_ > std::chrono::milliseconds::zero() &&
           timeouts.requestTimeout_ > std::chrono::milliseconds::zero() &&
           timeouts.connectTimeout_ <= timeouts.requestTimeout_;
}

template <typename Value>
auto failure(domain::ErrorCode code, std::string message) -> domain::Result<Value>
{
    return domain::Result<Value>{tl::make_unexpected(domain::Error{code, std::move(message)})};
}

auto curlFailure(CURLcode result) -> domain::Result<HttpResponse>
{
    const auto kErrorCode = result == CURLE_OPERATION_TIMEDOUT
                                ? domain::ErrorCode::kDeviceTimeout
                                : domain::ErrorCode::kDeviceUnreachable;
    return failure<HttpResponse>(kErrorCode, curl_easy_strerror(result));
}

auto createCurlHandle(const HttpRequest &request, std::string &responseBody)
    -> domain::Result<CurlHandle>
{
    CurlHandle kHandle{curl_easy_init()};
    if (!kHandle)
    {
        return failure<CurlHandle>(domain::ErrorCode::kDeviceCommunicationFailed,
                                   "Failed to create a Curl request handle");
    }
    if (!configureRequest(kHandle.get(), request, responseBody))
    {
        return failure<CurlHandle>(domain::ErrorCode::kDeviceCommunicationFailed,
                                   "Failed to configure a Curl request");
    }
    return domain::Result<CurlHandle>{std::move(kHandle)};
}

auto readResponseStatus(CURL *handle) -> domain::Result<long>
{
    auto statusCode = 0L;
    if (curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &statusCode) != CURLE_OK)
    {
        return failure<long>(domain::ErrorCode::kDeviceCommunicationFailed,
                             "Failed to read the HTTP response status");
    }
    return domain::Result<long>{statusCode};
}

auto invalidTimeoutFailure() -> domain::Result<HttpResponse>
{
    return failure<HttpResponse>(
        domain::ErrorCode::kInvalidConfiguration,
        "HTTP timeouts must be positive and connect timeout cannot exceed request timeout");
}

auto executeCurlRequest(CURL *handle) -> domain::Result<HttpResponse>
{
    const auto kResult = curl_easy_perform(handle);
    if (kResult != CURLE_OK)
    {
        return curlFailure(kResult);
    }
    auto statusResult = readResponseStatus(handle);
    if (!statusResult.hasValue())
    {
        return failure<HttpResponse>(statusResult.error().code(), statusResult.error().message());
    }
    return domain::Result<HttpResponse>{HttpResponse{
        .statusCode_ = *statusResult,
        .body_ = {},
    }};
}

auto performRequest(const HttpRequest &request) -> domain::Result<HttpResponse> // NOLINT(readability-function-size)
{
    if (!validTimeouts(request.timeouts_))
    {
        return invalidTimeoutFailure();
    }
    auto responseBody = std::string{};
    auto handleResult = createCurlHandle(request, responseBody);
    if (!handleResult.hasValue())
    {
        return failure<HttpResponse>(handleResult.error().code(), handleResult.error().message());
    }
    CURL *kHandle = handleResult->get();
    auto response = executeCurlRequest(kHandle);
    if (response.hasValue())
    {
        response = domain::Result<HttpResponse>{HttpResponse{
            .statusCode_ = response->statusCode_,
            .body_ = std::move(responseBody),
        }};
    }
    return response;
}

auto methodName(HttpMethod method) -> const char *
{
    return method == HttpMethod::kGet ? "GET" : "POST";
}

void logRequestResult(const HttpRequest &request, const domain::Result<HttpResponse> &result,
                      std::chrono::milliseconds duration)
{
    if (result.hasValue())
    {
        spdlog::info("HTTP {} {} returned {} in {}ms", methodName(request.method_), request.url_,
                     result->statusCode_, duration.count());
        return;
    }
    spdlog::warn("HTTP {} {} failed in {}ms: {}", methodName(request.method_), request.url_,
                 duration.count(), result.error().message());
}

} // namespace

auto CurlHttpClient::send(const HttpRequest &request) const -> domain::Result<HttpResponse>
{
    const auto kStartedAt = std::chrono::steady_clock::now();
    const auto &kRuntime = curlRuntime();
    if (!kRuntime.initialized())
    {
        return failure<HttpResponse>(domain::ErrorCode::kDeviceCommunicationFailed,
                                     "Failed to initialize Curl");
    }
    const auto kResult = performRequest(request);
    const auto kDuration = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - kStartedAt);
    logRequestResult(request, kResult, kDuration);
    return kResult;
}

} // namespace ha::infrastructure
