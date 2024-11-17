#pragma once

#include <cstdlib>
#include <format>
#include <iostream>
#include <sstream>
#include <string>
#include <optional>
#include <variant>
#include <vector>
#include <memory>
#include <vector>

#include "lib/Result.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/StringTraits.hpp"
#include "lib/StringTraits.hpp"

namespace ArgumentParser {

class IArgument {
public:
    virtual ~IArgument() = default;

    virtual bool HaveShortName() const = 0;
    virtual char GetShortName() const = 0;
    virtual std::string_view const& GetName() const = 0;
    virtual std::string_view const& GetDescription() const = 0;
    virtual std::string GetFullDescription() = 0;

    virtual bool IsPositional() const = 0;
    virtual bool IsMultiple() const = 0;
    virtual bool IsRequired() const = 0;

    virtual Result<void, std::string> Parsed() = 0;
    virtual Result<size_t, std::string> Parse(std::span<const std::string> context, size_t index) = 0;
};

class ArgumentHeader: public IArgument {
public:
    ArgumentHeader(std::optional<char> short_name, std::string_view full_name, std::string_view description):
        short_name(short_name), full_name(full_name), description(description)
    {}
    virtual ~ArgumentHeader() = default;
    bool HaveShortName() const override { return short_name.has_value(); }
    char GetShortName() const override { return short_name.value(); }
    std::string_view const& GetName() const override { return full_name; }
    std::string_view const& GetDescription() const override { return description; }
private:
    std::optional<char> short_name;
    std::string_view full_name;
    std::string_view description;
};


template<typename T>
class Argument: public ArgumentHeader {
public:
    explicit Argument(BuilderConfig<T> const& config):
        ArgumentHeader(
            config.short_name,
            config.full_name,
            config.description
        ),
        positional(config.positional),
        default_value(config.default_value),
        min_value(config.min_value)
    {
        if (!config.min_value) {
            if (config.place) {
                place = std::get<T*>(config.place.value());
            } else {
                place = T();
            }
            if (config.default_value) {
                parsed = true;
                GetValue() = *config.default_value;
            }
        } else {
            if (config.place) {
                place = std::get<std::vector<T>*>(config.place.value());
            } else {
                place = std::vector<T>();
            }
        }
    }

    std::string GetFullDescription() override {
        std::ostringstream sbuilder;
        sbuilder << (HaveShortName() ? std::format("-{}, ", GetShortName()) : "    ");
        sbuilder << std::format("--{}=<{}>, ", GetName(), ClassName<T>{}());
        sbuilder << GetDescription();

        sbuilder << " [";
        if (IsMultiple()) sbuilder << "repeated, min-count=" << *min_value << ", ";
        if (IsPositional()) sbuilder << "positional, ";
        if (IsRequired()) sbuilder << "required, ";
        if (default_value) sbuilder << "default=" << ToStringTrait<T>{}(*default_value);
        sbuilder << "]";

        auto res = sbuilder.str();
        if (res.ends_with(", ]")) {
            for (int i = 0; i < 3; ++i) {
                res.pop_back();
            }
            res.push_back(']');
        } else if (res.ends_with("[]")) {
            res.pop_back();
            res.pop_back();
        }
        return res;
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

    Result<void, std::string> Parsed() override {
        if (IsMultiple() && *min_value > GetValues().size()) {
            return Unexpected<std::string>("Not enough values name: " + std::string(GetName()));
        }
        if (IsRequired() && !parsed) {
            return Unexpected<std::string>("No required argument name: " + std::string(GetName()));
        }
        return ArgumentParser::Okay;
    }

    Result<size_t, std::string> Parse(std::span<const std::string> context, size_t index) override {
        if (IsPositional()) {
            auto res = ParsePositional(context, index);
            if (res) {
                parsed = true;
                return index + 1;
            }
            return Unexpected<std::string>(res.Error());
        }

        size_t eq_ind = context[index].find('=');
        if (eq_ind != std::string_view::npos) {
            std::string_view view(context[index].begin() + eq_ind + 1, context[index].end());
            auto res = FromStringTrait<T>{}(view);
            if (res.HasValue()) {
                parsed = true;
                AddValue(res.Unwrap());
                return index + 1;
            }
            return Unexpected<std::string>(res.Error());
        }

        auto res = ParsePositional(context, index + 1);

        if (res.HasValue()) {
            parsed = true;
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
        throw std::runtime_error("Argument doesn't represent value: " + std::string(GetName()));
    }

    std::vector<T>& GetValues() {
        if (std::holds_alternative<std::vector<T>>(place)) {
            return std::get<std::vector<T>>(place);
        }
        if (std::holds_alternative<std::vector<T>*>(place)) {
            return *std::get<std::vector<T>*>(place);
        }
        throw std::runtime_error("Argument doesn't represent values: " + std::string(GetName()));
    }

private:
    Result<void, std::string> ParsePositional(std::span<const std::string> context, size_t index) {
        if (index >= context.size()) {
            return Unexpected<std::string>("Index out of range: " + std::string(GetName()));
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

    bool positional;
    std::optional<T> default_value;
    std::optional<size_t> min_value;
    std::variant<T, std::vector<T>, T*, std::vector<T>*> place;
    bool parsed;
};

template<>
class Argument<bool>: public ArgumentHeader {
public:
    explicit Argument(BuilderConfig<bool> const& config):
        ArgumentHeader(
            config.short_name,
            config.full_name,
            config.description
        ),
        parsed(false)
    {
        if (config.place.has_value()) {
            place = config.place.value();
            *std::get<bool*>(place) = config.default_value;
        } else { // Create custom
            place = bool(); // Single argument
            std::get<bool>(place) = config.default_value;
        }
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

    Result<void, std::string> Parsed() override {
        return ArgumentParser::Okay;
    }

    Result<size_t, std::string> Parse(std::span<const std::string>, size_t index) override {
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
        throw std::runtime_error("Argument doesn't represent value: " + std::string(GetName()));
    }

    std::string GetFullDescription() override {
        std::ostringstream res;
        if (HaveShortName()) {
            res << std::format("-{}, ", GetShortName());
        } else {
            res << "    ";
        }
        res << std::format("--{}, ", GetName());
        res << GetDescription();
        return res.str();
    }
private:
    std::variant<bool, bool*> place;
    bool parsed;
};


} // namespace ArgumentParser
