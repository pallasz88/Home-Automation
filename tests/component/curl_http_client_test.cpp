#include "ha/domain/error.hpp"
#include "ha/infrastructure/curl_http_client.hpp"
#include "ha/infrastructure/http_client.hpp"

#include <gtest/gtest.h>
#include <httplib.h>

#include <chrono>
#include <string>
#include <thread>

namespace ha::infrastructure
{
namespace
{

void handleAuthenticationRequest(const httplib::Request &request, httplib::Response &response)
{
    const auto kAuthorization = request.get_header_value("Authorization");
    if (kAuthorization.empty())
    {
        constexpr int kUnauthorizedStatus{401};
        response.status = kUnauthorizedStatus;
        response.set_header("WWW-Authenticate",
                            R"(Digest realm="test", nonce="abcdef", algorithm=MD5, qop="auth")");
        return;
    }
    response.set_content(kAuthorization, "text/plain");
}

class CurlHttpClientComponentTest : public ::testing::Test
{
protected:
    static constexpr int kUnavailableStatus{503};
    static constexpr int kSlowResponseMilliseconds{150};
    static constexpr int kConnectTimeoutMilliseconds{100};
    static constexpr int kRequestTimeoutMilliseconds{500};
    static constexpr int kShortTimeoutMilliseconds{20};
    static constexpr int kInvalidTimeoutMilliseconds{600};
    static constexpr int kSuccessStatus{200};

    void SetUp() override
    {
        registerRoutes();
        startServer();
    }

    void registerRoutes()
    {
        registerBasicRoutes();
        registerAuthenticationRoute();
        registerSlowRoute();
    }

    void registerBasicRoutes()
    {
        server_.Get("/get", [](const httplib::Request &, httplib::Response &response)
                    { response.set_content("response body", "text/plain"); });
        server_.Post("/post", [](const httplib::Request &request, httplib::Response &response)
                     { response.set_content(request.body, "text/plain"); });
        server_.Get("/unavailable",
                    [](const httplib::Request &, httplib::Response &response)
                    {
                        response.status = kUnavailableStatus;
                        response.set_content("unavailable", "text/plain");
                    });
    }

    void registerAuthenticationRoute()
    {
        server_.Get("/auth", handleAuthenticationRequest);
    }

    void registerSlowRoute()
    {
        server_.Get("/slow",
                    [](const httplib::Request &, httplib::Response &response)
                    {
                        std::this_thread::sleep_for(
                            std::chrono::milliseconds{kSlowResponseMilliseconds});
                        response.set_content("late response", "text/plain");
                    });
    }

    void startServer()
    {
        serverPort_ = server_.bind_to_any_port("127.0.0.1");
        if (serverPort_ <= 0)
        {
            GTEST_SKIP() << "Could not bind the component test server";
        }
        startServerThread();
        waitUntilServerStarts();
    }

    void startServerThread()
    {
        serverThread_ = std::thread([this] { server_.listen_after_bind(); });
    }

    void waitUntilServerStarts()
    {
        while (!server_.is_running())
        {
            std::this_thread::yield();
        }
    }

    void TearDown() override
    {
        server_.stop();
        if (serverThread_.joinable())
        {
            serverThread_.join();
        }
    }

    [[nodiscard]] auto request(const std::string &path) const -> HttpRequest
    {
        auto value = HttpRequest{};
        value.method_ = HttpMethod::kGet;
        value.url_ = "http://127.0.0.1:" + std::to_string(serverPort_) + path;
        value.timeouts_ = HttpTimeouts{
            .connectTimeout_ = std::chrono::milliseconds{kConnectTimeoutMilliseconds},
            .requestTimeout_ = std::chrono::milliseconds{kRequestTimeoutMilliseconds},
        };
        return value;
    }

private:
    httplib::Server server_;
    std::thread serverThread_;
    int serverPort_{0};
};

TEST_F(CurlHttpClientComponentTest, GetSucceeds_ReturnsStatusAndBody)
{
    const auto kClient = CurlHttpClient{};
    const auto kResponse = kClient.send(request("/get"));

    ASSERT_TRUE(kResponse.hasValue());
    EXPECT_EQ(kResponse->statusCode_, kSuccessStatus);
    EXPECT_EQ(kResponse->body_, "response body");
}

TEST_F(CurlHttpClientComponentTest, PostSucceeds_ForwardsBody)
{
    const auto kClient = CurlHttpClient{};
    auto kRequest = request("/post");
    kRequest.method_ = HttpMethod::kPost;
    kRequest.body_ = "payload";

    const auto kResponse = kClient.send(kRequest);

    ASSERT_TRUE(kResponse.hasValue());
    EXPECT_EQ(kResponse->body_, "payload");
}

TEST_F(CurlHttpClientComponentTest, DigestCredentials_AuthenticateWithoutExposingPassword)
{
    const auto kClient = CurlHttpClient{};
    auto kRequest = request("/auth");
    kRequest.credentials_ = HttpCredentials{
        .username_ = "user",
        .password_ = "private",
    };

    const auto kResponse = kClient.send(kRequest);

    ASSERT_TRUE(kResponse.hasValue());
    EXPECT_EQ(kResponse->statusCode_, kSuccessStatus);
    EXPECT_NE(kResponse->body_.find("username=\"user\""), std::string::npos);
    EXPECT_EQ(kResponse->body_.find("private"), std::string::npos);
}

TEST_F(CurlHttpClientComponentTest, HttpFailure_ReturnsResponseWithoutTransportError)
{
    const auto kClient = CurlHttpClient{};
    const auto kResponse = kClient.send(request("/unavailable"));

    ASSERT_TRUE(kResponse.hasValue());
    EXPECT_EQ(kResponse->statusCode_, kUnavailableStatus);
    EXPECT_EQ(kResponse->body_, "unavailable");
}

TEST_F(CurlHttpClientComponentTest, RequestTimeout_ReturnsTypedTimeout)
{
    const auto kClient = CurlHttpClient{};
    auto kRequest = request("/slow");
    kRequest.timeouts_.connectTimeout_ = std::chrono::milliseconds{kShortTimeoutMilliseconds};
    kRequest.timeouts_.requestTimeout_ = std::chrono::milliseconds{kShortTimeoutMilliseconds};

    const auto kResponse = kClient.send(kRequest);

    ASSERT_FALSE(kResponse.hasValue());
    EXPECT_EQ(kResponse.error().code(), domain::ErrorCode::kDeviceTimeout);
}

TEST_F(CurlHttpClientComponentTest, InvalidTimeouts_ReturnTypedConfigurationError)
{
    const auto kClient = CurlHttpClient{};
    auto kRequest = request("/get");
    kRequest.timeouts_.connectTimeout_ = std::chrono::milliseconds{kInvalidTimeoutMilliseconds};

    const auto kResponse = kClient.send(kRequest);

    ASSERT_FALSE(kResponse.hasValue());
    EXPECT_EQ(kResponse.error().code(), domain::ErrorCode::kInvalidConfiguration);
}

TEST_F(CurlHttpClientComponentTest, ConnectionRefused_ReturnsTypedUnreachableError)
{
    const auto kClient = CurlHttpClient{};
    auto kRequest = request("/get");
    kRequest.url_ = "http://127.0.0.1:1/";

    const auto kResponse = kClient.send(kRequest);

    ASSERT_FALSE(kResponse.hasValue());
    EXPECT_EQ(kResponse.error().code(), domain::ErrorCode::kDeviceUnreachable);
}

} // namespace
} // namespace ha::infrastructure
