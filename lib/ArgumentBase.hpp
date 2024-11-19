#pragma once

#include <cstdlib>
#include <expected>
#include <string>
#include <optional>
#include <span>

#include "lib/BuilderConfig.hpp"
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

    virtual std::expected<void, std::string> Parsed() = 0;
    virtual std::expected<size_t, std::string> Parse(std::span<const std::string> context, size_t index) = 0;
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

} // namespace ArgumentParser
