#pragma once

#include "ha/infrastructure/http_client.hpp"

namespace ha::infrastructure
{

class CurlHttpClient final : public IHttpClient
{
public:
    CurlHttpClient() = default;
    ~CurlHttpClient() override = default;

    CurlHttpClient(const CurlHttpClient &) = delete;
    auto operator=(const CurlHttpClient &) -> CurlHttpClient & = delete;
    CurlHttpClient(CurlHttpClient &&) = delete;
    auto operator=(CurlHttpClient &&) -> CurlHttpClient & = delete;

    [[nodiscard]] auto send(const HttpRequest &request) const
        -> domain::Result<HttpResponse> override;
};

} // namespace ha::infrastructure
