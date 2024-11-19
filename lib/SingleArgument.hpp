#pragma once

#include <string>
#include <optional>
#include <variant>
#include <sstream>

#include "lib/BuilderConfig.hpp"
#include "lib/ArgumentBase.hpp"

namespace ArgumentParser {

template<typename T>
class SingleArgument: public ArgumentHeader {
public:
    explicit SingleArgument(BuilderConfig<T> const& config):
        ArgumentHeader(
            config.short_name,
            config.full_name,
            config.description
        ),
        positional(config.positional),
        default_value(config.default_value)
    {
        if (config.place) {
            place = std::get<T*>(config.place.value());
        } else {
            place = T();
        }
        if (config.default_value) {
            parsed = true;
            GetValue() = *config.default_value;
        }
    }

    std::string GetFullDescription() override {
        std::ostringstream sbuilder;
        sbuilder << (HaveShortName() ? std::format("-{}, ", GetShortName()) : "    ");
        sbuilder << std::format("--{}=<{}>, ", GetName(), ClassName<T>{}());
        sbuilder << GetDescription();

        sbuilder << " [";
        if (IsPositional()) sbuilder << "positional, ";
        if (IsRequired()) sbuilder << "required, ";
        if (default_value) sbuilder << "default=" << ToStringTrait<T>{}(*default_value).value();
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
        return false;
    }

    bool IsRequired() const override {
        return !default_value.has_value();
    }

    std::expected<void, std::string> Parsed() override {
        if (IsRequired() && !parsed) {
            return std::unexpected("No required single argument name: " + std::string(GetName()));
        }
        return {};
    }

    std::expected<size_t, std::string> Parse(std::span<const std::string> context, size_t index) override {
        if (IsPositional()) {
            auto res = ParsePositional(context, index);
            if (res) {
                parsed = true;
                return index + 1;
            }
            return std::unexpected(res.error());
        }

        size_t eq_ind = context[index].find('=');
        if (eq_ind != std::string_view::npos) {
            std::string_view view(context[index].begin() + eq_ind + 1, context[index].end());
            auto res = FromStringTrait<T>{}(view);
            if (res) {
                parsed = true;
                AddValue(res.value());
                return index + 1;
            }
            return std::unexpected(res.error());
        }

        auto res = ParsePositional(context, index + 1);

        if (res) {
            parsed = true;
            return index + 2;
        }
        return std::unexpected(res.error());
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
    std::expected<void, std::string> ParsePositional(std::span<const std::string> context, size_t index) {
        if (index >= context.size()) {
            return std::unexpected("Index out of range: " + std::string(GetName()));
        }
        auto res = FromStringTrait<T>{}(context[index]);
        if (res) {
            AddValue(res.value());
            return {};
        }
        return std::unexpected(res.error());
    }

    void AddValue(T const& value) {
        GetValue() = value;
        parsed = true;
    }

    bool positional;
    std::optional<T> default_value;
    std::variant<T, T*> place;
    bool parsed;
};

template<>
class SingleArgument<bool>: public ArgumentHeader {
public:
    explicit SingleArgument(BuilderConfig<bool> const& config):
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

    std::expected<void, std::string> Parsed() override {
        return {};
    }

    std::expected<size_t, std::string> Parse(std::span<const std::string>, size_t index) override {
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
