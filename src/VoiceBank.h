#pragma once

#include <cstdint>
#include <cstring>
#include <istream>
#include <vector>

namespace world {

inline constexpr unsigned demonicaIntroSample = 1403;

struct Sample {
    std::uint32_t frames, bytes;
};

struct BankHeader {
    char magic[4];
    std::uint32_t count, table, bytes, version, flags;
    char reserved[24];
    std::uint16_t firstSize;
    char firstName[30];
    Sample first;
    std::uint32_t loopStart, loopEnd;
    char format[32];
};
static_assert(sizeof(BankHeader) == 128);

inline std::vector<char> ReadDemonicaIntro(std::istream& bank, unsigned sample = demonicaIntroSample)
{
    BankHeader header{};
    if (!bank.read(reinterpret_cast<char*>(&header), sizeof(header)) ||
        std::memcmp(header.magic, "FSB4", 4) || header.version != 0x40000 || header.flags != 0x22 ||
        header.count != 5301 || header.table != 80 + (header.count - 1) * sizeof(Sample) ||
        header.firstSize != 80 || std::memcmp(header.firstName, "additional_jade_f_01.wav", 25))
        return {};

    std::uint64_t offset{}, total = header.first.bytes;
    Sample selected{};
    for (unsigned index = 1; index < header.count; ++index) {
        Sample entry{};
        if (!bank.read(reinterpret_cast<char*>(&entry), sizeof(entry)))
            return {};
        if (index == sample) {
            selected = entry;
            offset = total;
        }
        total += entry.bytes;
    }
    constexpr unsigned fixedHeader = 48;
    const auto dataStart = fixedHeader + header.table;
    bank.seekg(0, std::ios::end);
    if (total != header.bytes || !selected.bytes || selected.bytes > 2 * 1024 * 1024 ||
        !selected.frames || selected.frames > 48000 * 60 ||
        bank.tellg() != static_cast<std::streamoff>(dataStart + total) ||
        !bank.seekg(static_cast<std::streamoff>(dataStart + offset)))
        return {};

    // Basic FSB4 entries inherit the first entry's codec metadata.
    header.count = 1;
    header.table = header.firstSize;
    header.bytes = selected.bytes;
    header.first = selected;
    header.loopStart = 0;
    header.loopEnd = selected.frames - 1;
    std::memset(header.firstName, 0, sizeof(header.firstName));
    constexpr char name[] = "demonica.wav";
    std::memcpy(header.firstName, name, sizeof(name));
    std::vector<char> output(sizeof(header) + selected.bytes);
    std::memcpy(output.data(), &header, sizeof(header));
    if (!bank.read(output.data() + sizeof(header), selected.bytes))
        return {};
    return output;
}

}
