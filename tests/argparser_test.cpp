#include <expected>
#include <sstream>
#include <fstream>
#include <vector>

#include "lib/CounterFlag.hpp"
#include "lib/StringTraits.hpp"

#include <gtest/gtest.h>
#include "..\lib\ArgParser.h"

using namespace ArgumentParser;

/*
    Функция принимает в качество аргумента строку, разделяет ее по "пробелу"
    и возвращает вектор полученных слов
*/
std::vector<std::string> SplitString(const std::string& str) {
    std::istringstream iss(str);

    return {std::istream_iterator<std::string>(iss), std::istream_iterator<std::string>()};
}


TEST(ArgParserTestSuite, EmptyTest) {
    ArgParser parser("My Empty Parser");

    ASSERT_TRUE(parser.Parse(SplitString("app")));
}


TEST(ArgParserTestSuite, StringTest) {
    ArgParser parser("My Parser");
    parser.AddStringArgument("param1");

    ASSERT_TRUE(parser.Parse(SplitString("app --param1=value1")));
    ASSERT_EQ(parser.GetStringValue("param1"), "value1");
}


TEST(ArgParserTestSuite, ShortNameTest) {
    ArgParser parser("My Parser");
    parser.AddStringArgument('p', "param1");

    ASSERT_TRUE(parser.Parse(SplitString("app -p=value1")));
    ASSERT_EQ(parser.GetStringValue("param1"), "value1");
}


TEST(ArgParserTestSuite, DefaultTest) {
    ArgParser parser("My Parser");
    parser.AddStringArgument("param1").Default("value1");

    ASSERT_TRUE(parser.Parse(SplitString("app")));
    ASSERT_EQ(parser.GetStringValue("param1"), "value1");
}


TEST(ArgParserTestSuite, NoDefaultTest) {
    ArgParser parser("My Parser");
    parser.AddStringArgument("param1");

    ASSERT_FALSE(parser.Parse(SplitString("app")));
}


TEST(ArgParserTestSuite, StoreValueTest) {
    ArgParser parser("My Parser");
    std::string value;
    parser.AddStringArgument("param1").StoreValue(value);

    ASSERT_TRUE(parser.Parse(SplitString("app --param1=value1")));
    ASSERT_EQ(value, "value1");
}


TEST(ArgParserTestSuite, MultiStringTest) {
    ArgParser parser("My Parser");
    std::string value;
    parser.AddStringArgument("param1").StoreValue(value);
    parser.AddStringArgument('a', "param2");

    ASSERT_TRUE(parser.Parse(SplitString("app --param1=value1 --param2=value2")));
    ASSERT_EQ(parser.GetStringValue("param2"), "value2");
}


TEST(ArgParserTestSuite, IntTest) {
    ArgParser parser("My Parser");
    parser.AddIntArgument("param1");

    ASSERT_TRUE(parser.Parse(SplitString("app --param1=100500")));
    ASSERT_EQ(parser.GetIntValue("param1"), 100500);
}


TEST(ArgParserTestSuite, MultiValueTest) {
    ArgParser parser("My Parser");
    std::vector<int> int_values;
    parser.AddIntArgument('p', "param1").MultiValue().StoreValues(int_values);

    ASSERT_TRUE(parser.Parse(SplitString("app --param1=1 --param1=2 --param1=3")));
    ASSERT_EQ(parser.GetIntValue("param1", 0), 1);
    ASSERT_EQ(int_values[1], 2);
    ASSERT_EQ(int_values[2], 3);
}


TEST(ArgParserTestSuite, MinCountMultiValueTest) {
    ArgParser parser("My Parser");
    std::vector<int> int_values;
    size_t MinArgsCount = 10;
    parser.AddIntArgument('p', "param1").MultiValue(MinArgsCount).StoreValues(int_values);

    ASSERT_FALSE(parser.Parse(SplitString("app --param1=1 --param1=2 --param1=3")));
}


TEST(ArgParserTestSuite, FlagTest) {
    ArgParser parser("My Parser");
    parser.AddFlag('f', "flag1");

    ASSERT_TRUE(parser.Parse(SplitString("app --flag1")));
    ASSERT_TRUE(parser.GetFlag("flag1"));
}


