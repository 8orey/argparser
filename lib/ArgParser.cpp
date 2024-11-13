
#include "lib/ArgParser.h"
#include "lib/Argument.hpp"
#include "lib/Builder.hpp"
#include "lib/Result.hpp"
#include <sstream>
#include <stdexcept>
#include <vector>

namespace ArgumentParser {

ArgParser::ArgParser(string_ref name):
    parser_name(name)
{}

Result<void, std::string> ArgParser::Parse(int argc, char** argv) {
    std::vector<std::string> context(argv, argv + argc);
    return Parse(context);
}

Result<void, std::string> ArgParser::Parse(std::vector<std::string> const& context) {
    if (help_arg) {
        for (std::string_view sv: context) {
            if (sv.starts_with("--" + help_arg->GetName())) {
                need_help = true;
                return ArgumentParser::Okay;
            } else if (
                sv[0] == '-'
                && help_arg->HaveShortName()
                && sv.contains(help_arg->GetShortName())
            ) {
                need_help = true;
                return ArgumentParser::Okay;
            }
        }
    }

    bool was_pos_and_mul = false;
    std::vector<std::shared_ptr<AbstractArgument>> positional_args;

    std::unordered_map<std::string_view, std::shared_ptr<AbstractArgument>> full_name_map;
    std::unordered_map<char, std::shared_ptr<AbstractArgument>> short_name_map;

    for (auto builder: builders) {
        Result<std::shared_ptr<AbstractArgument>, std::string> argument = builder->build();
        if (!argument) {
            need_help = true;
            return Unexpected(argument.Error());
        }

        std::shared_ptr<AbstractArgument> ptr = argument.Unwrap();
        if (ptr->IsPositional()) {
            if (ptr->IsMultiple()) {
                if (!positional_args.empty()) {
                    need_help = true;
                    return Unexpected<std::string>("Multiple positional and positionals not allowed");
                }
                was_pos_and_mul = true;
            } else if (was_pos_and_mul) {
                need_help = true;
                return Unexpected<std::string>("Multiple positional and positionals not allowed");
            }
            positional_args.push_back(ptr);
        } else {
            if (full_name_map.contains(ptr->GetName())) {
                need_help = true;
                return Unexpected<std::string>("Several arguments with same full name is not allowed: " + ptr->GetName());
            }
            if (ptr->HaveShortName() && short_name_map.contains(ptr->GetShortName())) {
                need_help = true;
                return Unexpected<std::string>("Several arguments with same short name is not allowed");
            }
            full_name_map[ptr->GetName()] = ptr;
            if (ptr->HaveShortName()) {
                need_help = true;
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
                need_help = true;
                return Unexpected<std::string>("A lot of positional arguments");
            }
            Result<size_t, std::string> parse_res = (*pos_it)->Parse(context, index);
            if (!parse_res) {
                need_help = true;
                return Unexpected(parse_res.Error());
            }

            index = parse_res.Unwrap();
            name_value[(*pos_it)->GetName()] = *pos_it;
            if (!was_pos_and_mul) {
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

            std::shared_ptr<AbstractArgument> arg = full_name_map[val];
            auto res = arg->Parse(context, index);
            if (!res) {
                need_help = true;
                return Unexpected(res.Error());
            }
            index = res.Unwrap();
            name_value[arg->GetName()] = arg;
        } else if (short_sized) {
            if (context[index].size() == 2) {
                char c = context[index][1];
                if (!short_name_map.contains(c)) {
                    index++;
                    continue;
                }
                std::shared_ptr<AbstractArgument> arg = short_name_map[c];
                auto res = arg->Parse(context, index);
                if (!res) {
                    need_help = true;
                    return Unexpected(res.Error());
                }
                index = res.Unwrap();
                name_value[arg->GetName()] = arg;
                continue;
            }
            std::string_view chars {context[index].begin() + 1, context[index].end()};
            for (char c: chars) {
                if (!short_name_map.contains(c)) {
                    continue;
                }
                auto arg = short_name_map[c];
                auto res = arg->Parse(context, index);
                if (!res) {
                    need_help = true;
                    return Unexpected(res.Error());
                }
                name_value[arg->GetName()] = arg;
            }

            index++;
        }
    }

    if (pos_it != positional_args.end() && !was_pos_and_mul) {
        need_help = true;
        return Unexpected<std::string>("Not all positional arguments parsed");
    }

    for (auto const& [name, arg]: full_name_map) {
        if (!name_value.contains(name) && arg->IsRequired()) {
            need_help = true;
            return Unexpected<std::string>("No required argument name: " + arg->GetName());
        }
        if (arg->IsMultiple() && !arg->Parsed()) {
            need_help = true;
            return Unexpected<std::string>("Not enough values: " + arg->GetName());
        }
        if (!arg->Parsed()) {
            need_help = true;
            return Unexpected<std::string>("Required argument parsing failed: " + arg->GetName());
        }
        if (!name_value.contains(name)) {
            name_value[name] = arg;
            continue;
        }
    }

    need_help = false;
    return ArgumentParser::Okay;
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
            throw std::runtime_error(build_res.Error());
        }
        auto res = build_res.Unwrap();

        if (res->HaveShortName()) {
            out << std::format("-{}, ", res->GetShortName());
        } else {
            out << "    ";
        }
        out << std::format("--{}, ", res->GetName());
        out << res->GetDescription() << ' ';

        out << "[";
        if (res->IsMultiple()) {
            out << "repeated" << ", ";
        }
        if (res->IsPositional()) {
            out << "positional" << ", ";
        }
        if (res->IsRequired()) {
            out << "required" << ", ";
        }
        out << "]" << std::endl;
    }

    if (help_arg) {
        out << std::format("-{}, ", help_arg->GetShortName());
        out << std::format("--{}, ", help_arg->GetName());
        out << "Provides help information and exit" << std::endl;
    }

    return out.str();
}






}
