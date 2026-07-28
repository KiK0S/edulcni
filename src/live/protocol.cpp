#include "edulcni/live/protocol.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <type_traits>

namespace edulcni {
namespace live {
namespace {

class Writer {
public:
    template <typename T>
    void value(const T& value) {
        static_assert(std::is_trivially_copyable<T>::value, "wire values must be trivial");
        const auto* begin = reinterpret_cast<const std::uint8_t*>(&value);
        bytes_.insert(bytes_.end(), begin, begin + sizeof(T));
    }

    void string(const std::string& value) {
        const auto size = static_cast<std::uint32_t>(std::min<std::size_t>(
            value.size(), std::numeric_limits<std::uint32_t>::max()));
        this->value(size);
        bytes_.insert(bytes_.end(), value.begin(), value.begin() + size);
    }

    std::vector<std::uint8_t> finish() { return std::move(bytes_); }

private:
    std::vector<std::uint8_t> bytes_;
};

class Reader {
public:
    explicit Reader(const std::vector<std::uint8_t>& bytes) : bytes_(bytes) {}

    template <typename T>
    bool value(T& value) {
        static_assert(std::is_trivially_copyable<T>::value, "wire values must be trivial");
        if (offset_ + sizeof(T) > bytes_.size()) {
            return false;
        }
        std::memcpy(&value, bytes_.data() + offset_, sizeof(T));
        offset_ += sizeof(T);
        return true;
    }

    bool string(std::string& value) {
        std::uint32_t size = 0;
        if (!this->value(size) || offset_ + size > bytes_.size()) {
            return false;
        }
        value.assign(reinterpret_cast<const char*>(bytes_.data() + offset_), size);
        offset_ += size;
        return true;
    }

