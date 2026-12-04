#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Validated access to param.sfo data through Itemzflow's vendored SfoReader.
class Sfo {
public:
    // Rejects truncated or malformed data before any field is read.
    bool load(std::vector<std::uint8_t> bytes);
    bool valid() const { return ok; }
    std::string text(const std::string& key) const;
    // Returns false when the key is missing or not an integer.
    bool integer(const std::string& key, std::uint32_t& value) const;

private:
    std::vector<std::uint8_t> data;
    bool ok = false;
};

bool readSfoFile(const std::string& path, Sfo& out);
