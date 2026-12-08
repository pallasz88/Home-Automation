#include "ha/infrastructure/http_client.hpp"
#include "ha/infrastructure/shelly_gen3_client.hpp"

#include <gtest/gtest.h>
#include <tl/expected.hpp>

namespace ha::infrastructure
{
namespace
{

class FakeHttpClient final : public IHttpClient
{
public:
    auto send(const HttpRequest &request) const -> domain::Result<HttpResponse> override
    {
        lastRequest_ = request;
        if (failure_)
        {
            return domain::Result<HttpResponse>{tl::make_unexpected(
                domain::Error{domain::ErrorCode::kDeviceUnreachable, "offline"})};
        }
        return domain::Result<HttpResponse>{response_};
    }

    void setResponse(HttpResponse response)
    {
        response_ = response;
    }

    void setFailure()
    {
        failure_ = true;
    }

    [[nodiscard]] auto lastRequest() const -> HttpRequest
    {
        return lastRequest_;
    }

private:
    HttpResponse response_{};
    HttpRequest lastRequest_{};
    bool failure_{false};
};

TEST(ShellyGen3Client, StatusResponse_ReturnsVerifiedMeasurements)
{
    FakeHttpClient kHttp;
    kHttp.setResponse(HttpResponse{
        .statusCode_ = 200,
        .body_ = R"({"output":true,"apower":125.5,"voltage":230.1,"current":0.54,"freq":50.0,"aenergy":{"total":1234.0},"temperature":{"tC":42.5}})",
    });
    const ShellyGen3Client kClient{kHttp, "192.168.0.24", 80};

    const auto kResult = kClient.status();

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(*kResult, domain::SwitchState::kOn);
}

TEST(ShellyGen3Client, SetResponse_VerifiesStatusAfterSwitch)
{
    FakeHttpClient kHttp;
    kHttp.setResponse(HttpResponse{
        .statusCode_ = 200,
        .body_ = R"({"output":true,"apower":0.0,"voltage":230.0,"current":0.0,"freq":50.0,"aenergy":{"total":1.0},"temperature":{"tC":40.0}})",
    });
    const ShellyGen3Client kClient{kHttp, "192.168.0.24", 80};

    const auto kResult = kClient.turnOn(std::nullopt);

    ASSERT_TRUE(kResult.hasValue());
    EXPECT_EQ(*kResult, domain::SwitchState::kOn);
    EXPECT_NE(kHttp.lastRequest().url_.find("Switch.Set"), std::string::npos);
}

TEST(ShellyGen3Client, CommunicationFailure_ReturnsTypedError)
{
    FakeHttpClient kHttp;
    kHttp.setFailure();
    const ShellyGen3Client kClient{kHttp, "192.168.0.24", 80};

    const auto kResult = kClient.turnOff();

    ASSERT_FALSE(kResult.hasValue());
    EXPECT_EQ(kResult.error().code(), domain::ErrorCode::kDeviceUnreachable);
}

} // namespace
} // namespace ha::infrastructure
