#pragma once

#include <memory>
#include <iostream>
#include <stdexcept>
#include <string>
#include <optional>
#include <variant>
#include <vector>
#include <expected>

#include "lib/Result.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/FromString.hpp"

namespace ArgumentParser {

class AbstractArgument {
public:
    AbstractArgument(char c, std::string name, std::string description = ""):
        short_name(c), full_name(name), description(description)
    {}
    AbstractArgument(std::string name, std::string description = ""):
        short_name(std::nullopt), full_name(name), description(description)
    {}
    AbstractArgument(std::optional<char> c, std::string name, std::string description = ""):
        short_name(c), full_name(name), description(description)
    {}

    virtual ~AbstractArgument() = default;

    bool HaveShortName() const { return short_name.has_value(); }
    char GetShortName() const { return short_name.value(); }
    std::string const& GetName() const { return full_name; }
    std::string const& GetDescription() const { return description; }

    virtual bool IsPositional() const = 0;
    virtual bool IsRequired() const = 0;
    virtual bool IsMultiple() const = 0;
    virtual bool Parsed() = 0;
    virtual Result<size_t, std::string> Parse(std::vector<std::string> const& context, size_t index) = 0;
private:
    std::optional<char> short_name;
    std::string full_name;
    std::string description;
};


template<typename T>
class Argument: public AbstractArgument {
public:
    Argument(std::optional<char> c, std::string full_name, std::string description):
        AbstractArgument(c, full_name, description)
    {}

    static Result<std::shared_ptr<AbstractArgument>, std::string> FromConfig(BuilderConfig<T> const& config) {
        std::shared_ptr<Argument<T>> arg = make_shared<Argument<T>>(config.shortname, config.full_name, config.description);
        arg->default_value = config.default_value;
        arg->positional = config.positional;
        arg->min_value = config.min_value;

        if (!config.min_value) {
            if (config.place) {
                arg->place = std::get<T*>(config.place.value());
            } else {
                arg->place = T();
            }
            if (config.default_value) {
                arg->parsed = true;
                arg->GetValue() = *config.default_value;
            }
        } else {
            if (config.place) {
                arg->place = std::get<std::vector<T>*>(config.place.value());
            } else {
                arg->place = std::vector<T>();
            }
        }

        return std::dynamic_pointer_cast<AbstractArgument>(arg);
    }

    bool IsPositional() const override {
        return positional;
    }

    bool IsMultiple() const override {
        return min_value.has_value();
    }

    bool IsRequired() const override {
        return !default_value.has_value();
    }

    bool Parsed() override {
        if (IsMultiple()) {
            return *min_value <= GetValues().size();
        }
        return true;
    }

    Result<size_t, std::string> Parse(std::vector<std::string> const& context, size_t index) override {
        if (IsPositional()) {
            auto res = ParsePositional(context, index);
            if (res) {
                return index + 1;
            }
            return Unexpected(res.Error());
        }

        size_t eq_ind = context[index].find('=');
        if (eq_ind != std::string::npos) {
            std::string_view view(context[index].begin() + eq_ind + 1, context[index].end());
            auto res = FromStringTrait<T>{}(view);
            if (res.HasValue()) {
                AddValue(res.Unwrap());
                return index + 1;
            }
            return Unexpected(res.Error());
        }

        auto res = ParsePositional(context, index + 1);

        if (res.HasValue()) {
            return index + 2;
        }
        return Unexpected(res.Error());
    }

    T& GetValue() {
        if (std::holds_alternative<T>(place)) {
            return std::get<T>(place);
        }
        if (std::holds_alternative<T*>(place)) {
            return *std::get<T*>(place);
        }
        throw std::runtime_error("Argument doesn't represent value: " + GetName());
    }

    std::vector<T>& GetValues() {
        if (std::holds_alternative<std::vector<T>>(place)) {
            return std::get<std::vector<T>>(place);
        }
        if (std::holds_alternative<std::vector<T>*>(place)) {
            return *std::get<std::vector<T>*>(place);
        }
        throw std::runtime_error("Argument doesn't represent values: " + GetName());
    }

private:
    Result<void, std::string> ParsePositional(std::vector<std::string> const& context, size_t index) {
        if (index >= context.size()) {
            return Unexpected<std::string>("Index out of range: " + GetName());
        }
        auto res = FromStringTrait<T>{}(context[index]);

        if (res.HasValue()) {
            AddValue(res.Unwrap());
            return ArgumentParser::Okay;
        }
        return Unexpected(res.Error());
    }

    void AddValue(T const& value) {
        if (IsMultiple()) {
            GetValues().push_back(value);
            parsed = GetValues().size() >= *min_value;
        } else {
            GetValue() = value;
            parsed = true;
        }
    }

    bool positional{};
    std::optional<T> default_value;
    std::optional<size_t> min_value;
    std::variant<T, std::vector<T>, T*, std::vector<T>*> place;
    bool parsed;
};

template<>
class Argument<bool>: public AbstractArgument {
public:
    Argument(std::optional<char> c, std::string full_name, std::string description):
        AbstractArgument(c, full_name, description), parsed(false)
    {}

    static Result<std::shared_ptr<AbstractArgument>, std::string> FromConfig(BuilderConfig<bool> const& config) {
        std::shared_ptr<Argument<bool>> arg = make_shared<Argument<bool>>(config.shortname, config.full_name, config.description);
        if (config.place.has_value()) {
            arg->place = config.place.value();
            *std::get<bool*>(arg->place) = config.default_value;
        } else { // Create custom
            arg->place = bool(); // Single argument
            std::get<bool>(arg->place) = config.default_value;
        }
        return std::dynamic_pointer_cast<AbstractArgument>(arg);
    }

    bool IsPositional() const override {
        return false;
    }

    bool IsMultiple() const override {
        return false;
    }

    bool IsRequired() const override {
        return false;
    }

    bool Parsed() override {
        return true;
    }

    Result<size_t, std::string> Parse(std::vector<std::string> const& context, size_t index) override {
        bool& new_place = (std::holds_alternative<bool>(place) ?
                    std::get<bool>(place) :
                    *std::get<bool*>(place));
        new_place = true;
        parsed = true;
        return index + 1;
    };

    bool& GetValue() {
        if (std::holds_alternative<bool>(place)) {
            return std::get<bool>(place);
        }
        if (std::holds_alternative<bool*>(place)) {
            return *std::get<bool*>(place);
        }
        throw std::runtime_error("Argument doesn't represent value: " + GetName());
    }

private:
    std::variant<bool, bool*> place;
    bool parsed;
};


} // namespace ArgumentParser
