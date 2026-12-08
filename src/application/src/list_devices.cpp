#include "ha/application/list_devices.hpp"

#include "ha/domain/device_id.hpp"

#include <vector>

namespace ha::application
{

ListDevices::ListDevices(const IDeviceCatalog &catalog) : catalog_(catalog) {}

auto ListDevices::execute() const -> std::vector<domain::DeviceId>
{
    return catalog_.get().listDevices();
}

} // namespace ha::application
