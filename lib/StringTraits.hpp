#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <concepts>
#include <string_view>
#include <string>
#include <system_error>
#include <utility>
#include <cstdint>

#include "lib/Result.hpp"

namespace ArgumentParser {

template<typename ItBeg, typename ItEnd>
bool IsValidArgName(ItBeg b, ItEnd e) {
    return std::all_of(b, e, [](char c) {
        return std::isgraph(static_cast<unsigned char>(c));
    });
}

inline bool IsValidShortName(char c) {
    return std::isgraph(static_cast<unsigned char>(c)) && !std::isdigit(static_cast<unsigned char>(c));
}

template<typename T>
struct FromStringTrait {
    Result<T, std::string> operator()(std::string_view str);
};

template<std::integral T>
struct FromStringTrait<T> {
    Result<T, std::string> operator()(std::string_view str) {
        T result = 0;
        auto parse_res = std::from_chars(str.begin(), str.end(), result);

        if (parse_res.ec == std::errc() && parse_res.ptr == str.end()) {
            return result;
        } else if (parse_res.ec == std::errc()) {
            return Unexpected<std::string>("Something mysterious happened");
        }
        return Unexpected(std::make_error_code(parse_res.ec).message());
    }
};

template<>
struct FromStringTrait<std::string> {
    Result<std::string, std::string> operator()(std::string_view str) {
        std::string result{str.begin(), str.end()};
        return result;
    }
};

template<>
struct FromStringTrait<bool> {
    Result<bool, std::string> operator()(std::string_view) {
        return true;
    }
};


template<typename T>
struct ToStringTrait {
    Result<std::string, std::string> operator()(T const& val);
};

template<std::integral T>
struct ToStringTrait<T> {
    Result<std::string, std::string> operator()(T val) {
        constexpr size_t kBufSize = 30;
        char place[kBufSize];
        auto parse_res = std::to_chars(place, place + kBufSize, val);

        if (parse_res.ec == std::errc() && parse_res.ptr == place + kBufSize) {
            return std::string(place, place + kBufSize);
        }
        return Unexpected(std::make_error_code(parse_res.ec).message());
    }
};

template<>
struct ToStringTrait<bool> {
    Result<std::string, std::string> operator()(bool val) {
        return std::string(val ? "true" : "false");
    }
};

template<>
struct ToStringTrait<std::string> {
    Result<std::string, std::string> operator()(std::string const& val) {
        return val;
    }
};

template<typename T>
struct ClassName {
    constexpr std::string operator()();
};

#define ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(T) \
    template<> \
    constexpr std::string ClassName<T>::operator()() { \
        return #T; \
    }

ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(std::string)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(int64_t)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(int32_t)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(int16_t)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(char)
ARGPARSER_MAKE_CLASS_NAME_FUNCTOR(bool)

}
