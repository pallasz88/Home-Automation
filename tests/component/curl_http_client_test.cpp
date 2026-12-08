#include "ha/infrastructure/curl_http_client.hpp"

#include <gtest/gtest.h>
#include <httplib.h>

#include <chrono>
#include <string>
#include <thread>

namespace ha::infrastructure
{
namespace
{

class CurlHttpClientComponentTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        server_.Get("/get", [](const httplib::Request &, httplib::Response &response) {
            response.set_content("response body", "text/plain");
        });
        server_.Post("/post", [](const httplib::Request &request, httplib::Response &response) {
            response.set_content(request.body, "text/plain");
        });
        server_.Get("/unavailable", [](const httplib::Request &, httplib::Response &response) {
            response.status = 503;
            response.set_content("unavailable", "text/plain");
        });
        server_.Get("/auth", [](const httplib::Request &request, httplib::Response &response) {
            const auto authorization = request.get_header_value("Authorization");
            if (authorization.empty())
            {
                response.status = 401;
                response.set_header(
                    "WWW-Authenticate",
                    "Digest realm=\"test\", nonce=\"abcdef\", algorithm=MD5, qop=\"auth\"");
                return;
            }
            response.set_content(authorization, "text/plain");
        });
        server_.Get("/slow", [](const httplib::Request &, httplib::Response &response) {
            std::this_thread::sleep_for(std::chrono::milliseconds{150});
            response.set_content("late response", "text/plain");
        });
        serverPort_ = server_.bind_to_any_port("127.0.0.1");
        ASSERT_GT(serverPort_, 0);
        serverThread_ = std::thread([this] { server_.listen_after_bind(); });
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

    [[nodiscard]] auto request(std::string path) const -> HttpRequest
    {
        auto value = HttpRequest{};
        value.method_ = HttpMethod::kGet;
        value.url_ = "http://127.0.0.1:" + std::to_string(serverPort_) + path;
        value.timeouts_ = HttpTimeouts{
            std::chrono::milliseconds{100},
            std::chrono::milliseconds{500},
        };
        return value;
    }

    httplib::Server server_;
    std::thread serverThread_;
    int serverPort_{0};
};

TEST_F(CurlHttpClientComponentTest, GetSucceeds_ReturnsStatusAndBody)
{
    const auto kClient = CurlHttpClient{};
    const auto kResponse = kClient.send(request("/get"));

    ASSERT_TRUE(kResponse.hasValue());
    EXPECT_EQ(kResponse->statusCode_, 200);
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
    kRequest.credentials_ = HttpCredentials{"user", "private"};

    const auto kResponse = kClient.send(kRequest);

    ASSERT_TRUE(kResponse.hasValue());
    EXPECT_EQ(kResponse->statusCode_, 200);
    EXPECT_NE(kResponse->body_.find("username=\"user\""), std::string::npos);
    EXPECT_EQ(kResponse->body_.find("private"), std::string::npos);
}

TEST_F(CurlHttpClientComponentTest, HttpFailure_ReturnsResponseWithoutTransportError)
{
    const auto kClient = CurlHttpClient{};
    const auto kResponse = kClient.send(request("/unavailable"));

    ASSERT_TRUE(kResponse.hasValue());
    EXPECT_EQ(kResponse->statusCode_, 503);
    EXPECT_EQ(kResponse->body_, "unavailable");
}

TEST_F(CurlHttpClientComponentTest, RequestTimeout_ReturnsTypedTimeout)
{
    const auto kClient = CurlHttpClient{};
    auto kRequest = request("/slow");
    kRequest.timeouts_.requestTimeout_ = std::chrono::milliseconds{20};

    const auto kResponse = kClient.send(kRequest);

    ASSERT_FALSE(kResponse.hasValue());
    EXPECT_EQ(kResponse.error().code(), domain::ErrorCode::kDeviceTimeout);
}

TEST_F(CurlHttpClientComponentTest, InvalidTimeouts_ReturnTypedConfigurationError)
{
    const auto kClient = CurlHttpClient{};
    auto kRequest = request("/get");
    kRequest.timeouts_.connectTimeout_ = std::chrono::milliseconds{600};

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
