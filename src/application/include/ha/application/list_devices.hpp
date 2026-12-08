#pragma once

#include "ha/domain/device_id.hpp"

#include <functional>
#include <vector>

namespace ha::application
{

class IDeviceCatalog
{
public:
    IDeviceCatalog() = default;
    virtual ~IDeviceCatalog() = default;

    IDeviceCatalog(const IDeviceCatalog &) = delete;
    auto operator=(const IDeviceCatalog &) -> IDeviceCatalog & = delete;
    IDeviceCatalog(IDeviceCatalog &&) = delete;
    auto operator=(IDeviceCatalog &&) -> IDeviceCatalog & = delete;

    [[nodiscard]] virtual auto listDevices() const -> std::vector<domain::DeviceId> = 0;
};

class ListDevices
{
public:
    explicit ListDevices(const IDeviceCatalog &catalog);

    [[nodiscard]] auto execute() const -> std::vector<domain::DeviceId>;

private:
    std::reference_wrapper<const IDeviceCatalog> catalog_;
};

} // namespace ha::application
