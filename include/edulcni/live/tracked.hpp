#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

#include "edulcni/live/adapters.hpp"

namespace edulcni {
namespace live {

template <typename T>
class TrackedPosition {
public:
    TrackedPosition(std::string name,
                    std::string target_id,
                    T initial,
                    std::function<void()> refresh,
                    const char* file,
                    std::uint32_t line)
        : name_(std::move(name)),
          target_id_(std::move(target_id)),
          value_(std::move(initial)),
          refresh_(std::move(refresh)),
          file_(file == nullptr ? "" : file),
          line_(line) {
        publish();
    }

    ~TrackedPosition() {
        if (active_) {
            remove_marker(target_id_, name_);
        }
    }

    TrackedPosition(const TrackedPosition&) = delete;
    TrackedPosition& operator=(const TrackedPosition&) = delete;

    TrackedPosition(TrackedPosition&& other) noexcept
        : name_(std::move(other.name_)),
          target_id_(std::move(other.target_id_)),
          value_(std::move(other.value_)),
          refresh_(std::move(other.refresh_)),
          file_(std::move(other.file_)),
          line_(other.line_),
          active_(other.active_) {
        other.active_ = false;
    }

    operator T() const {
        return value_;
    }

    TrackedPosition& operator=(T next) {
        value_ = std::move(next);
        publish();
        return *this;
    }

    template <typename U = T,
              std::enable_if_t<std::is_arithmetic<U>::value, int> = 0>
    TrackedPosition& operator++() {
        ++value_;
        publish();
        return *this;
    }

    template <typename U = T,
              std::enable_if_t<std::is_arithmetic<U>::value, int> = 0>
    T operator++(int) {
        T previous = value_;
        ++(*this);
        return previous;
    }

    template <typename U = T,
              std::enable_if_t<std::is_arithmetic<U>::value, int> = 0>
    TrackedPosition& operator--() {
        --value_;
        publish();
        return *this;
    }

    template <typename U = T,
              std::enable_if_t<std::is_arithmetic<U>::value, int> = 0>
    T operator--(int) {
        T previous = value_;
        --(*this);
        return previous;
    }

#define EDULCNI_TRACKED_COMPOUND(symbol)                                     \
    template <typename U = T,                                                 \
              std::enable_if_t<std::is_arithmetic<U>::value, int> = 0>       \
    TrackedPosition& operator symbol(T operand) {                             \
        value_ symbol operand;                                                \
        publish();                                                            \
        return *this;                                                         \
    }

    EDULCNI_TRACKED_COMPOUND(+=)
    EDULCNI_TRACKED_COMPOUND(-=)
    EDULCNI_TRACKED_COMPOUND(*=)
    EDULCNI_TRACKED_COMPOUND(/=)
    EDULCNI_TRACKED_COMPOUND(%=)
    EDULCNI_TRACKED_COMPOUND(&=)
    EDULCNI_TRACKED_COMPOUND(|=)
    EDULCNI_TRACKED_COMPOUND(^=)
    EDULCNI_TRACKED_COMPOUND(<<=)
    EDULCNI_TRACKED_COMPOUND(>>=)

#undef EDULCNI_TRACKED_COMPOUND

private:
    void publish() {
        SourceScope source(file_.c_str(), line_, name_.c_str());
        refresh_();
        set_marker(target_id_, name_, value_);
        step(name_ + " = " + detail::display_value(value_));
    }

    std::string name_;
    std::string target_id_;
    T value_;
    std::function<void()> refresh_;
    std::string file_;
    std::uint32_t line_ = 0;
    bool active_ = true;
};

template <typename Object, typename T>
auto make_tracked_position(const char* name,
                           const char* target_id,
                           const Object& object,
                           T initial,
                           const char* file,
                           std::uint32_t line) {
    const std::string id = target_id == nullptr ? "" : target_id;
    return TrackedPosition<T>(
        name == nullptr ? "" : name,
        id,
        std::move(initial),
        [&object, id] { visualize(id, object); },
        file,
        line);
}

} // namespace live
} // namespace edulcni
