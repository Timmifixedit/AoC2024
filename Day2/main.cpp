#include <iostream>
#include <vector>
#include <stdexcept>
#include <ranges>
#include <Iterators.hpp>

#include "util.hpp"
#include "concepts.hpp"

template<concepts::typed_range<int> Tokens>
bool safe(Tokens &&report) {
    auto last = report.front();
    int diff = 0;
    for (auto token: report | std::views::drop(1)) {
        auto newDiff = last - token;
        auto absDiff = std::abs(newDiff);
        if (absDiff > 3 or absDiff < 1 or diff * newDiff < 0) {
            return false;
        }

        last = token;
        diff = newDiff;
    }

    return true;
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
    unsigned numSafe = 0;
    unsigned numDampenedSafe = 0;
    while (std::getline(input, line)) {
        auto parts = util::splitString<' '>(line) | std::views::transform([](const auto &s) { return std::stoi(s); });
        std::vector tokens(parts.begin(), parts.end());
        if (tokens.empty()) {
            throw std::runtime_error("Empty report");
        }

        numSafe += safe(tokens);
        for (int skip = 0; static_cast<std::size_t>(skip) < tokens.size(); skip++) {
            auto tokenRange = iterators::enumerate(tokens) | filter([skip](auto tpl) {
                return static_cast<int>(std::get<0>(tpl)) != skip;
            }) | elements<1>;
            if (safe(tokenRange)) {
                ++numDampenedSafe;
                break;
            }
        }
    }

    std::cout << "num safe: " << numSafe << std::endl;
    std::cout << "num dampened safe: " << numDampenedSafe << std::endl;
    return 0;
}
