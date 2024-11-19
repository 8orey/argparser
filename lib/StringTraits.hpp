#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <concepts>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <system_error>

namespace ArgumentParser {

template <typename ItBeg, typename ItEnd>
bool IsValidArgName(ItBeg b, ItEnd e) {
    return std::all_of(b, e, [](char c) { return std::isgraph(static_cast<unsigned char>(c)); });
}

inline bool IsValidShortName(char c) {
    return c != '-' && std::isgraph(static_cast<unsigned char>(c)) && !std::isdigit(static_cast<unsigned char>(c));
}

template <typename T>
struct FromStringTrait {
    std::expected<T, std::string> operator()(std::string_view str);
};

template <std::integral T>
struct FromStringTrait<T> {
    std::expected<T, std::string> operator()(std::string_view str) {
        T res{};
        auto parse_res = std::from_chars(str.begin(), str.end(), res);

        if (parse_res.ec == std::errc() && parse_res.ptr == str.end()) {
            return res;
        } else if (parse_res.ec == std::errc()) {
            return std::unexpected("Something mysterious happened");
        }
        return std::unexpected(std::make_error_code(parse_res.ec).message());
    }
};

template <>
struct FromStringTrait<std::string> {
    std::expected<std::string, std::string> operator()(std::string_view str) {
        return std::string{str.begin(), str.end()};
    }
};

template <>
struct FromStringTrait<bool> {
    std::expected<bool, std::string> operator()(std::string_view) { return true; }
};

template <typename T>
struct ToStringTrait {
    std::expected<std::string, std::string> operator()(T const& val);
};

template <std::integral T>
struct ToStringTrait<T> {
    std::expected<std::string, std::string> operator()(T val) {
        constexpr size_t kBufSize = 30;
        char place[kBufSize];
        std::fill(place, place + kBufSize, '\0');
        auto parse_res = std::to_chars(place, place + kBufSize, val);

        if (parse_res.ec == std::errc()) {
            return std::string(place);
        }
        return std::unexpected(std::make_error_code(parse_res.ec).message());
    }
};

template <>
struct ToStringTrait<bool> {
    std::expected<std::string, std::string> operator()(bool val) { return std::string(val ? "true" : "false"); }
};

template <>
struct ToStringTrait<std::string> {
    std::expected<std::string, std::string> operator()(std::string const& val) { return val; }
};

template <typename T>
struct ClassName {
    constexpr std::string operator()();
};

#define ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(T)           \
    template <>                                        \
    constexpr std::string ClassName<T>::operator()() { \
        return #T;                                     \
    }

ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(std::string)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(int64_t)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(int32_t)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(int16_t)

ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(uint64_t)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(uint32_t)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(uint16_t)

ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(char)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(bool)


#undef ARGPARSER_MAKE_CLASS_NAME_FUNCTOR

}  // namespace ArgumentParser
