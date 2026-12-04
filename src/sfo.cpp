#include "sfo.h"

#include "log.h"

#include <fstream>

#define log_debug(...) appLog(__VA_ARGS__)
#include "upstream/itemzflow_sfo.hpp"
#undef log_debug

namespace {
constexpr std::uint32_t SfoMagic = 0x46535000;
constexpr std::size_t MaxSfoBytes = 4 * 1024 * 1024;

bool validSfo(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < sizeof(SfoHeader)) return false;

    SfoHeader header{};
    std::memcpy(&header, bytes.data(), sizeof(header));
    if (header.magic != SfoMagic) return false;

    const std::uint64_t entriesStart = sizeof(SfoHeader);
    const std::uint64_t entriesEnd = entriesStart +
        static_cast<std::uint64_t>(header.entryCount) * sizeof(SfoEntry);
    if (entriesEnd > bytes.size() || header.keyTabOffs < entriesEnd ||
        header.keyTabOffs >= header.dataTabOffs || header.dataTabOffs > bytes.size())
        return false;

    for (std::uint32_t i = 0; i < header.entryCount; ++i) {
        SfoEntry entry{};
        std::memcpy(&entry, bytes.data() + entriesStart + i * sizeof(SfoEntry), sizeof(entry));
        const std::uint64_t keyStart = static_cast<std::uint64_t>(header.keyTabOffs) + entry.keyOffs;
        const std::uint64_t dataStart = static_cast<std::uint64_t>(header.dataTabOffs) + entry.dataOffs;
        const std::uint64_t dataEnd = dataStart + entry.paramLen;
        if (keyStart >= header.dataTabOffs || dataStart > bytes.size() || dataEnd > bytes.size())
            return false;
        const auto* key = reinterpret_cast<const char*>(bytes.data() + keyStart);
        const auto keyBytes = header.dataTabOffs - keyStart;
        if (!std::memchr(key, '\0', static_cast<std::size_t>(keyBytes))) return false;

        if ((entry.paramFmt == Fmt_StrS || entry.paramFmt == Fmt_Utf8) &&
            (entry.paramLen == 0 || !std::memchr(bytes.data() + dataStart, '\0', entry.paramLen)))
            return false;
    }
    return true;
}
}

bool Sfo::load(std::vector<std::uint8_t> bytes) {
    data = std::move(bytes);
    ok = validSfo(data);
    return ok;
}

std::string Sfo::text(const std::string& key) const {
    if (!ok) return {};
    SfoReader reader(data);
    return reader.GetValueFor<std::string>(key);
}

bool Sfo::integer(const std::string& key, std::uint32_t& value) const {
    if (!ok) return false;
    SfoReader reader(data);
    for (u32 i = 0;; ++i) {
        SfoEntry* entry = reader._ent(i);
        if (!entry) return false;
        std::string name;
        if (!reader.getEntryKey(entry, name) || name != key) continue;
        bool found = false;
        value = reader.GetValue(entry, 0u, &found);
        return found;
    }
}

bool readSfoFile(const std::string& path, Sfo& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    file.seekg(0, std::ios::end);
    const auto length = file.tellg();
    if (length <= 0 || static_cast<std::uint64_t>(length) > MaxSfoBytes) return false;
    file.seekg(0, std::ios::beg);
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (static_cast<std::size_t>(file.gcount()) != bytes.size()) return false;
    return out.load(std::move(bytes));
}
