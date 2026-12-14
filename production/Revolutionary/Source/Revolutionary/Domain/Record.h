#pragma once
#include <cstdint>
#include <string>

namespace rev::disk {
constexpr size_t MaxBody = 8 * 1024 * 1024, Header = 24;
enum class Status { Missing, Invalid, Unsupported, Valid, Unreadable };
struct Record {
    Status status = Status::Missing;
    uint64_t generation = 0;
    std::string body;
};

inline void appendLE(std::string& out, uint64_t n, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i) {
        out.push_back(static_cast<char>(n & 255u));
        n >>= 8;
    }
}
inline uint64_t readLE(const std::string& bytes, size_t offset, unsigned count) {
    uint64_t n = 0;
    while (count) n = (n << 8) | static_cast<unsigned char>(bytes[offset + --count]);
    return n;
}
// CRC-32/ISO-HDLC. Covers the generation and length as well as the body.
inline uint32_t checksum(const std::string& bytes) {
    uint32_t crc = ~0u;
    for (size_t i = 0; i < bytes.size(); ++i) {
        if (i >= 20 && i < Header) continue;
        crc ^= static_cast<unsigned char>(bytes[i]);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}
inline std::string pack(uint64_t generation, const std::string& body) {
    if (!generation || body.empty() || body.size() > MaxBody) return {};
    std::string out = "RVSL";
    appendLE(out, 1, 4);
    appendLE(out, generation, 8);
    appendLE(out, body.size(), 4);
    out.resize(Header);
    out += body;
    std::string crc;
    appendLE(crc, checksum(out), 4);
    out.replace(20, 4, crc);
    return out;
}
inline Record unpack(const std::string& bytes) {
    Record result{Status::Invalid, 0, {}};
    if (bytes.size() < 8 || bytes.compare(0, 4, "RVSL")) return result;
    if (readLE(bytes, 4, 4) != 1) {
        result.status = Status::Unsupported;
        return result;
    }
    if (bytes.size() <= Header || bytes.size() > MaxBody + Header ||
        readLE(bytes, 16, 4) != bytes.size() - Header ||
        readLE(bytes, 20, 4) != checksum(bytes)) return result;
    const auto gen = readLE(bytes, 8, 8);
    if (!gen) return result;
    return {Status::Valid, gen, bytes.substr(Header)};
}
}
