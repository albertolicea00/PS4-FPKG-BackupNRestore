#pragma once

#include "fs.h"

#include <string>
#include <vector>

// USB inventory: every mounted /mnt/usb0..7, its capacity and whether it
// accepts writes. Itemzflow's usbpath() only reports the first mounted index.
struct UsbDevice {
    int index = -1;
    std::string root;        // mapped mount point, e.g. /mnt/usb0
    fs::Capacity capacity;
    bool writable = false;
};

struct StorageSnapshot {
    std::vector<UsbDevice> devices;
    unsigned mountMask = 0;  // bit i set when /mnt/usb<i> is mounted

    const UsbDevice* find(int index) const;
    // preferred < 0 picks the first writable device.
    const UsbDevice* destination(int preferred) const;
};

// Cheap check used every few frames to notice plug/unplug events.
unsigned usbMountMask();
// Full inventory, including a write probe on each device.
StorageSnapshot scanStorage();

#include <atomic>
#include <mutex>
#include <thread>

// Watches for USB plug/unplug on its own thread. Mount checks and the write
// probe can block while the console mounts a device, so they never run on
// the render thread.
class StorageWatcher {
public:
    ~StorageWatcher();
    void start(unsigned initialMask);
    void stop();
    // Returns true once per detected change, with the new inventory.
    bool take(StorageSnapshot& out);

private:
    void run(unsigned mask);
    std::thread worker;
    std::atomic<bool> stopping{false};
    std::mutex mutex;
    StorageSnapshot pending;
    bool hasPending = false;
};
