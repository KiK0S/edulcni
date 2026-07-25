#pragma once

#include <atomic>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "edulcni/live/adapters.hpp"
#include "edulcni/live/source.hpp"

namespace edulcni {
namespace debug {
namespace detail {

inline std::uint64_t next_event_number() {
    static std::atomic<std::uint64_t> event_number{0};
    return ++event_number;
}

inline std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

inline std::vector<std::string> split_names(const std::string& names) {
    std::vector<std::string> result;
    std::size_t start = 0;
    int nesting = 0;
    for (std::size_t index = 0; index < names.size(); ++index) {
        const char character = names[index];
        if (character == '(' || character == '[' || character == '{') {
            ++nesting;
        } else if (character == ')' || character == ']' || character == '}') {
            --nesting;
        } else if (character == ',' && nesting == 0) {
            result.push_back(trim(names.substr(start, index - start)));
            start = index + 1;
        }
    }
    result.push_back(trim(names.substr(start)));
    return result;
}

template <typename... Values>
std::string format_values(const std::string& names, const Values&... values) {
    const auto split = split_names(names);
    const std::vector<std::string> rendered{
        live::detail::display_value(values)...};

    std::ostringstream output;
    for (std::size_t index = 0; index < rendered.size(); ++index) {
        if (index != 0) {
            output << ' ';
        }
        if (index < split.size() && !split[index].empty()) {
            output << split[index] << '=';
        }
        output << rendered[index];
    }
    return output.str();
}

inline void trace(const char* operation,
                  const std::string& names,
                  const std::string& values,
                  const char* file,
                  std::uint32_t line) {
    const auto event_number = next_event_number();
    std::cerr << '[' << event_number << "] "
              << (file == nullptr ? "" : file) << ':' << line
              << " | " << operation << " | " << values << '\n';

    live::SourceScope source(file, line, names.c_str());
    live::value(std::string(operation) + ": " + names, values);
}

} // namespace detail

template <typename... Values>
void var(const char* names,
         const char* file,
         std::uint32_t line,
         const Values&... values) {
    const std::string name_list = names == nullptr ? "" : names;
    detail::trace(
        "var", name_list, detail::format_values(name_list, values...),
        file, line);
}

template <typename... Values>
std::istream& read(std::istream& input,
                   const char* names,
                   const char* file,
                   std::uint32_t line,
                   Values&... values) {
    (input >> ... >> values);
    const std::string name_list = names == nullptr ? "" : names;
    detail::trace(
        "read", name_list,
        input ? detail::format_values(name_list, values...) : "<failed>",
        file, line);
    return input;
}

template <typename... Values>
std::ostream& write(std::ostream& output,
                    const char* names,
                    const char* file,
                    std::uint32_t line,
                    const Values&... values) {
    std::size_t index = 0;
    ((output << (index++ == 0 ? "" : " ") << values), ...);
    output << '\n';

    const std::string name_list = names == nullptr ? "" : names;
    detail::trace(
        "write", name_list, detail::format_values(name_list, values...),
        file, line);
    return output;
}

} // namespace debug
} // namespace edulcni
