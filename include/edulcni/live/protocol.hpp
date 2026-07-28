#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "edulcni/live/display_frame.hpp"

namespace edulcni {
namespace live {

constexpr std::uint32_t kProtocolVersion = 3;
constexpr std::uint32_t kMaximumPacketSize = 64u * 1024u * 1024u;

enum class PacketKind : std::uint8_t {
    Hello = 1,
    Frame = 2,
    Complete = 3,
    Source = 4,
};

struct Packet {
    PacketKind kind = PacketKind::Complete;
    std::string token;
    DisplayFrame frame;
    SourceDocument source;
};

std::vector<std::uint8_t> encode_hello(const std::string& token);
std::vector<std::uint8_t> encode_frame(const DisplayFrame& frame);
std::vector<std::uint8_t> encode_source(const SourceDocument& source);
std::vector<std::uint8_t> encode_complete();

bool decode_packet(const std::vector<std::uint8_t>& bytes,
                   Packet& packet,
                   std::string& error);

std::vector<std::uint8_t> frame_packet(const std::vector<std::uint8_t>& payload);

} // namespace live
} // namespace edulcni