    bool finished() const { return offset_ == bytes_.size(); }

private:
    const std::vector<std::uint8_t>& bytes_;
    std::size_t offset_ = 0;
};

void write_color(Writer& writer, const Primitive::Color& color) {
    writer.value(color.r);
    writer.value(color.g);
    writer.value(color.b);
    writer.value(color.a);
}

bool read_color(Reader& reader, Primitive::Color& color) {
    return reader.value(color.r) && reader.value(color.g) &&
           reader.value(color.b) && reader.value(color.a);
}

void write_source_location(Writer& writer, const SourceLocation& source) {
    writer.string(source.file);
    writer.value(source.line);
    writer.string(source.expression);
}

bool read_source_location(Reader& reader, SourceLocation& source) {
    return reader.string(source.file) &&
           reader.value(source.line) &&
           reader.string(source.expression);
}

} // namespace

std::vector<std::uint8_t> encode_hello(const std::string& token) {
    Writer writer;
    writer.value(PacketKind::Hello);
    writer.value(kProtocolVersion);
    writer.string(token);
    return writer.finish();
}

std::vector<std::uint8_t> encode_frame(const DisplayFrame& frame) {
    Writer writer;
    writer.value(PacketKind::Frame);
    writer.value(kProtocolVersion);
    writer.string(frame.label);
    write_source_location(writer, frame.source);
    writer.value(frame.min_x);
    writer.value(frame.min_y);
    writer.value(frame.max_x);
    writer.value(frame.max_y);
    const auto count = static_cast<std::uint32_t>(frame.primitives.size());
    writer.value(count);
    for (const auto& primitive : frame.primitives) {
        writer.value(primitive.kind);
        writer.value(primitive.x1);
        writer.value(primitive.y1);
        writer.value(primitive.x2);
        writer.value(primitive.y2);
        writer.value(primitive.width);
        writer.value(primitive.height);
        writer.value(primitive.stroke_width);
        writer.value(primitive.font_size);
        write_color(writer, primitive.fill);
        write_color(writer, primitive.stroke);
        writer.value(primitive.text_align);
        writer.string(primitive.text);
    }
    const auto widget_count =
        static_cast<std::uint32_t>(frame.widgets.size());
    writer.value(widget_count);
    for (const auto& widget : frame.widgets) {
        writer.string(widget.id);
        writer.string(widget.title);
        write_source_location(writer, widget.source);
        writer.value(widget.min_x);
        writer.value(widget.min_y);
        writer.value(widget.max_x);
        writer.value(widget.max_y);
    }
    const auto interaction_count =
        static_cast<std::uint32_t>(frame.interaction_regions.size());
    writer.value(interaction_count);
    for (const auto& region : frame.interaction_regions) {
        writer.string(region.widget_id);
        writer.value(region.min_x);
        writer.value(region.min_y);
        writer.value(region.max_x);
        writer.value(region.max_y);
        writer.string(region.tooltip);
    }
    return writer.finish();
}

std::vector<std::uint8_t> encode_source(const SourceDocument& source) {
    Writer writer;
    writer.value(PacketKind::Source);
    writer.value(kProtocolVersion);
    writer.string(source.file);
    writer.string(source.contents);
    return writer.finish();
}

std::vector<std::uint8_t> encode_complete() {
    Writer writer;
    writer.value(PacketKind::Complete);
    writer.value(kProtocolVersion);
    return writer.finish();
}

bool decode_packet(const std::vector<std::uint8_t>& bytes,
                   Packet& packet,
                   std::string& error) {
    Reader reader(bytes);
    std::uint32_t version = 0;
    if (!reader.value(packet.kind) || !reader.value(version)) {
        error = "truncated packet header";
        return false;
    }
    if (version != kProtocolVersion) {
        error = "unsupported protocol version";
        return false;
    }

    switch (packet.kind) {
        case PacketKind::Hello:
            if (!reader.string(packet.token)) {
                error = "truncated hello packet";
                return false;
            }
            break;
        case PacketKind::Frame: {
            auto& frame = packet.frame;
            std::uint32_t count = 0;
            if (!reader.string(frame.label) ||
                !read_source_location(reader, frame.source) ||
                !reader.value(frame.min_x) || !reader.value(frame.min_y) ||
                !reader.value(frame.max_x) || !reader.value(frame.max_y) ||
                !reader.value(count)) {
                error = "truncated frame header";
                return false;
            }
            frame.primitives.clear();
            frame.primitives.reserve(count);
            for (std::uint32_t i = 0; i < count; ++i) {
                Primitive primitive;
                if (!reader.value(primitive.kind) ||
                    !reader.value(primitive.x1) || !reader.value(primitive.y1) ||
                    !reader.value(primitive.x2) || !reader.value(primitive.y2) ||
                    !reader.value(primitive.width) || !reader.value(primitive.height) ||
                    !reader.value(primitive.stroke_width) ||
                    !reader.value(primitive.font_size) ||
                    !read_color(reader, primitive.fill) ||
                    !read_color(reader, primitive.stroke) ||
                    !reader.value(primitive.text_align) ||
                    !reader.string(primitive.text)) {
                    error = "truncated frame primitive";
                    return false;
                }
                frame.primitives.push_back(std::move(primitive));
            }
            std::uint32_t widget_count = 0;
            if (!reader.value(widget_count)) {
                error = "truncated frame widget count";
                return false;
            }
            frame.widgets.clear();
            frame.widgets.reserve(widget_count);
            for (std::uint32_t i = 0; i < widget_count; ++i) {
                DisplayFrame::Widget widget;
                if (!reader.string(widget.id) ||
                    !reader.string(widget.title) ||
                    !read_source_location(reader, widget.source) ||
                    !reader.value(widget.min_x) ||
                    !reader.value(widget.min_y) ||
                    !reader.value(widget.max_x) ||
                    !reader.value(widget.max_y)) {
                    error = "truncated frame widget metadata";
                    return false;
                }
                frame.widgets.push_back(std::move(widget));
            }
            std::uint32_t interaction_count = 0;
            if (!reader.value(interaction_count)) {
                error = "truncated frame interaction count";
                return false;
            }
            frame.interaction_regions.clear();
            frame.interaction_regions.reserve(interaction_count);
            for (std::uint32_t i = 0; i < interaction_count; ++i) {
                DisplayFrame::InteractionRegion region;
                if (!reader.string(region.widget_id) ||
                    !reader.value(region.min_x) ||
                    !reader.value(region.min_y) ||
                    !reader.value(region.max_x) ||
                    !reader.value(region.max_y) ||
                    !reader.string(region.tooltip)) {
                    error = "truncated frame interaction region";
                    return false;
                }
                frame.interaction_regions.push_back(std::move(region));
            }
            break;
        }
        case PacketKind::Source:
            if (!reader.string(packet.source.file) ||
                !reader.string(packet.source.contents)) {
                error = "truncated source packet";
                return false;
            }
            break;
        case PacketKind::Complete:
            break;
        default:
            error = "unknown packet kind";
            return false;
    }

    if (!reader.finished()) {
        error = "packet has trailing bytes";
        return false;
    }
    return true;
}

std::vector<std::uint8_t> frame_packet(const std::vector<std::uint8_t>& payload) {
    Writer writer;
    const auto size = static_cast<std::uint32_t>(payload.size());
    writer.value(size);
    auto framed = writer.finish();
    framed.insert(framed.end(), payload.begin(), payload.end());
    return framed;
}

} // namespace live
} // namespace edulcni
