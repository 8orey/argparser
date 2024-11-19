#pragma once

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "lib/ArgumentBase.hpp"
#include "lib/Builder.hpp"

namespace ArgumentParser {

#define ARGPARSER_MAKE_BASE_INTERFACE_ADD_GET(AddFuncName, GetFuncName, ReturnType)                                    \
    Builder<ReturnType> &AddFuncName(char short_name, std::string_view full_name, std::string_view description = "") { \
        return AddArgument<ReturnType>(short_name, full_name, description);                                            \
    }                                                                                                                  \
    Builder<ReturnType> &AddFuncName(std::string_view full_name, std::string_view description = "") {                  \
        return AddArgument<ReturnType>(std::nullopt, full_name, description);                                          \
    }                                                                                                                  \
    ReturnType &GetFuncName(std::string_view full_name) { return GetArgument<ReturnType>(full_name); }

#define ARGPARSER_MAKE_BASE_INTERFACE_GET_MULTIPLE(GetFuncName, GetsFuncName, ReturnType)                             \
    std::vector<ReturnType> &GetsFuncName(std::string_view full_name) { return GetArguments<ReturnType>(full_name); } \
    ReturnType &GetFuncName(std::string_view full_name, size_t index) { return GetsFuncName(full_name)[index]; }

class ArgParser {
   public:
    ArgParser(std::string_view name);
    void Clear();
    void ParsedClear();

    ARGPARSER_MAKE_BASE_INTERFACE_ADD_GET(AddStringArgument, GetStringValue, std::string)
    ARGPARSER_MAKE_BASE_INTERFACE_ADD_GET(AddIntArgument, GetIntValue, int32_t)
    ARGPARSER_MAKE_BASE_INTERFACE_ADD_GET(AddFlag, GetFlag, bool)

    ARGPARSER_MAKE_BASE_INTERFACE_GET_MULTIPLE(GetStringValue, GetStringValues, std::string)
    ARGPARSER_MAKE_BASE_INTERFACE_GET_MULTIPLE(GetIntValue, GetIntValues, int32_t)

    void AddHelp(char short_name, std::string_view full_name, std::string_view description = "");
    bool Help();
    std::string HelpDescription();

    std::expected<void, std::string> Parse(int argc, char **argv);
    std::expected<void, std::string> Parse(std::vector<std::string> const &args);
    std::expected<void, std::string> Parse(std::span<const std::string> args);

    template <typename T>
    Builder<T> &AddArgument(std::optional<char> short_name, std::string_view full_name,
                            std::string_view description = "") {
        auto new_builder = std::make_shared<Builder<T>>(short_name, full_name, description);
        builders.push_back(std::dynamic_pointer_cast<IBuilder>(new_builder));
        return *new_builder;
    }

    template <typename T>
    Builder<T> &AddArgument(std::string_view full_name,
                            std::string_view description = "") {
        return AddArgument<T>(std::nullopt, full_name, description);
    }

    template <typename T>
    T &GetArgument(std::string_view full_name) {
        if (!name_value.contains(full_name)) {
            throw std::invalid_argument("full_name: '" + std::string(full_name) + "', doesn't contains in arguments");
        }
        IArgument *arg = name_value[full_name].get();
        if (arg->IsMultiple()) {
            throw std::invalid_argument("Argument with this name are multiple name: " + std::string(arg->GetName()));
        }
        if (SingleArgument<T> *single_arg = dynamic_cast<SingleArgument<T> *>(arg)) {
            return single_arg->GetValue();
        } else {
            throw std::invalid_argument("full_name: '" + std::string(full_name) + "', have another argument type");
        }
    }

    template <typename T>
    std::vector<T> &GetArguments(std::string_view full_name) {
        if (!name_value.contains(full_name)) {
            throw std::invalid_argument("full_name: '" + std::string(full_name) + "', doesn't contains in arguments");
        }
        IArgument *arg = name_value[full_name].get();

        if (!arg->IsMultiple()) {
            throw std::invalid_argument("Argument with this name aren't multiple name: " + std::string(arg->GetName()));
        }
        if (MultipleArgument<T> *arg = dynamic_cast<MultipleArgument<T> *>(name_value[full_name].get())) {
            return arg->GetValues();
        }
        throw std::invalid_argument("full_name: '" + std::string(full_name) + "', have another argument type");
    }

   private:
    const std::string parser_name;
    std::optional<SingleArgument<bool>> help_arg;
    bool need_help;
    std::vector<std::shared_ptr<IBuilder>> builders;
    std::unordered_map<std::string_view, std::shared_ptr<IArgument>> name_value;
};

}  // namespace ArgumentParser

#undef ARGPARSER_MAKE_BASE_INTERFACE_ADD_GET
#undef ARGPARSER_MAKE_BASE_INTERFACE_GET_MULTIPLE
