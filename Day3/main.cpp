#include <iostream>
#include <vector>
#include <regex>

#include "util.hpp"
#include "concepts.hpp"

int mul(const std::string &instruction) {
    std::regex regex(R"((\d+),(\d+))");
    std::smatch match;
    std::regex_search(instruction, match, regex);
    if (match.size() != 3) { // I really don't get the c++ regex interface
        throw std::runtime_error("invalid instruction");
    }

    return std::stoi(match[1].str()) * std::stoi(match[2].str());
}


int main(int argc, char **argv) {
    using namespace std::views;
    if (argc != 2) {
        std::cerr << "Specify the input file" << std::endl;
        std::exit(1);
    }

    std::ifstream input(argv[1]);
    if (!input.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        std::exit(1);
    }

    std::string line;
    std::string content;
    while (std::getline(input, line)) {
        content += line;
    }

    const std::regex mulRegex(R"(don't\(\)|do\(\)|mul\(\d{1,3},\d{1,3}\))");
    auto mulBegin = std::sregex_iterator(content.begin(), content.end(), mulRegex);
    auto mulEnd = std::sregex_iterator();
    int sum = 0;
    int sumConditional = 0;
    bool doFlag = true;
    for (auto mulIt = mulBegin; mulIt != mulEnd; ++mulIt) {
        auto match = mulIt->str();
        if (match == "do()") {
            doFlag = true;
        } else if (match == "don't()") {
            doFlag = false;
        } else {
            sum += mul(match);
            sumConditional += mul(match) * doFlag;
        }

    }

    std::cout << "sum of products " << sum << std::endl;
    std::cout << "sum of products conditioned " << sumConditional << std::endl;
    return 0;
}
