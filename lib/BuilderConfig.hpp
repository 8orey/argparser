#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace ArgumentParser {

template<typename T>
struct BuilderConfig {
    BuilderConfig() = default;

    std::optional<char> short_name;
    std::string_view full_name;
    std::string_view description;

    bool positional{};
    std::optional<T> default_value;
    std::optional<size_t> min_value;
    std::optional<std::variant<T*, std::vector<T>*>> place;
};

template<>
struct BuilderConfig<bool> {
    BuilderConfig() = default;

    std::optional<char> short_name;
    std::string_view full_name;
    std::string_view description;

    std::optional<bool*> place;
    bool default_value{};
};

} // namespace ArgumentParser
