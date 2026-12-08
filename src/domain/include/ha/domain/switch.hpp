#pragma once

#include "ha/domain/result.hpp"

#include <chrono>
#include <cstdint>
#include <optional>

namespace ha::domain
{

enum class SwitchState : std::uint8_t
{
    kOff,
    kOn
};

using AutoOff = std::chrono::seconds;

class ISwitch
{
public:
    ISwitch() = default;
    virtual ~ISwitch() = default;

    ISwitch(const ISwitch &) = delete;
    auto operator=(const ISwitch &) -> ISwitch & = delete;
    ISwitch(ISwitch &&) = delete;
    auto operator=(ISwitch &&) -> ISwitch & = delete;

    [[nodiscard]] virtual auto turnOn(std::optional<AutoOff> autoOff) -> Result<SwitchState> = 0;
    [[nodiscard]] virtual auto turnOff() -> Result<SwitchState> = 0;
    [[nodiscard]] virtual auto status() -> Result<SwitchState> = 0;
};

} // namespace ha::domain
