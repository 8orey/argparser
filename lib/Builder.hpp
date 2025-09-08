#pragma once

#include <cctype>
#include <iostream>
#include <memory>
#include <variant>

#include "lib/ArgumentBase.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/MultipleArgument.hpp"
#include "lib/SingleArgument.hpp"
#include "lib/StringTraits.hpp"

namespace ArgumentParser {

class IBuilder {
   public:
    virtual ~IBuilder() = default;
    virtual std::expected<std::shared_ptr<IArgument>, std::string> build() = 0;
};

// End macros

template <typename T>
class Builder : public IBuilder {
   public:
    Builder(std::optional<char> short_name, std::string_view name, std::string_view description) {
        cfg.short_name = short_name;
        cfg.full_name = name;
        cfg.description = description;
    }

    Builder &Default(T const &value) {
        cfg.default_value = value;
        return *this;
    }

    Builder &StoreValue(T &ref) {
        cfg.place = std ::addressof(ref);
        return *this;
    }

    auto const &GetConfig() const { return cfg; }

    Builder &Positional() {
        cfg.positional = true;
        return *this;
    }

    Builder &MultiValue(size_t min_value = 0) {
        cfg.min_value = min_value;
        return *this;
    }

    Builder &StoreValues(std::vector<T> &ref) {
        cfg.place = std::addressof(ref);
        return MultiValue(cfg.min_value ? cfg.min_value.value() : 0);
    }

    std::expected<std::shared_ptr<IArgument>, std::string> build() override {
        if (cfg.short_name && !IsValidShortName(*cfg.short_name)) {
            return std::unexpected("Argument short name should be graphical and not digit");
        }
        if (!IsValidArgName(cfg.full_name.begin(), cfg.full_name.end())) {
            return std::unexpected(
                "Invalid argument full name, they should contain graphical "
                "symbols");
        }
        if (cfg.min_value.has_value() && cfg.place.has_value() && std::holds_alternative<T *>(cfg.place.value())) {
            return std::unexpected("Argument can't be multiple and holds in single place: " +
                                   std::string(cfg.full_name));
        }
        if (!cfg.min_value.has_value() && cfg.place.has_value() &&
            std::holds_alternative<std::vector<T> *>(cfg.place.value())) {
            return std::unexpected("Argument can't be single and holds in vector: " + std::string(cfg.full_name));
        }
        if (cfg.default_value.has_value() && cfg.place.has_value() &&
            std::holds_alternative<std::vector<T> *>(cfg.place.value())) {
            return std::unexpected("Argument can't have default value and be multiple: " + std::string(cfg.full_name));
        }

        std::shared_ptr<IArgument> p;
        if (cfg.min_value) {
            p = std::dynamic_pointer_cast<IArgument>(std::make_shared<MultipleArgument<T>>(cfg));
        } else {
            p = std::dynamic_pointer_cast<IArgument>(std::make_shared<SingleArgument<T>>(cfg));
        }
        return p;
    }

   private:
    BuilderConfig<T> cfg;
};

template <>
class Builder<bool> : public IBuilder {
   public:
    Builder(std::optional<char> short_name, std::string_view name, std::string_view description) {
        cfg.short_name = short_name;
        cfg.full_name = name;
        cfg.description = description;
    }

    Builder &Default(bool const &value) {
        cfg.default_value = value;
        return *this;
    }

    Builder &StoreValue(bool &ref) {
        cfg.place = std ::addressof(ref);
        return *this;
    }
    auto const &GetConfig() const { return cfg; }

    std::expected<std::shared_ptr<IArgument>, std::string> build() override {
        if (cfg.short_name && !IsValidShortName(*cfg.short_name)) {
            return std::unexpected("Argument short name should be graphical and not digit");
        }
        if (!IsValidArgName(cfg.full_name.begin(), cfg.full_name.end())) {
            return std::unexpected(
                "Invalid argument full name, they should contain graphical "
                "symbols");
        }
        return std::dynamic_pointer_cast<IArgument>(std::make_shared<SingleArgument<bool>>(cfg));
    }

   private:
    BuilderConfig<bool> cfg;
};

// #undef ARGPARSER_MAKE_BASE_OPERATORS

}  // namespace ArgumentParser
