#pragma once

#include <cstdint>
#include <sstream>

#include "lib/ArgumentBase.hpp"
#include "lib/Builder.hpp"
#include "lib/BuilderConfig.hpp"
#include "lib/SingleArgument.hpp"

namespace ArgumentParser {

class CountedFlag {
   public:
    CountedFlag() : count(0) {}
    CountedFlag(int32_t val) : count(val) {}
    int32_t &GetCount() { return count; }

   private:
    int32_t count;
};

template <>
struct BuilderConfig<CountedFlag> {
    BuilderConfig() = default;

    std::optional<char> short_name;
    std::string_view full_name;
    std::string_view description;

    std::optional<CountedFlag> default_value;
    std::optional<CountedFlag *> place;
};

template <>
class Builder<CountedFlag> : public IBuilder {
   public:
    Builder(std::optional<char> short_name, std::string_view name, std::string_view description) {
        cfg.short_name = short_name;
        cfg.full_name = name;
        cfg.description = description;
    }

    Builder &Default(CountedFlag const &value) {
        cfg.default_value = value;
        return *this;
    }

    Builder &StoreValue(CountedFlag &ref) {
        cfg.place = std ::addressof(ref);
        return *this;
    }

    auto const &GetConfig() const { return cfg; }

    std::expected<std::shared_ptr<IArgument>, std::string> build() override {
        if (cfg.short_name && !IsValidShortName(*cfg.short_name)) {
            return std::unexpected("Argument short name should be graphical and not digit");
        }
        if (!IsValidArgName(cfg.full_name.begin(), cfg.full_name.end())) {
            return std::unexpected("Invalid argument full name, they should contain graphical symbols");
        }
        return std::dynamic_pointer_cast<IArgument>(std::make_shared<SingleArgument<CountedFlag>>(cfg));
    }

   private:
    BuilderConfig<CountedFlag> cfg;
};

template <>
class SingleArgument<CountedFlag> : public ArgumentHeader {
   public:
    explicit SingleArgument(BuilderConfig<CountedFlag> const &config)
        : ArgumentHeader(config.short_name, config.full_name, config.description), parsed(false) {
        if (config.place.has_value()) {
            place = config.place.value();
            if (config.default_value) {
                *std::get<CountedFlag *>(place) = *config.default_value;
            }
        } else {                     // Create custom
            place = CountedFlag(0);  // Single argument
            if (config.default_value) {
                std::get<CountedFlag>(place) = *config.default_value;
            }
        }
    }

    bool IsPositional() const override { return false; }

    bool IsMultiple() const override { return false; }

    bool IsRequired() const override { return false; }

    std::expected<void, std::string> Parsed() override { return {}; }

    std::expected<size_t, std::string> Parse(std::span<const std::string>, size_t index) override {
        CountedFlag &new_place = (std::holds_alternative<CountedFlag>(place) ? std::get<CountedFlag>(place)
                                                                             : *std::get<CountedFlag *>(place));
        if (!parsed) {
            new_place.GetCount() = 0;
        }
        new_place.GetCount()++;
        parsed = true;
        return index + 1;
    };

    CountedFlag &GetValue() {
        if (std::holds_alternative<CountedFlag>(place)) {
            return std::get<CountedFlag>(place);
        }
        if (std::holds_alternative<CountedFlag *>(place)) {
            return *std::get<CountedFlag *>(place);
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
        res << std::format("--{}, <counter>, ", GetName());
        res << GetDescription();
        return res.str();
    }

   private:
    std::variant<CountedFlag, CountedFlag *> place;
    bool parsed;
};

}  // namespace ArgumentParser
