#include "ha/domain/error.hpp"

#include <string>
#include <utility>

namespace ha::domain
{

Error::Error(ErrorCode code, std::string message) : code_(code), message_(std::move(message)) {}

auto Error::code() const noexcept -> ErrorCode
{
    return code_;
}

auto Error::message() const noexcept -> const std::string &
{
    return message_;
}

} // namespace ha::domain
