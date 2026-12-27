#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {

bool readU16(const std::vector<std::uint8_t>& data, std::size_t offset,
             std::uint16_t& value) {
    if (offset > data.size() || data.size() - offset < 2) return false;
    value = static_cast<std::uint16_t>(data[offset]) |
            (static_cast<std::uint16_t>(data[offset + 1]) << 8);
    return true;
}

bool readU32(const std::vector<std::uint8_t>& data, std::size_t offset,
             std::uint32_t& value) {
    if (offset > data.size() || data.size() - offset < 4) return false;
    value = static_cast<std::uint32_t>(data[offset]) |
            (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
            (static_cast<std::uint32_t>(data[offset + 2]) << 16) |
            (static_cast<std::uint32_t>(data[offset + 3]) << 24);
    return true;
}

const char* machineName(std::uint16_t machine) {
    switch (machine) {
        case 0x014c: return "x86";
        case 0x8664: return "x64 (AMD64)";
        case 0x01c0: return "ARM";
        case 0x01c4: return "ARMv7 (ARMNT)";
        case 0xaa64: return "ARM64";
        default: return "Unknown";
    }
}

int inspect(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "Error: cannot open file: " << path << '\n';
        return 2;
    }

    const std::vector<std::uint8_t> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());

    if (data.size() < 64 || data[0] != 'M' || data[1] != 'Z') {
        std::cerr << "Invalid PE file: missing DOS MZ header.\n";
        return 1;
    }

    std::uint32_t peOffset = 0;
    if (!readU32(data, 0x3c, peOffset)) {
        std::cerr << "Invalid PE file: truncated DOS header.\n";
        return 1;
    }

    if (peOffset > data.size() || data.size() - peOffset < 24 ||
        data[peOffset] != 'P' || data[peOffset + 1] != 'E' ||
        data[peOffset + 2] != 0 || data[peOffset + 3] != 0) {
        std::cerr << "Invalid PE file: missing or truncated PE signature/header.\n";
        return 1;
    }

    std::uint16_t machine = 0;
    std::uint16_t optionalHeaderSize = 0;
    if (!readU16(data, static_cast<std::size_t>(peOffset) + 4, machine) ||
        !readU16(data, static_cast<std::size_t>(peOffset) + 20, optionalHeaderSize)) {
        std::cerr << "Invalid PE file: truncated COFF header.\n";
        return 1;
    }

    const std::size_t optionalOffset = static_cast<std::size_t>(peOffset) + 24;
    if (optionalHeaderSize < 2 || optionalOffset > data.size() ||
        data.size() - optionalOffset < optionalHeaderSize) {
        std::cerr << "Invalid PE file: optional header is missing or truncated.\n";
        return 1;
    }

    std::uint16_t magic = 0;
    if (!readU16(data, optionalOffset, magic)) {
        std::cerr << "Invalid PE file: cannot read optional header.\n";
        return 1;
    }

    const char* format = nullptr;
    if (magic == 0x010b) {
        format = "PE32";
    } else if (magic == 0x020b) {
        format = "PE32+";
    } else {
        std::cerr << "Unsupported PE optional-header magic: 0x"
                  << std::hex << magic << std::dec << '\n';
        return 1;
    }

    std::cout << "File: " << path << '\n'
              << "Format: " << format << '\n'
              << "Machine: " << machineName(machine) << " (0x"
              << std::hex << machine << std::dec << ")\n";

    if (magic == 0x010b && (machine == 0x8664 || machine == 0xaa64)) {
        std::cout << "Warning: PE32 format and 64-bit machine type are an unusual combination.\n";
    }
    if (magic == 0x020b && (machine == 0x014c || machine == 0x01c0 ||
                            machine == 0x01c4)) {
        std::cout << "Warning: PE32+ format and 32-bit machine type are an unusual combination.\n";
    }

    std::cout << "Note: detection does not guarantee Xbox execution compatibility.\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: pe-inspector <executable.exe-or-dll>\n";
        return 2;
    }
    return inspect(argv[1]);
}
