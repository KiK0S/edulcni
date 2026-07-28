#pragma once

#include <cstdint>
#include <string>

namespace edulcni {
namespace live {

struct SourceLocation {
    std::string file;
    std::uint32_t line = 0;
    std::string expression;

    bool empty() const {
        return file.empty() || line == 0;
    }
};

inline thread_local const SourceLocation* active_source_location = nullptr;

class SourceScope {
public:
    SourceScope(const char* file, std::uint32_t line, const char* expression)
        : location_{file == nullptr ? "" : file,
                    line,
                    expression == nullptr ? "" : expression},
          previous_(active_source_location) {
        active_source_location = &location_;
    }

    ~SourceScope() {
        active_source_location = previous_;
    }

    SourceScope(const SourceScope&) = delete;
    SourceScope& operator=(const SourceScope&) = delete;

private:
    SourceLocation location_;
    const SourceLocation* previous_ = nullptr;
};

inline SourceLocation current_source_location() {
    return active_source_location == nullptr
        ? SourceLocation{}
        : *active_source_location;
}

} // namespace live
} // namespace edulcni
