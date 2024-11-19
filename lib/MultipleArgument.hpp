#pragma once

#include <iostream>
#include <vector>
#include <variant>
#include <sstream>

#include "lib/StringTraits.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/ArgumentBase.hpp"

namespace ArgumentParser {

template<typename T>
class MultipleArgument: public ArgumentHeader {
public:
    explicit MultipleArgument(BuilderConfig<T> const& config):
        ArgumentHeader(
            config.short_name,
            config.full_name,
            config.description
        ),
        positional(config.positional),
        min_value(*config.min_value)
    {
        if (config.place) {
            place = std::get<std::vector<T>*>(config.place.value());
        } else {
            place = std::vector<T>();
        }
    }

    std::string GetFullDescription() override {
        std::ostringstream sbuilder;
        sbuilder << (HaveShortName() ? std::format("-{}, ", GetShortName()) : "    ");
        sbuilder << std::format("--{}=<{}>, ", GetName(), ClassName<T>{}());
        sbuilder << GetDescription();

        sbuilder << " [";
        sbuilder << "multiple, min count =" << min_value << ", ";
        if (IsPositional()) sbuilder << "positional, ";
        if (IsRequired()) sbuilder << "required, ";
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
        return true;
    }

    bool IsRequired() const override {
        return min_value != 0;
    }

    std::expected<void, std::string> Parsed() override {
        if (min_value > GetValues().size()) {
            return std::unexpected("Not enough values for multiple arg, name: " + std::string(GetName()));
        }
        if (IsRequired() && GetValues().empty()) {
            return std::unexpected("No required argument name: " + std::string(GetName()));
        }
        return {};
    }

    std::expected<size_t, std::string> Parse(std::span<const std::string> context, size_t index) override {
        if (IsPositional()) {
            auto res = ParsePositional(context, index);
            if (res) {
                return index + 1;
            }
            return std::unexpected(res.error());
        }

        size_t eq_ind = context[index].find('=');
        if (eq_ind != std::string_view::npos) {
            std::string_view view(context[index].begin() + eq_ind + 1, context[index].end());
            auto res = FromStringTrait<T>{}(view);
            if (res) {
                AddValue(res.value());
                return index + 1;
            }
            return std::unexpected(res.error());
        }

        auto res = ParsePositional(context, index + 1);

        if (res) {
            return index + 2;
        }
        return std::unexpected(res.error());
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
        GetValues().push_back(value);
    }

    bool positional;
    size_t min_value;
    std::variant<std::vector<T>, std::vector<T>*> place;
};



}
