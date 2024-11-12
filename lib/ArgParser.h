#pragma once

#include <cstdint>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <unordered_map>

#include "Argument.hpp"
#include "Builder.hpp"
#include "Result.hpp"

namespace ArgumentParser {

class ArgParser {
    using string_ref = std::string const&;
public:
    ArgParser(string_ref name);

    void Clear() {
        ParsedClear();
        help_arg = std::nullopt;
        builders.clear();
    }

    void ParsedClear() {
        need_help = false;
        name_value.clear();
    }

    template<typename T>
    Builder<T>& AddArgument(
        char short_name,
        string_ref full_name,
        string_ref description = ""
    ) {
        return AddArgument<T>(full_name, description)
                .ShortName(short_name);
    }

    template<typename T>
    Builder<T>& AddArgument(
        string_ref full_name,
        string_ref description = ""
    ) {
        auto new_builder = std::make_shared<Builder<T>>();
        builders.push_back(
            std::dynamic_pointer_cast<AbstractBuilder>(new_builder)
        );
        return new_builder
               ->ShortName(std::nullopt)
                .FullName(full_name)
                .Description(description);
    }

    Builder<std::string>& AddStringArgument(
        char short_name,
        string_ref full_name,
        string_ref description = ""
    ) {
        return AddArgument<std::string>(short_name, full_name, description);
    };

    Builder<std::string>& AddStringArgument(
        string_ref full_name,
        string_ref description = ""
    ) {
        return AddArgument<std::string>(full_name, description);
    };

    Builder<int32_t>& AddIntArgument(
        char short_name,
        string_ref full_name,
        string_ref description = ""
    ) {
        return AddArgument<int32_t>(short_name, full_name, description);
    };

    Builder<int32_t>& AddIntArgument(
        string_ref full_name,
        string_ref description = ""
    ) {
        return AddArgument<int32_t>(full_name, description);
    };

    Builder<bool>& AddFlag(
        char short_name,
        string_ref full_name,
        string_ref description = ""
    ) {
        return AddArgument<bool>(short_name, full_name, description);
    };

    Builder<bool>& AddFlag(
        string_ref full_name,
        string_ref description = ""
    ) {
        return AddArgument<bool>(full_name, description);
    };

    void AddHelp(
        char short_name,
        string_ref full_name,
        string_ref description = ""
    ) {
        Builder<bool> new_builder{};

        new_builder
                .ShortName(short_name)
                .FullName(full_name)
                .Description(description);

        auto res = new_builder.build();
        help_arg = *std::dynamic_pointer_cast<Argument<bool>>(res.Unwrap());
    };

    // Builder<bool>& AddHelp(
    //     string_ref full_name,
    //     string_ref description = ""
    // ) {
    //     return AddArgument<bool>(full_name, description);
    // };

    Result<void, std::string> Parse(std::vector<std::string> const& args);

    template<typename T>
    T& GetArgument(string_ref full_name) {
        if (!name_value.contains(full_name)) {
            throw std::invalid_argument("full_name: '" + full_name + "', doesn't contains in arguments");
        }

        if (Argument<T>* arg = dynamic_cast<Argument<T>*>(name_value[full_name].get())) {
            return arg->GetValue();
        } else {
            throw std::invalid_argument("full_name: '" + full_name + "', have another argument type");
        }
    }

    template<typename T>
    std::vector<T>& GetArguments(string_ref full_name) {
        if (!name_value.contains(full_name)) {
            throw std::invalid_argument("full_name: '" + full_name + "', doesn't contains in arguments");
        }

        if (Argument<T>* arg = dynamic_cast<Argument<T>*>(name_value[full_name].get())) {
            return arg->GetValues();
        } else {
            throw std::invalid_argument("full_name: '" + full_name + "', have another argument type");
        }
    }

    std::string& GetStringValue(string_ref full_name) {
        return GetArgument<std::string>(full_name);
    };
    std::vector<std::string>& GetStringValues(string_ref full_name) {
        return GetArguments<std::string>(full_name);
    }

    int32_t& GetIntValue(string_ref full_name) {
        return GetArgument<int32_t>(full_name);
    };

    int32_t& GetIntValue(string_ref full_name, size_t index) {
        return GetArguments<int32_t>(full_name)[index];
    };

    std::vector<int32_t>& GetIntValues(string_ref full_name) {
        return GetArguments<int32_t>(full_name);
    };

    bool& GetFlag(string_ref full_name) {
        return GetArgument<bool>(full_name);
    };

    bool Help() {return need_help;}
    std::string HelpDescription() { return "asdad"; }

private:
    const std::string parser_name;

    std::optional<Argument<bool>> help_arg;
    bool need_help;

    std::vector<std::shared_ptr<AbstractBuilder>> builders;
    std::unordered_map<std::string_view, std::shared_ptr<AbstractArgument>> name_value;
};

} // namespace ArgumentParser
