#pragma once

#include <fstream>
#include <string>
#include <unordered_set>

#include "edulcni/live/display_frame.hpp"

namespace edulcni {
namespace live {

class Client {
public:
    static Client& instance();

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    bool configured() const;
    bool send_frame(const DisplayFrame& frame);
    void complete();

private:
    Client();
    ~Client();

    bool connect_if_needed();
    bool send_payload(const std::vector<std::uint8_t>& payload);
    void send_source_if_needed(const SourceLocation& source);
    void disconnect();

    std::string host_;
    std::string token_;
    std::string recording_path_;
    std::ofstream recording_;
    int port_ = 0;
    int socket_ = -1;
    bool attempted_connection_ = false;
    bool completed_ = false;
    std::unordered_set<std::string> sent_sources_;
};

bool enabled();

} // namespace live
} // namespace edulcni
