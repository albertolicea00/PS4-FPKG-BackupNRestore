#include "storage.h"

#include "log.h"
#include "platform.h"

#include <chrono>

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
    platform::JailbreakScope privileged;
    unsigned mask = 0;
    for (int i = 0; i < platform::UsbSlots; ++i)
        if (platform::usbMounted(i)) mask |= 1u << i;
    return mask;
}

StorageSnapshot scanStorage() {
    platform::JailbreakScope privileged;
    StorageSnapshot snapshot;
    for (int i = 0; i < platform::UsbSlots; ++i) {
        if (!platform::usbMounted(i, true)) continue;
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

StorageWatcher::~StorageWatcher() { stop(); }

void StorageWatcher::start(unsigned initialMask) {
    stop();
    stopping = false;
    worker = std::thread([this, initialMask] { run(initialMask); });
}

void StorageWatcher::stop() {
    stopping = true;
    if (worker.joinable()) worker.join();
}

bool StorageWatcher::take(StorageSnapshot& out) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!hasPending) return false;
    out = std::move(pending);
    hasPending = false;
    return true;
}

void StorageWatcher::run(unsigned mask) {
    appLogSetThreadName("usb-watch");
    appLog("usb watcher started with mask 0x%02X", mask);
    while (!stopping) {
        const unsigned current = usbMountMask();
        if (current != mask) {
            appLog("usb change detected: 0x%02X -> 0x%02X", mask, current);
            StorageSnapshot snapshot = scanStorage();
            mask = snapshot.mountMask;
            std::lock_guard<std::mutex> lock(mutex);
            pending = std::move(snapshot);
            hasPending = true;
        }
        for (int i = 0; i < 10 && !stopping; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
