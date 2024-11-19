#pragma once

#include <cctype>
#include <iostream>
#include <variant>
#include <memory>

#include "lib/BuilderConfig.hpp"
#include "lib/ArgumentBase.hpp"
#include "lib/StringTraits.hpp"

#include "lib/MultipleArgument.hpp"
#include "lib/SingleArgument.hpp"

namespace ArgumentParser {

class IBuilder {
public:
    virtual ~IBuilder() = default;
    virtual std::expected<std::shared_ptr<IArgument>, std::string> build() = 0;
};

// Start macros

#define ARGPARSER_MAKE_BASE_OPERATORS(BuilderType, cfg_name, ValueType) \
    BuilderType& ShortName(std::optional<char> name) { \
        cfg_name.short_name = name; \
        return *this; \
    } \
    \
    BuilderType& FullName(std::string_view name) { \
        cfg_name.full_name = name; \
        return *this; \
    } \
    \
    BuilderType& Description(std::string_view description) { \
        cfg_name.description = description; \
        return *this; \
    } \
    \
    BuilderType& Default(ValueType const& value) { \
        cfg_name.default_value = value; \
        return *this; \
    } \
    \
    BuilderType& StoreValue(ValueType& ref) { \
        cfg_name.place = std::addressof(ref); \
        return *this; \
    } \
    auto const& GetConfig() const { return cfg_name; }

// End macros

template<typename T>
class Builder: public IBuilder {
public:
    ARGPARSER_MAKE_BASE_OPERATORS(Builder, cfg, T)

    Builder& Positional() {
        cfg.positional = true;
        return *this;
    }

    Builder& MultiValue(size_t min_value = 0) {
        cfg.min_value = min_value;
        return *this;
    }

    Builder& StoreValues(std::vector<T>& ref) {
        cfg.place = std::addressof(ref);
        return MultiValue(cfg.min_value ? cfg.min_value.value() : 0);
    }

    std::expected<std::shared_ptr<IArgument>, std::string> build() override {
        if (cfg.short_name && !IsValidShortName(*cfg.short_name)) {
            return std::unexpected("Argument short name should be graphical and not digit");
        }
        if (!IsValidArgName(cfg.full_name.begin(), cfg.full_name.end())) {
            return std::unexpected("Invalid argument full name, they should contain graphical symbols");
        }
        if (cfg.min_value.has_value()
            && cfg.place.has_value()
            && std::holds_alternative<T*>(cfg.place.value()))
        {
            return std::unexpected("Argument can't be multiple and holds in single place: " + std::string(cfg.full_name));
        }
        if (!cfg.min_value.has_value()
            && cfg.place.has_value()
            && std::holds_alternative<std::vector<T>*>(cfg.place.value()))
        {
            return std::unexpected("Argument can't be single and holds in vector: " + std::string(cfg.full_name));
        }
        if (cfg.default_value.has_value()
            && cfg.place.has_value()
            && std::holds_alternative<std::vector<T>*>(cfg.place.value()))
        {
            return std::unexpected("Argument can't have default value and be multiple: " + std::string(cfg.full_name));
        }

        std::shared_ptr<IArgument> p;
        if (cfg.min_value) {
            p = std::dynamic_pointer_cast<IArgument>(
                std::make_shared<MultipleArgument<T>>(cfg)
            );
        } else {
            p = std::dynamic_pointer_cast<IArgument>(
                std::make_shared<SingleArgument<T>>(cfg)
            );
        }
        return p;
    }
private:
    BuilderConfig<T> cfg;
};

template<>
class Builder<bool>: public IBuilder {
public:
    ARGPARSER_MAKE_BASE_OPERATORS(Builder, cfg, bool)

    std::expected<std::shared_ptr<IArgument>, std::string> build() override {
        if (cfg.short_name && !IsValidShortName(*cfg.short_name)) {
            return std::unexpected("Argument short name should be graphical and not digit");
        }
        if (!IsValidArgName(cfg.full_name.begin(), cfg.full_name.end())) {
            return std::unexpected("Invalid argument full name, they should contain graphical symbols");
        }
        return std::dynamic_pointer_cast<IArgument>(
            std::make_shared<SingleArgument<bool>>(cfg)
        );
    }

private:
    BuilderConfig<bool> cfg;
};

} // namespace ArgumentParser
