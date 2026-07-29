#include "edulcni/live/client.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <netdb.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

#include "edulcni/live/protocol.hpp"

namespace edulcni {
namespace live {
namespace {

std::string environment_value(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string(value);
}

int send_flags() {
#ifdef MSG_NOSIGNAL
    return MSG_NOSIGNAL;
#else
    return 0;
#endif
}

} // namespace

Client& Client::instance() {
    static Client client;
    return client;
}

Client::Client()
    : host_(environment_value("EDULCNI_HOST")),
      token_(environment_value("EDULCNI_TOKEN")),
      recording_path_(environment_value("EDULCNI_RECORDING")) {
    const std::string port = environment_value("EDULCNI_PORT");
    if (!port.empty()) {
        char* end = nullptr;
        const long parsed = std::strtol(port.c_str(), &end, 10);
        if (end != port.c_str() && *end == '\0' && parsed > 0 && parsed <= 65535) {
            port_ = static_cast<int>(parsed);
        }
    }
}

Client::~Client() {
    complete();
    disconnect();
}

bool Client::configured() const {
    return !recording_path_.empty() ||
        (!host_.empty() && port_ > 0 && !token_.empty());
}

bool Client::connect_if_needed() {
    if (!recording_path_.empty()) {
        if (!recording_.is_open() && !attempted_connection_) {
            attempted_connection_ = true;
            recording_.open(
                recording_path_, std::ios::binary | std::ios::trunc);
        }
        return recording_.is_open();
    }
    if (socket_ >= 0) {
        return true;
    }
    if (attempted_connection_ || !configured()) {
        return false;
    }
    attempted_connection_ = true;

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* addresses = nullptr;
    const std::string port = std::to_string(port_);
    if (getaddrinfo(host_.c_str(), port.c_str(), &hints, &addresses) != 0) {
        return false;
    }

    for (addrinfo* address = addresses; address != nullptr; address = address->ai_next) {
        const int candidate = ::socket(address->ai_family, address->ai_socktype,
                                       address->ai_protocol);
        if (candidate < 0) {
            continue;
        }
#ifdef SO_NOSIGPIPE
        const int enabled = 1;
        setsockopt(candidate, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled));
#endif
        if (::connect(candidate, address->ai_addr, address->ai_addrlen) == 0) {
            socket_ = candidate;
            break;
        }
        ::close(candidate);
    }
    freeaddrinfo(addresses);

    if (socket_ < 0 || !send_payload(encode_hello(token_))) {
        disconnect();
        return false;
    }
    return true;
}

bool Client::send_payload(const std::vector<std::uint8_t>& payload) {
    if (payload.size() > kMaximumPacketSize) {
        return false;
    }
    const auto bytes = frame_packet(payload);
    if (recording_.is_open()) {
        recording_.write(
            reinterpret_cast<const char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()));
        return recording_.good();
    }
    if (socket_ < 0) {
        return false;
    }
    std::size_t sent = 0;
    while (sent < bytes.size()) {
        const auto result = ::send(socket_, bytes.data() + sent,
                                   bytes.size() - sent, send_flags());
        if (result > 0) {
            sent += static_cast<std::size_t>(result);
            continue;
        }
        if (result < 0 && errno == EINTR) {
            continue;
        }
        disconnect();
        return false;
    }
    return true;
}

bool Client::send_frame(const DisplayFrame& frame) {
    if (completed_ || !connect_if_needed()) {
        return false;
    }
    send_source_if_needed(frame.source);
    for (const auto& widget : frame.widgets) {
        send_source_if_needed(widget.source);
    }
    return send_payload(encode_frame(frame));
}

void Client::send_source_if_needed(const SourceLocation& source) {
    if (source.file.empty() || sent_sources_.count(source.file) != 0) {
        return;
    }
    sent_sources_.insert(source.file);

    std::ifstream input(source.file, std::ios::binary);
    std::ostringstream contents;
    if (input) {
        contents << input.rdbuf();
    }
    (void)send_payload(encode_source({source.file, contents.str()}));
}

void Client::complete() {
    if (completed_) {
        return;
    }
    completed_ = true;
    if (socket_ >= 0 || recording_.is_open()) {
        send_payload(encode_complete());
        recording_.flush();
    }
}

void Client::disconnect() {
    if (socket_ >= 0) {
        ::close(socket_);
        socket_ = -1;
    }
    if (recording_.is_open()) {
        recording_.close();
    }
}

bool enabled() {
    return Client::instance().configured();
}

} // namespace live
} // namespace edulcni
