#include <iostream>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <Iterators.hpp>

#include "util.hpp"

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "Specify the input file" << std::endl;
        std::exit(1);
    }

    std::ifstream input(argv[1]);
    if (!input.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        std::exit(1);
    }

    std::vector<int> left, right;
    std::unordered_map<int, int> occ;
    int lVal, rVal;
    while (input >> lVal >> rVal) {
        left.emplace_back(lVal);
        right.emplace_back(rVal);
        ++occ[rVal];
    }

    std::ranges::sort(left);
    std::ranges::sort(right);
    int sum = 0;
    int simScore = 0;
    for (auto [l, r] : iterators::zip(left, right)) {
        sum += std::abs(l - r);
        simScore += l * occ[l];
    }

    std::cout << "diff sum: " << sum << std::endl;
    std::cout << "sim score: " << simScore << std::endl;
    return 0;
}