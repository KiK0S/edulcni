#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "frame_source.hpp"

namespace edulcni {
namespace viewer {

class LiveServer final : public FrameSource {
public:
    LiveServer() = default;
    ~LiveServer();

    LiveServer(const LiveServer&) = delete;
    LiveServer& operator=(const LiveServer&) = delete;

    bool listen(const std::string& address,
                std::uint16_t requested_port,
                std::string token,
                std::string& error);
    void poll(std::vector<live::DisplayFrame>& received_frames,
              std::vector<live::SourceDocument>& received_sources) override;

    std::uint16_t port() const { return port_; }
    bool connected() const { return authenticated_; }
    bool completed() const { return completed_; }
    const std::string& status() const { return status_; }

private:
    void accept_client();
    void read_client(std::vector<live::DisplayFrame>& received_frames,
                     std::vector<live::SourceDocument>& received_sources);
    void parse_packets(std::vector<live::DisplayFrame>& received_frames,
                       std::vector<live::SourceDocument>& received_sources);
    void close_client();

    int listen_socket_ = -1;
    int client_socket_ = -1;
    std::uint16_t port_ = 0;
    std::string token_;
    std::string status_ = "waiting for producer";
    std::vector<std::uint8_t> receive_buffer_;
    bool authenticated_ = false;
    bool completed_ = false;
};

} // namespace viewer
} // namespace edulcni
