#pragma once

#include <variant>
#include <memory>

#include "lib/Result.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/Argument.hpp"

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
        config.short_name = name;
        return *this;
    }

    Builder& FullName(std::string name) {
        config.full_name = name;
        return *this;
    }

    Builder& Description(std::string description) {
        config.description = description;
        return *this;
    }

    Builder& MultiValue(size_t min_size = 1) {
        config.min_value = min_size;
        return *this;
    }

    Builder& Positional() {
        config.positional = true;
        return *this;
    }

    Builder& Default(T const& value) {
        config.default_value = value;
        return *this;
    }

    Builder& StoreValue(T& ref) {
        config.place = std::addressof(ref);
        return *this;
    }

    Builder& StoreValues(std::vector<T>& ref) {
        config.place = std::addressof(ref);
        return MultiValue(config.min_value ? config.min_value.value() : 0);
    }

    Result<std::shared_ptr<IArgument>, std::string> build() override {
        if (config.min_value.has_value()
            && config.place.has_value()
            && std::holds_alternative<T*>(config.place.value()))
        {
            return Unexpected<std::string>("Argument can't be multiple and holds in single place: " + config.full_name);
        }
        if (!config.min_value.has_value()
            && config.place.has_value()
            && std::holds_alternative<std::vector<T>*>(config.place.value()))
        {
            return Unexpected<std::string>("Argument can't be single and holds in vector: " + config.full_name);
        }
        if (config.default_value.has_value()
            && config.place.has_value()
            && std::holds_alternative<std::vector<T>*>(config.place.value()))
        {
            return Unexpected<std::string>("Argument can't have default value and be multiple: " + config.full_name);
        }
        auto p = std::make_shared<Argument<T>>(config);
        return std::dynamic_pointer_cast<IArgument>(p);
    }

    BuilderConfig<T> const& GetConfig() const { return config; }
private:
    BuilderConfig<T> config;
};

template<>
class Builder<bool>: public IBuilder {
public:
    Builder& ShortName(std::optional<char> name) {
        config.short_name = name;
        return *this;
    }

    Builder& FullName(std::string name) {
        config.full_name = name;
        return *this;
    }

    Builder& Description(std::string description) {
        config.description = description;
        return *this;
    }

    Builder& StoreValue(bool& ref) {
        config.place = std::addressof(ref);
        return *this;
    }

    Builder& Default(bool val) {
        config.default_value = val;
        return *this;
    }

    Result<std::shared_ptr<IArgument>, std::string> build() override {
        auto p = std::make_shared<Argument<bool>>(config);
        return std::dynamic_pointer_cast<IArgument>(p);
    }

    BuilderConfig<bool> const& GetConfig() const { return config; }
private:
    BuilderConfig<bool> config;
};

} // namespace ArgumentParser
