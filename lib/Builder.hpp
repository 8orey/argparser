#pragma once


#include <stdexcept>
#include <variant>
#include <memory>

#include "lib/Result.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/Argument.hpp"

namespace ArgumentParser {

class AbstractBuilder {
public:
    virtual ~AbstractBuilder() = default;
    virtual Result<std::shared_ptr<AbstractArgument>, std::string> build() = 0;

    virtual bool HaveShortName() = 0;
    virtual char GetShortName() = 0;
    virtual std::string_view GetFullName() = 0;
    virtual std::string_view GetDescription() = 0;
};

template<typename T>
class Builder: public AbstractBuilder {
public:

    bool HaveShortName() override {
        return config.shortname.has_value();
    }

    char GetShortName() override {
        return *config.shortname;
    }

    std::string_view GetFullName() override {
        return config.full_name;
    }

    std::string_view GetDescription() override {
        return config.description;
    }

    Builder& ShortName(std::optional<char> name) {
        config.shortname = name;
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

    Result<std::shared_ptr<AbstractArgument>, std::string> build() override {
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
        return Argument<T>::FromConfig(config);
    }

private:
    BuilderConfig<T> config;
};

template<>
class Builder<bool>: public AbstractBuilder {
public:

    bool HaveShortName() override {
        return config.shortname.has_value();
    }

    char GetShortName() override {
        return *config.shortname;
    }

    std::string_view GetFullName() override {
        return config.full_name;
    }

    std::string_view GetDescription() override {
        return config.description;
    }

    Builder& ShortName(std::optional<char> name) {
        config.shortname = name;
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

    Result<std::shared_ptr<AbstractArgument>, std::string> build() override {
        return Argument<bool>::FromConfig(config);
    }

private:
    BuilderConfig<bool> config;
};

} // namespace ArgumentParser
