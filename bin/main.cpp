#include <cstdio>
#include <cstdlib>
#include <functional>

#include <iostream>
#include <numeric>

#include "lib/ArgParser.h"

#include <string>
#include <sstream>
#include <fstream>
#include <vector>

#include <expected>

#define ASSERT_EQ(v1, v2) std::cout << #v1 " =? " #v2 " | " << ((v1) == (v2)) << std::endl;
#define ASSERT_TRUE(v) ASSERT_EQ(v, true)
#define ASSERT_FALSE(v) ASSERT_EQ(v, false)

std::vector<std::string> SplitString(const std::string& str) {
    std::istringstream iss(str);

    std::vector<std::string> res;
    while (!iss.eof()) {
        std::string s; iss >> s;
        res.push_back(s);
    }

    return res;
}

int main(int argc, char** argv) {

    ArgumentParser::ArgParser parser("My Parser");
    parser.AddHelp('h', "help", "Some Description about program");
    parser.AddStringArgument('i', "input", "File path for input file");
    parser.AddStringArgument('o', "output", "File path for output directory");
    parser.AddFlag('s', "flag1", "Read first number");
    parser.AddFlag('p', "flag2", "Read second number");
    parser.AddIntArgument("number", "Some Number");


    std::cout << parser.HelpDescription() << std::endl;
}
