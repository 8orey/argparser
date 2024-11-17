#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include "lib/Argument.hpp"
#include "lib/Builder.hpp"
#include "lib/Result.hpp"

namespace ArgumentParser {

class ArgParser {
public:
    ArgParser(std::string_view name);
    void Clear();
    void ParsedClear();

    template<typename T>
    Builder<T>& AddArgument(
        char short_name,
        std::string_view full_name,
        std::string_view description = ""
    ) {
        return AddArgument<T>(full_name, description)
                .ShortName(short_name);
    }

    template<typename T>
    Builder<T>& AddArgument(
        std::string_view full_name,
        std::string_view description = ""
    ) {
        auto new_builder = std::make_shared<Builder<T>>();
        builders.push_back(
            std::dynamic_pointer_cast<IBuilder>(new_builder)
        );
        return new_builder->ShortName(std::nullopt)
                .FullName(full_name)
                .Description(description);
    }

    Builder<std::string>& AddStringArgument(
        char short_name,
        std::string_view full_name,
        std::string_view description = ""
    );

    Builder<std::string>& AddStringArgument(
        std::string_view full_name,
        std::string_view description = ""
    );

    Builder<int32_t>& AddIntArgument(
        char short_name,
        std::string_view full_name,
        std::string_view description = ""
    );

    Builder<int32_t>& AddIntArgument(
        std::string_view full_name,
        std::string_view description = ""
    );

    Builder<bool>& AddFlag(
        char short_name,
        std::string_view full_name,
        std::string_view description = ""
    );

    Builder<bool>& AddFlag(
        std::string_view full_name,
        std::string_view description = ""
    );

    void AddHelp(
        char short_name,
        std::string_view full_name,
        std::string_view description = ""
    );

    Result<void, std::string> Parse(int argc, char** argv);
    Result<void, std::string> Parse(std::vector<std::string> const& args);
    Result<void, std::string> Parse(std::span<const std::string> args);

    template<typename T>
    T& GetArgument(std::string_view full_name) {
        if (!name_value.contains(full_name)) {
            throw std::invalid_argument("full_name: '" + std::string(full_name) + "', doesn't contains in arguments");
        }

        if (Argument<T>* arg = dynamic_cast<Argument<T>*>(name_value[full_name].get())) {
            return arg->GetValue();
        } else {
            throw std::invalid_argument("full_name: '" + std::string(full_name) + "', have another argument type");
        }
    }

    template<typename T>
    std::vector<T>& GetArguments(std::string_view full_name) {
        if (!name_value.contains(full_name)) {
            throw std::invalid_argument("full_name: '" + std::string(full_name) + "', doesn't contains in arguments");
        }

        if (Argument<T>* arg = dynamic_cast<Argument<T>*>(name_value[full_name].get())) {
            return arg->GetValues();
        } else {
            throw std::invalid_argument("full_name: '" + std::string(full_name) + "', have another argument type");
        }
    }

    std::string& GetStringValue(std::string_view full_name);
    std::vector<std::string>& GetStringValues(std::string_view full_name);
    int32_t& GetIntValue(std::string_view full_name);
    int32_t& GetIntValue(std::string_view full_name, size_t index);
    std::vector<int32_t>& GetIntValues(std::string_view full_name);
    bool& GetFlag(std::string_view full_name);
    bool Help();
    std::string HelpDescription();
private:
    const std::string parser_name;

    std::optional<Argument<bool>> help_arg;
    bool need_help;

    std::vector<std::shared_ptr<IBuilder>> builders;
    std::unordered_map<std::string_view, std::shared_ptr<IArgument>> name_value;
};

} // namespace ArgumentParser
