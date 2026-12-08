#include "ha/domain/device_id.hpp"

#include "ha/domain/error.hpp"
#include "ha/domain/result.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <utility>

namespace ha::domain
{
namespace
{

constexpr std::size_t kMaximumDeviceIdLength{32};

auto hasValidInitialCharacter(std::string_view value) noexcept -> bool
{
    return value.front() >= 'a' && value.front() <= 'z';
}

auto isValidDeviceIdCharacter(char character) noexcept -> bool
{
    return (character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') ||
        character == '_' || character == '-';
}

auto hasValidRemainingCharacters(std::string_view value) noexcept -> bool
{
    return std::ranges::all_of(value.substr(1), isValidDeviceIdCharacter);
}

auto isValidDeviceId(std::string_view value) noexcept -> bool
{
    return !value.empty() && value.size() <= kMaximumDeviceIdLength &&
        hasValidInitialCharacter(value) && hasValidRemainingCharacters(value);
}

} // namespace

DeviceId::DeviceId(std::string value) : value_(std::move(value)) {}

auto DeviceId::value() const noexcept -> const std::string &
{
    return value_;
}

auto makeDeviceId(std::string_view value) -> Result<DeviceId>
{
    if (!isValidDeviceId(value))
    {
        return Result<DeviceId>{tl::make_unexpected(
            Error{ErrorCode::kInvalidDeviceId, "Device ID does not match the required format"})};
    }
    return Result<DeviceId>{DeviceId{std::string{value}}};
}

} // namespace ha::domain
