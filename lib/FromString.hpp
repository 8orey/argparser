#pragma once

#include <charconv>
#include <concepts>
#include <string_view>
#include <string>
#include <system_error>
#include <utility>

#include "lib/Result.hpp"

namespace ArgumentParser {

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
        }
        switch (parse_res.ec) {
            case std::errc::invalid_argument:
                return Unexpected<std::string>("Non digits characters in argument");
            case std::errc::result_out_of_range:
                return Unexpected<std::string>("Out of range integral type");
            default:
                return Unexpected<std::string>("Non digits characters in argument, or something mysterious");
        }
        std::unreachable();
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


}
