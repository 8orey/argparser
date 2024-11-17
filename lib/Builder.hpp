#pragma once

#include <algorithm>
#include <cctype>
#include <locale>
#include <numeric>
#include <variant>
#include <memory>

#include "lib/Result.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/Argument.hpp"
#include "lib/StringTraits.hpp"

namespace ArgumentParser {

class IBuilder {
public:
    virtual ~IBuilder() = default;
    virtual Result<std::shared_ptr<IArgument>, std::string> build() = 0;
};

template<typename T>
class Builder: public IBuilder {
public:
    Builder& ShortName(std::optional<char> name) {
        cfg.short_name = name;
        return *this;
    }

    Builder& FullName(std::string_view name) {
        cfg.full_name = name;
        return *this;
    }

    Builder& Description(std::string_view description) {
        cfg.description = description;
        return *this;
    }

    Builder& MultiValue(size_t min_size = 1) {
        cfg.min_value = min_size;
        return *this;
    }

    Builder& Positional() {
        cfg.positional = true;
        return *this;
    }

    Builder& Default(T const& value) {
        cfg.default_value = value;
        return *this;
    }

    Builder& StoreValue(T& ref) {
        cfg.place = std::addressof(ref);
        return *this;
    }

    Builder& StoreValues(std::vector<T>& ref) {
        cfg.place = std::addressof(ref);
        return MultiValue(cfg.min_value ? cfg.min_value.value() : 0);
    }

    Result<std::shared_ptr<IArgument>, std::string> build() override {
        if (cfg.short_name && !IsValidShortName(*cfg.short_name)) {
            return Unexpected<std::string>("Argument short name should be graphical and not digit");
        }
        if (!IsValidArgName(cfg.full_name.begin(), cfg.full_name.end())) {
            return Unexpected<std::string>("Invalid argument full name, they should contain graphical symbols");
        }
        if (cfg.min_value.has_value()
            && cfg.place.has_value()
            && std::holds_alternative<T*>(cfg.place.value()))
        {
            return Unexpected<std::string>("Argument can't be multiple and holds in single place: " + std::string(cfg.full_name));
        }
        if (!cfg.min_value.has_value()
            && cfg.place.has_value()
            && std::holds_alternative<std::vector<T>*>(cfg.place.value()))
        {
            return Unexpected<std::string>("Argument can't be single and holds in vector: " + std::string(cfg.full_name));
        }
        if (cfg.default_value.has_value()
            && cfg.place.has_value()
            && std::holds_alternative<std::vector<T>*>(cfg.place.value()))
        {
            return Unexpected<std::string>("Argument can't have default value and be multiple: " + std::string(cfg.full_name));
        }
        auto p = std::make_shared<Argument<T>>(cfg);
        return std::dynamic_pointer_cast<IArgument>(p);
    }

    BuilderConfig<T> const& GetConfig() const { return cfg; }
private:
    BuilderConfig<T> cfg;
};

template<>
class Builder<bool>: public IBuilder {
public:
    Builder& ShortName(std::optional<char> name) {
        cfg.short_name = name;
        return *this;
    }

    Builder& FullName(std::string_view name) {
        cfg.full_name = name;
        return *this;
    }

    Builder& Description(std::string_view description) {
        cfg.description = description;
        return *this;
    }

    Builder& StoreValue(bool& ref) {
        cfg.place = std::addressof(ref);
        return *this;
    }

    Builder& Default(bool val) {
        cfg.default_value = val;
        return *this;
    }

    Result<std::shared_ptr<IArgument>, std::string> build() override {
        if (cfg.short_name && !IsValidShortName(*cfg.short_name)) {
            return Unexpected<std::string>("Argument short name should be graphical and not digit");
        }
        if (!IsValidArgName(cfg.full_name.begin(), cfg.full_name.end())) {
            return Unexpected<std::string>("Invalid argument full name, they should contain graphical symbols");
        }

        auto p = std::make_shared<Argument<bool>>(cfg);
        return std::dynamic_pointer_cast<IArgument>(p);
    }

    BuilderConfig<bool> const& GetConfig() const { return cfg; }
private:
    BuilderConfig<bool> cfg;
};

} // namespace ArgumentParser
