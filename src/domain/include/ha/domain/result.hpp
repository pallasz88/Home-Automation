#pragma once

#include "ha/domain/error.hpp"

#include <tl/expected.hpp>

#include <utility>

namespace ha::domain
{

template <typename T> class Result
{
public:
    explicit Result(T value) : value_(std::move(value)) {}
    explicit Result(tl::unexpected<Error> error) : value_(std::move(error)) {}

    [[nodiscard]] auto hasValue() const noexcept -> bool
    {
        return value_.has_value();
    }

    [[nodiscard]] auto operator*() const noexcept -> const T &
    {
        return value_.operator*();
    }

    [[nodiscard]] auto operator->() const noexcept -> const T *
    {
        return value_.operator->();
    }

    [[nodiscard]] auto error() const -> const Error &
    {
        return value_.error();
    }

private:
    tl::expected<T, Error> value_;
};

} // namespace ha::domain
