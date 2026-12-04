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
