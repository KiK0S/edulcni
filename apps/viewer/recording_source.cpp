#include "recording_source.hpp"

#include <cstring>
#include <fstream>
#include <iterator>

#include "edulcni/live/protocol.hpp"

namespace edulcni {
namespace viewer {
namespace {

std::uint32_t packet_size(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset) {
    std::uint32_t size = 0;
    std::memcpy(&size, bytes.data() + offset, sizeof(size));
    return size;
}

} // namespace

bool RecordingSource::load(const std::string& path, std::string& error) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "could not open recording " + path;
        return false;
    }
    const std::vector<std::uint8_t> bytes{
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()};

    std::size_t offset = 0;
    while (offset < bytes.size()) {
        if (bytes.size() - offset < sizeof(std::uint32_t)) {
            error = "recording ends inside a packet header";
            return false;
        }
        const std::uint32_t size = packet_size(bytes, offset);
        offset += sizeof(std::uint32_t);
        if (size == 0 || size > live::kMaximumPacketSize ||
            bytes.size() - offset < size) {
            error = "recording contains an invalid packet size";
            return false;
        }
        const std::vector<std::uint8_t> payload(
            bytes.begin() + static_cast<std::ptrdiff_t>(offset),
            bytes.begin() + static_cast<std::ptrdiff_t>(offset + size));
        offset += size;

        live::Packet packet;
        if (!live::decode_packet(payload, packet, error)) {
            return false;
        }
        if (packet.kind == live::PacketKind::Frame) {
            frames_.push_back(std::move(packet.frame));
        } else if (packet.kind == live::PacketKind::Source) {
            sources_.push_back(std::move(packet.source));
        } else if (packet.kind != live::PacketKind::Complete) {
            error = "recording contains an unsupported packet";
            return false;
        }
    }
    if (frames_.empty()) {
        error = "recording contains no frames";
        return false;
    }
    return true;
}

void RecordingSource::poll(
    std::vector<live::DisplayFrame>& received_frames,
    std::vector<live::SourceDocument>& received_sources) {
    if (delivered_) {
        return;
    }
    delivered_ = true;
    received_frames = std::move(frames_);
    received_sources = std::move(sources_);
}

} // namespace viewer
} // namespace edulcni
