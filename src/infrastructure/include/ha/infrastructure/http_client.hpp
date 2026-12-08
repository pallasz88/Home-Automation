#pragma once

#include "ha/domain/result.hpp"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace ha::infrastructure
{

enum class HttpMethod : std::uint8_t
{
    kGet,
    kPost
};

struct HttpTimeouts
{
    static constexpr std::chrono::milliseconds kDefaultConnectTimeout{2000};
    static constexpr std::chrono::milliseconds kDefaultRequestTimeout{5000};
    std::chrono::milliseconds connectTimeout_{kDefaultConnectTimeout};
    std::chrono::milliseconds requestTimeout_{kDefaultRequestTimeout};
};

struct HttpCredentials
{
    std::string username_;
    std::string password_;
};

struct HttpRequest
{
    HttpMethod method_{HttpMethod::kGet};
    std::string url_;
    std::string body_;
    std::optional<HttpCredentials> credentials_;
    HttpTimeouts timeouts_;
};

struct HttpResponse
{
    long statusCode_{0};
    std::string body_;
};

class IHttpClient
{
public:
    IHttpClient() = default;
    virtual ~IHttpClient() = default;

    IHttpClient(const IHttpClient &) = delete;
    auto operator=(const IHttpClient &) -> IHttpClient & = delete;
    IHttpClient(IHttpClient &&) = delete;
    auto operator=(IHttpClient &&) -> IHttpClient & = delete;

    [[nodiscard]] virtual auto send(const HttpRequest &request) const
        -> domain::Result<HttpResponse> = 0;
};

} // namespace ha::infrastructure