TEST(ArgParserTestSuite, FlagsTest) {
    ArgParser parser("My Parser");
    bool flag3 ;
    parser.AddFlag('a', "flag1");
    parser.AddFlag('b', "flag2").Default(true);
    parser.AddFlag('c', "flag3").StoreValue(flag3);

    ASSERT_TRUE(parser.Parse(SplitString("app -ac")));
    ASSERT_TRUE(parser.GetFlag("flag1"));
    ASSERT_TRUE(parser.GetFlag("flag2"));
    ASSERT_TRUE(flag3);
}


TEST(ArgParserTestSuite, PositionalArgTest) {
    ArgParser parser("My Parser");
    std::vector<int> values;
    parser.AddIntArgument("Param1").MultiValue(1).Positional().StoreValues(values);

    ASSERT_TRUE(parser.Parse(SplitString("app 1 2 3 4 5")));
    ASSERT_EQ(values[0], 1);
    ASSERT_EQ(values[2], 3);
    ASSERT_EQ(values.size(), 5);
}


TEST(ArgParserTestSuite, PositionalAndNormalArgTest) {
    ArgParser parser("My Parser");
    std::vector<int> values;
    parser.AddFlag('f', "flag", "Flag");
    parser.AddIntArgument('n', "number", "Some Number");
    parser.AddIntArgument("Param1").MultiValue(1).Positional().StoreValues(values);

    ASSERT_TRUE(parser.Parse(SplitString("app -n 0 1 2 3 4 5 -f")));
    ASSERT_TRUE(parser.GetFlag("flag"));
    ASSERT_EQ(parser.GetIntValue("number"), 0);
    ASSERT_EQ(values[0], 1);
    ASSERT_EQ(values[2], 3);
    ASSERT_EQ(values.size(), 5);
}


TEST(ArgParserTestSuite, RepeatedParsingTest) {
    ArgParser parser("My Parser");
    parser.AddHelp('h', "help", "Some Description about program");
    parser.AddStringArgument('i', "input", "File path for input file");
    parser.AddStringArgument('o', "output", "File path for output directory");
    parser.AddFlag('s', "flag1", "Read first number");
    parser.AddFlag('p', "flag2", "Read second number");
    parser.AddIntArgument("number", "Some Number");

    ASSERT_TRUE(parser.Parse(SplitString("app --number 2 -s -i test -o=test")));

    if (parser.GetFlag("flag1")) {
      parser.AddIntArgument("first", "First Number");
    } else if (parser.GetFlag("flag2")) {
      parser.AddIntArgument("second", "Second Number");
    }

    ASSERT_TRUE(parser.Parse(SplitString("app --number 2 -s -i test -o=test --first=52")));
    ASSERT_EQ(parser.GetIntValue("first"), 52);
}


TEST(ArgParserTestSuite, HelpTest) {
    ArgParser parser("My Parser");
    parser.AddHelp('h', "help", "Some Description about program");

    ASSERT_TRUE(parser.Parse(SplitString("app --help")));
    ASSERT_TRUE(parser.Help());
}


TEST(ArgParserTestSuite, HelpStringTest) {
    ArgParser parser("My Parser");
    parser.AddHelp('h', "help", "Some Description about program");
    parser.AddStringArgument('i', "input", "File path for input file").MultiValue(1);
    parser.AddFlag('s', "flag1", "Use some logic").Default(true);
    parser.AddFlag('p', "flag2", "Use some logic");
    parser.AddIntArgument("numer", "Some Number");


    ASSERT_TRUE(parser.Parse(SplitString("app --help")));
    // Проверка закоментирована намеренно. Ождиается, что результат вызова функции будет приблизительно такой же,
    // но не с точностью до символа

    // ASSERT_EQ(
    //     parser.HelpDescription(),
    //     "My Parser\n"
    //     "Some Description about program\n"
    //     "\n"
    //     "-i,  --input=<string>,  File path for input file [repeated, min args = 1]\n"
    //     "-s,  --flag1,  Use some logic [default = true]\n"
    //     "-p,  --flag2,  Use some logic\n"
    //     "     --number=<int>,  Some Number\n"
    //     "\n"
    //     "-h, --help Display this help and exit\n"
    // );
}

