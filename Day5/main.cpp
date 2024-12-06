#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <cassert>
#include <ranges>

#include "util.hpp"
#include "concepts.hpp"

using Successors = std::unordered_map<int, std::unordered_set<int>>;

bool updateCorrect(const std::vector<int> &update, const Successors &successors) {
    std::vector<int> placed;
    for (auto page : update) {
        for (auto p : placed) {
            if (successors.contains(page) and successors.at(page).contains(p)) {
                return false;
            }
        }

        placed.emplace_back(page);
    }

    return true;
}

auto fixUpdate(const std::vector<int> &update, const Successors &successors) -> std::vector<int> {
    auto copy = update;
    std::ranges::sort(copy, [&successors](auto lhs, auto rhs) {
        return successors.contains(lhs) and successors.at(lhs).contains(rhs);
    });
    return copy;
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
    bool secondSection = false;
    std::vector<std::vector<int>> updates;
    Successors successors;
    while (std::getline(input, line)) {
        if (line.empty()) {
            secondSection = true;
            continue;
        }

        if (not secondSection) {
            auto rule = util::splitString<'|'>(line) | transform([](auto &s) {return std::stoi(s);});
            assert(rule.size() == 2);
            successors[rule.front()].emplace(rule.back());
        } else {
            auto numbers = util::splitString<','>(line) | transform([](auto &s) {return std::stoi(s);});
            updates.emplace_back(numbers.begin(), numbers.end());
        }
    }

    unsigned sum = 0;
    unsigned correctedSum = 0;
    for (const auto &update : updates) {
        bool correct = updateCorrect(update, successors);
        if (correct) {
            sum += update[update.size() / 2];
        } else {
            auto fixed = fixUpdate(update, successors);
            correctedSum += fixed[fixed.size() / 2];
        }
    }

    std::cout << "sum: " << sum << std::endl;
    std::cout << "correctedSum: " << correctedSum << std::endl;
    return 0;
}
