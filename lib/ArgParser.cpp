#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "lib/ArgParser.h"
#include "lib/ArgumentBase.hpp"
#include "lib/Builder.hpp"
#include "lib/SingleArgument.hpp"

namespace ArgumentParser {

ArgParser::ArgParser(std::string_view name):
    parser_name(name)
{}

void ArgParser::Clear() {
    ParsedClear();
    help_arg = std::nullopt;
    builders.clear();
}

void ArgParser::ParsedClear() {
    need_help = false;
    name_value.clear();
}

Builder<std::string>& ArgParser::AddStringArgument(
    char short_name,
    std::string_view full_name,
    std::string_view description
) {
    return AddArgument<std::string>(short_name, full_name, description);
}

Builder<std::string>& ArgParser::AddStringArgument(
    std::string_view full_name,
    std::string_view description
) {
    return AddArgument<std::string>(full_name, description);
};

Builder<int32_t>& ArgParser::AddIntArgument(
    char short_name,
    std::string_view full_name,
    std::string_view description
) {
    return AddArgument<int32_t>(short_name, full_name, description);
};

Builder<int32_t>& ArgParser::AddIntArgument(
    std::string_view full_name,
    std::string_view description
) {
    return AddArgument<int32_t>(full_name, description);
};

Builder<bool>&  ArgParser::AddFlag(
    char short_name,
    std::string_view full_name,
    std::string_view description
) {
    return AddArgument<bool>(short_name, full_name, description);
};

Builder<bool>& ArgParser::AddFlag(
    std::string_view full_name,
    std::string_view description
) {
    return AddArgument<bool>(full_name, description);
};

void ArgParser::AddHelp(
    char short_name,
    std::string_view full_name,
    std::string_view description
) {
    Builder<bool> new_builder{};

    new_builder
            .ShortName(short_name)
            .FullName(full_name)
            .Description(description);

    help_arg = SingleArgument<bool>(new_builder.GetConfig());
};

std::string& ArgParser::GetStringValue(std::string_view full_name) {
    return GetArgument<std::string>(full_name);
};

std::vector<std::string>& ArgParser::GetStringValues(std::string_view full_name) {
    return GetArguments<std::string>(full_name);
}

int32_t& ArgParser::GetIntValue(std::string_view full_name) {
    return GetArgument<int32_t>(full_name);
};

int32_t& ArgParser::GetIntValue(std::string_view full_name, size_t index) {
    return GetArguments<int32_t>(full_name)[index];
};

std::vector<int32_t>& ArgParser::GetIntValues(std::string_view full_name) {
    return GetArguments<int32_t>(full_name);
};

bool& ArgParser::GetFlag(std::string_view full_name) {
    return GetArgument<bool>(full_name);
};

bool ArgParser::Help() {return need_help;}

std::expected<void, std::string> ArgParser::Parse(int argc, char** argv) {
    std::vector<std::string> context(argv, argv + argc);
    return Parse(context);
}

std::expected<void, std::string> ArgParser::Parse(std::vector<std::string> const& context) {
    std::span<const std::string> span{context.begin(), context.end()};
    return Parse(span);
}

std::expected<void, std::string> ArgParser::Parse(std::span<const std::string> context) {
    if (help_arg) {
        for (std::string_view sv: context) {
            if (sv.starts_with("--" + std::string(help_arg->GetName()))) {
                need_help = true;
                return {};
            } else if (
                sv[0] == '-'
                && help_arg->HaveShortName()
                && sv.contains(help_arg->GetShortName())
            ) {
                need_help = true;
                return {};
            }
        }
    }

    std::vector<std::shared_ptr<IArgument>> positional_args;
    std::unordered_map<std::string_view, std::shared_ptr<IArgument>> full_name_map;
    std::unordered_map<char, std::shared_ptr<IArgument>> short_name_map;

    for (auto builder: builders) {
        std::expected<std::shared_ptr<IArgument>, std::string> argument = builder->build();
        if (!argument) {
            return std::unexpected(argument.error());
        }

        std::shared_ptr<IArgument> ptr = argument.value();
        if (ptr->IsPositional()) {
            if (!positional_args.empty() && positional_args.back()->IsMultiple()) {
                return std::unexpected("Positionals after multiple positionals is not allowed");
            }
            positional_args.push_back(ptr);
        } else {
            if (full_name_map.contains(ptr->GetName())) {
                return std::unexpected("Several arguments with same full name is not allowed: " + std::string(ptr->GetName()));
            }
            full_name_map[ptr->GetName()] = ptr;
            if (ptr->HaveShortName()) {
                if (short_name_map.contains(ptr->GetShortName())) {
                    return std::unexpected("Several arguments with same short name is not allowed");
                }
                short_name_map[ptr->GetShortName()] = ptr;
            }
        }
    }

    auto pos_it = positional_args.begin();
    for (size_t index = 1; index < context.size();) {
        const bool full_sized = context[index].starts_with("--");
        const bool short_sized = context[index].size() >= 2 && context[index][0] == '-' && context[index][1] != '-';

        if (!full_sized && !short_sized) {
            // This is positional argument!
            if (pos_it == positional_args.end()) {
                return std::unexpected("A lot of positional arguments");
            }
            std::expected<size_t, std::string> parse_res = (*pos_it)->Parse(context, index);
            if (!parse_res) {
                return std::unexpected(parse_res.error());
            }

            index = parse_res.value();
            name_value[(*pos_it)->GetName()] = *pos_it;
            if (!(*pos_it)->IsMultiple()) {
                pos_it++;
            }
            continue;
        }

        if (full_sized) {
            size_t end = context[index].find('=');
            std::string_view val {context[index].begin() + 2, context[index].begin() + std::min(context[index].size(), end)};

            if (!full_name_map.contains(val)) {
                index++;
                continue;
            }

            std::shared_ptr<IArgument> arg = full_name_map[val];
            auto res = arg->Parse(context, index);
            if (!res) {
                return std::unexpected(res.error());
            }
            index = res.value();
            name_value[arg->GetName()] = arg;
        } else if (short_sized) {
            auto it = context[index].begin() + 1;
            auto end = context[index].begin() + std::min(context[index].find('='), context[index].size());
            for (; it < end; ++it) {
                char c = *it;
                if (!short_name_map.contains(c)) {
                    continue;
                }
                auto arg = short_name_map[c];
                auto res = arg->Parse(context, index);
                if (!res) {
                    return std::unexpected(res.error());
                }
                if (it + 1 != end && res.value() > index + 1) {
                    return std::unexpected("Several short named flags in the middle of string can only be flags");
                } else if (it + 1 == end) {
                    index = res.value();
                }
                name_value[arg->GetName()] = arg;
            }
        }
    }

    if (pos_it != positional_args.end() && !(*pos_it)->IsMultiple()) {
        return std::unexpected("Not all positional arguments parsed");
    }

    for (auto const& [name, arg]: full_name_map) {
        auto parse_res = arg->Parsed();
        if (!parse_res) {
            return std::unexpected(parse_res.error());
        }
        if (!name_value.contains(name)) {
            name_value[name] = arg;
        }
    }
    return {};
}

std::string ArgParser::HelpDescription() {
    std::ostringstream out;
    out << parser_name << std::endl;
    if (help_arg) {
        out << help_arg->GetDescription() << std::endl;
    }
    out << std::endl;
    for (auto builder: builders) {
        auto build_res = builder->build();
        if (!build_res) {
            throw std::runtime_error(build_res.error());
        }
        auto res = build_res.value();
        out << res->GetFullDescription() << std::endl;
    }

    if (help_arg) {
        out << std::format("-{}, ", help_arg->GetShortName());
        out << std::format("--{}, ", help_arg->GetName());
        out << "Provides help information and exit" << std::endl;
    }

    return out.str();
}

} // namespace ArgumentParser
