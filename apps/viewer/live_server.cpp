#include "live_server.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "edulcni/live/protocol.hpp"

namespace edulcni {
namespace viewer {
namespace {

bool make_nonblocking(int socket) {
    const int flags = fcntl(socket, F_GETFL, 0);
    return flags >= 0 && fcntl(socket, F_SETFL, flags | O_NONBLOCK) == 0;
}

std::uint32_t packet_size(const std::vector<std::uint8_t>& buffer) {
    std::uint32_t size = 0;
    std::memcpy(&size, buffer.data(), sizeof(size));
    return size;
}

} // namespace

LiveServer::~LiveServer() {
    close_client();
    if (listen_socket_ >= 0) {
        ::close(listen_socket_);
    }
}

bool LiveServer::listen(const std::string& address,
                        std::uint16_t requested_port,
                        std::string token,
                        std::string& error) {
    token_ = std::move(token);
    listen_socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listen_socket_ < 0) {
        error = "could not create listening socket";
        return false;
    }
    const int reuse = 1;
    setsockopt(listen_socket_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in endpoint{};
    endpoint.sin_family = AF_INET;
    endpoint.sin_port = htons(requested_port);
    if (inet_pton(AF_INET, address.c_str(), &endpoint.sin_addr) != 1) {
        error = "--listen must be an IPv4 address";
        return false;
    }
    if (::bind(listen_socket_, reinterpret_cast<sockaddr*>(&endpoint),
               sizeof(endpoint)) != 0 ||
        ::listen(listen_socket_, 1) != 0 ||
        !make_nonblocking(listen_socket_)) {
        error = "could not bind listening socket";
        return false;
    }

    socklen_t endpoint_size = sizeof(endpoint);
    if (getsockname(listen_socket_, reinterpret_cast<sockaddr*>(&endpoint),
                    &endpoint_size) != 0) {
        error = "could not read listening port";
        return false;
    }
    port_ = ntohs(endpoint.sin_port);
    return true;
}

void LiveServer::poll(
    std::vector<live::DisplayFrame>& received_frames,
    std::vector<live::SourceDocument>& received_sources) {
    if (completed_) {
        return;
    }
    if (client_socket_ < 0) {
        accept_client();
    }
    if (client_socket_ >= 0) {
        read_client(received_frames, received_sources);
    }
}

void LiveServer::accept_client() {
    sockaddr_in endpoint{};
    socklen_t endpoint_size = sizeof(endpoint);
    const int client = ::accept(listen_socket_,
                                reinterpret_cast<sockaddr*>(&endpoint),
                                &endpoint_size);
    if (client < 0) {
        return;
    }
    if (!make_nonblocking(client)) {
        ::close(client);
        status_ = "could not configure producer connection";
        completed_ = true;
        return;
    }
    client_socket_ = client;
    status_ = "authenticating producer";
}

void LiveServer::read_client(
    std::vector<live::DisplayFrame>& received_frames,
    std::vector<live::SourceDocument>& received_sources) {
    std::uint8_t buffer[64 * 1024];
    for (;;) {
        const auto count = ::recv(client_socket_, buffer, sizeof(buffer), 0);
        if (count > 0) {
            receive_buffer_.insert(receive_buffer_.end(), buffer, buffer + count);
            parse_packets(received_frames, received_sources);
            if (completed_) {
                return;
            }
            continue;
        }
        if (count == 0) {
            status_ = authenticated_ ? "producer disconnected" : "producer closed before authentication";
            completed_ = true;
            close_client();
            return;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            status_ = "producer connection failed";
            completed_ = true;
            close_client();
        }
        return;
    }
}

void LiveServer::parse_packets(
    std::vector<live::DisplayFrame>& received_frames,
    std::vector<live::SourceDocument>& received_sources) {
    while (receive_buffer_.size() >= sizeof(std::uint32_t)) {
        const std::uint32_t size = packet_size(receive_buffer_);
        if (size == 0 || size > live::kMaximumPacketSize) {
            status_ = "producer sent an invalid packet size";
            completed_ = true;
            close_client();
            return;
        }
        const std::size_t framed_size = sizeof(std::uint32_t) + size;
        if (receive_buffer_.size() < framed_size) {
            return;
        }

        std::vector<std::uint8_t> payload(
            receive_buffer_.begin() + sizeof(std::uint32_t),
            receive_buffer_.begin() + framed_size);
        receive_buffer_.erase(receive_buffer_.begin(),
                              receive_buffer_.begin() + framed_size);

        live::Packet packet;
        std::string error;
        if (!live::decode_packet(payload, packet, error)) {
            status_ = std::move(error);
            completed_ = true;
            close_client();
            return;
        }
        if (!authenticated_) {
            if (packet.kind != live::PacketKind::Hello || packet.token != token_) {
                status_ = "producer authentication failed";
                completed_ = true;
                close_client();
                return;
            }
            authenticated_ = true;
            status_ = "producer connected";
            continue;
        }

        if (packet.kind == live::PacketKind::Frame) {
            received_frames.push_back(std::move(packet.frame));
        } else if (packet.kind == live::PacketKind::Source) {
            received_sources.push_back(std::move(packet.source));
        } else if (packet.kind == live::PacketKind::Complete) {
            status_ = "producer completed";
            completed_ = true;
            close_client();
            return;
        } else {
            status_ = "unexpected producer packet";
            completed_ = true;
            close_client();
            return;
        }
    }
}

void LiveServer::close_client() {
    if (client_socket_ >= 0) {
        ::close(client_socket_);
        client_socket_ = -1;
    }
}

} // namespace viewer
} // namespace edulcni
