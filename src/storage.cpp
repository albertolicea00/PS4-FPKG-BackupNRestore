#include "storage.h"

#include "log.h"
#include "platform.h"

const UsbDevice* StorageSnapshot::find(int index) const {
    for (const auto& device : devices)
        if (device.index == index) return &device;
    return nullptr;
}

const UsbDevice* StorageSnapshot::destination(int preferred) const {
    if (preferred >= 0) {
        const UsbDevice* device = find(preferred);
        return device && device->writable ? device : nullptr;
    }
    for (const auto& device : devices)
        if (device.writable) return &device;
    return nullptr;
}

unsigned usbMountMask() {
    unsigned mask = 0;
    for (int i = 0; i < platform::UsbSlots; ++i)
        if (platform::usbMounted(i)) mask |= 1u << i;
    return mask;
}

StorageSnapshot scanStorage() {
    StorageSnapshot snapshot;
    for (int i = 0; i < platform::UsbSlots; ++i) {
        if (!platform::usbMounted(i)) continue;
        snapshot.mountMask |= 1u << i;
        UsbDevice device;
        device.index = i;
        device.root = platform::path("/mnt/usb" + std::to_string(i));
        device.capacity = fs::capacity(device.root);
        device.writable = fs::canWrite(device.root);
        appLog("usb%d: writable=%d free=%llu total=%llu", i, device.writable ? 1 : 0,
               static_cast<unsigned long long>(device.capacity.freeBytes),
               static_cast<unsigned long long>(device.capacity.totalBytes));
        snapshot.devices.push_back(device);
    }
    return snapshot;
}
