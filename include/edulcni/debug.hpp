#pragma once

#include <atomic>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <type_traits>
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

template <typename T, typename = void>
struct is_range : std::false_type {};

template <typename T>
struct is_range<T, std::void_t<
    decltype(std::begin(std::declval<T&>())),
    decltype(std::end(std::declval<T&>()))>>
    : std::bool_constant<!std::is_same_v<std::decay_t<T>, std::string>> {};

template <typename T, typename = void>
struct is_iterator : std::false_type {};

template <typename T>
struct is_iterator<T, std::void_t<
    typename std::iterator_traits<T>::iterator_category>> : std::true_type {};

template <typename T>
std::string render_value(const T& value) {
    if constexpr (is_range<T>::value) {
        std::ostringstream output;
        output << '[';
        std::size_t index = 0;
        for (const auto& element : value) {
            output << (index++ == 0 ? "" : " ") << render_value(element);
        }
        output << ']';
        return output.str();
    } else {
        return live::detail::display_value(value);
    }
}

template <typename Iterator>
std::string render_range(Iterator first, Iterator last) {
    std::ostringstream output;
    output << '[';
    std::size_t index = 0;
    for (; first != last; ++first) {
        output << (index++ == 0 ? "" : " ") << render_value(*first);
    }
    output << ']';
    return output.str();
}

inline std::string name_at(const std::vector<std::string>& names,
                           std::size_t index) {
    return index < names.size() ? names[index] : "";
}

template <typename... Values>
std::string format_values(const std::string& names, const Values&... values) {
    const auto split = split_names(names);
    const std::vector<std::string> rendered{render_value(values)...};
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
}

template <typename T>
void visualize_one(const std::string& name,
                   const T& value,
                   const char* file,
                   std::uint32_t line) {
    live::SourceScope source(file, line, name.c_str());
    if constexpr (is_range<T>::value) {
        std::vector<std::string> rendered;
        for (const auto& element : value) {
            rendered.push_back(render_value(element));
        }
        live::array(name, rendered);
    } else {
        live::value(name, value);
    }
}

template <typename Iterator>
void visualize_range(const std::string& name,
                     Iterator first,
                     Iterator last,
                     const char* file,
                     std::uint32_t line) {
    live::SourceScope source(file, line, name.c_str());
    std::vector<std::string> rendered;
    for (; first != last; ++first) {
        rendered.push_back(render_value(*first));
    }
    live::array(name, rendered);
}

template <typename... Values>
void visualize_values(const std::string& names,
                      const char* file,
                      std::uint32_t line,
                      const Values&... values) {
    const auto split = split_names(names);
    std::size_t index = 0;
    (visualize_one(name_at(split, index++), values, file, line), ...);
}

template <typename T>
void read_one(std::istream& input, T& value) {
    if constexpr (is_range<T>::value) {
        for (auto& element : value) {
            input >> element;
        }
    } else {
        input >> value;
    }
}

template <typename T>
void write_one(std::ostream& output, bool& first, const T& value) {
    if constexpr (is_range<T>::value) {
        for (const auto& element : value) {
            write_one(output, first, element);
        }
    } else {
        output << (first ? "" : " ") << value;
        first = false;
    }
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
    detail::visualize_values(name_list, file, line, values...);
}

template <typename Iterator,
          std::enable_if_t<detail::is_iterator<Iterator>::value, int> = 0>
void var(const char* names,
         const char* file,
         std::uint32_t line,
         Iterator first,
         Iterator last) {
    const std::string name_list = names == nullptr ? "" : names;
    detail::trace(
        "var", name_list, name_list + '=' + detail::render_range(first, last),
        file, line);
    detail::visualize_range(name_list, first, last, file, line);
}

template <typename... Values>
std::istream& read(std::istream& input,
                   const char* names,
                   const char* file,
                   std::uint32_t line,
                   Values&... values) {
    (detail::read_one(input, values), ...);
    const std::string name_list = names == nullptr ? "" : names;
    detail::trace(
        "read", name_list,
        input ? detail::format_values(name_list, values...) : "<failed>",
        file, line);
    detail::visualize_values(name_list, file, line, values...);
    return input;
}

template <typename Iterator,
          std::enable_if_t<detail::is_iterator<Iterator>::value, int> = 0>
std::istream& read(std::istream& input,
                   const char* names,
                   const char* file,
                   std::uint32_t line,
                   Iterator first,
                   Iterator last) {
    const std::string name_list = names == nullptr ? "" : names;
    for (auto iterator = first; iterator != last && input; ++iterator) {
        input >> *iterator;
    }
    detail::trace(
        "read", name_list,
        input ? name_list + '=' + detail::render_range(first, last) : "<failed>",
        file, line);
    detail::visualize_range(name_list, first, last, file, line);
    return input;
}

template <typename... Values>
std::ostream& write(std::ostream& output,
                    const char* names,
                    const char* file,
                    std::uint32_t line,
                    const Values&... values) {
    bool first = true;
    (detail::write_one(output, first, values), ...);
    output << '\n';

    const std::string name_list = names == nullptr ? "" : names;
    detail::trace(
        "write", name_list, detail::format_values(name_list, values...),
        file, line);
    detail::visualize_values(name_list, file, line, values...);
    return output;
}

template <typename Iterator,
          std::enable_if_t<detail::is_iterator<Iterator>::value, int> = 0>
std::ostream& write(std::ostream& output,
                    const char* names,
                    const char* file,
                    std::uint32_t line,
                    Iterator first,
                    Iterator last) {
    bool first_value = true;
    for (auto iterator = first; iterator != last; ++iterator) {
        detail::write_one(output, first_value, *iterator);
    }
    output << '\n';

    const std::string name_list = names == nullptr ? "" : names;
    detail::trace(
        "write", name_list, name_list + '=' + detail::render_range(first, last),
        file, line);
    detail::visualize_range(name_list, first, last, file, line);
    return output;
}

} // namespace debug
} // namespace edulcni
