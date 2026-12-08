#pragma once

#include <cstdint>
#include <string>

namespace ha::domain
{

enum class ErrorCode : std::uint8_t
{
    kInvalidDeviceId,
    kDeviceCommunicationFailed,
    kDeviceUnreachable,
    kDeviceTimeout,
    kInvalidDeviceResponse,
    kInvalidConfiguration,
    kUnknownDevice
};

class Error
{
public:
    Error(ErrorCode code, std::string message);

    [[nodiscard]] auto code() const noexcept -> ErrorCode;
    [[nodiscard]] auto message() const noexcept -> const std::string &;

private:
    ErrorCode code_;
    std::string message_;
};

} // namespace ha::domain
