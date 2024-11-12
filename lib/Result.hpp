#pragma once

#include <concepts>
#include <variant>
#include <optional>

namespace ArgumentParser {

class Okay_t {};
static Okay_t Okay{};

template<typename E>
class Unexpected {
public:
    Unexpected(E const& error): error(error) {}
    E& Error() {return error;}
private:
    E error;
};

template <typename T, typename E>
requires (!std::same_as<T, Unexpected<E>>)
class Result {
public:
    Result(T value): body(value) {}
    Result(Unexpected<E> error): body(error) {};

    bool HasValue() const {
        return std::holds_alternative<T>(body);
    }

    T& Unwrap() {
        return std::get<T>(body);
    }

    E& Error() {
        return std::get<Unexpected<E>>(body).Error();
    }

    operator bool() const {
        return HasValue();
    }

private:
    std::variant<T, Unexpected<E>> body;
};

template <typename E>
class Result<void, E> {
public:
    Result(Okay_t): body(std::nullopt) {}
    Result(Unexpected<E> error): body(error) {};

    bool HasValue() const {
        return !body.has_value();
    }

    E& Error() {
        return body->Error();
    }

    operator bool() const {
        return HasValue();
    }

private:
    std::optional<Unexpected<E>> body;
};

} // namespace ArgumentParser