TEST(ArgParserTestSuite, MixedPositionalTest) {
    ArgParser parser("Parser");

    std::vector<std::string> paths;

    parser.AddArgument<int32_t>('v', "verbose", "Verbose level");
    parser.AddArgument<std::string>("input-path", "Input folder")
        .Positional()
    ;
    parser.AddArgument<std::string>("output-paths", "output files")
        .Positional()
        .MultiValue(1)
        .StoreValues(paths)
    ;

    auto res = parser.Parse(SplitString("App test/ -v 1 out1.txt out2.txt"));
    ASSERT_TRUE(res);

    ASSERT_EQ(parser.GetArgument<std::string>("input-path"), "test/");

    ASSERT_EQ(paths.size(), 2);
    ASSERT_EQ(paths[0], "out1.txt");
    ASSERT_EQ(paths[1], "out2.txt");
}

TEST(ArgParserTestSuite, MixedShortNameTest) {
    ArgParser parser("Parser");

    parser.AddArgument<CountedFlag>('v', "verbose", "Verbose level");
    parser.AddArgument<bool>('b', "based");
    parser.AddArgument<int32_t>('c', "amount");

    auto res = parser.Parse(SplitString("app -vbvc 10"));
    ASSERT_TRUE(res);

    ASSERT_EQ(parser.GetArgument<CountedFlag>("verbose").GetCount(), 2);
    ASSERT_TRUE(parser.GetArgument<bool>("based"));
    ASSERT_EQ(parser.GetArgument<int32_t>("amount"), 10);
}

TEST(ArgParserTestSuite, CountedFlagTest) {
    ArgParser parser("parser");

    parser.AddArgument<CountedFlag>('v', "verbose", "Verbose level");

    auto res = parser.Parse(SplitString("app -vvv -v --verbose -v"));

    ASSERT_TRUE(res);
    ASSERT_EQ(parser.GetArgument<CountedFlag>("verbose").GetCount(), 6);
}

enum class Enumerator {
    X, Y, Z
};

template<>
struct ClassName<Enumerator> {
    constexpr std::string operator()() {
        return "Enumerator";
    }
};

template<>
struct ToStringTrait<Enumerator> {
    std::expected<std::string, std::string> operator() (Enumerator e) {
        switch (e) {
            case Enumerator::X: return "X";
            case Enumerator::Y: return "Y";
            case Enumerator::Z: return "Z";
            default: return std::unexpected("mysterious error...");
        }
    }
};

template<>
struct FromStringTrait<Enumerator> {
    std::expected<Enumerator, std::string> operator() (std::string_view str) {
        if (str.size() != 1) return std::unexpected("bad args count");
        switch (str[0]) {
            case 'X': return Enumerator::X;
            case 'Y': return Enumerator::Y;
            case 'Z': return Enumerator::Z;
            default: return std::unexpected("unknown enum value");
        }
    }
};

TEST(ArgParserTestSuite, CustomEnumParseTest) {
    ArgParser parser("parser");

    Enumerator place = Enumerator::Y;

    parser.AddArgument<Enumerator>('a', "main-axis", "main supported axis")
        .StoreValue(place)
    ;

    auto res = parser.Parse(SplitString("app --main-axis=X"));

    ASSERT_TRUE(res);
    ASSERT_EQ(place, Enumerator::X);
}

TEST(ArgParserTestSuite, CustomMultipleEnumParseTest) {
    ArgParser parser("parser");

    std::vector<Enumerator> axis_order;

    parser.AddArgument<Enumerator>('a', "axis", "axis order")
        .StoreValues(axis_order)
        .MultiValue(3)
    ;

    auto res = parser.Parse(SplitString("app --axis=X -a Y -a Z"));

    ASSERT_TRUE(res);
    ASSERT_EQ(axis_order.size(), 3);
    ASSERT_EQ(axis_order[0], Enumerator::X);
    ASSERT_EQ(axis_order[1], Enumerator::Y);
    ASSERT_EQ(axis_order[2], Enumerator::Z);
}
