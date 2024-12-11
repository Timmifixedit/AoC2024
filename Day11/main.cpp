#include <iostream>
#include <vector>
#include <cassert>
#include <numeric>
#include <ranges>
#include <sstream>
#include <variant>

#include "util.hpp"
#include "Matrix.hpp"
#include "concepts.hpp"

using Int = unsigned long;

Int expand0(unsigned iteration);
Int expand1(unsigned iteration);
Int expand2(unsigned iteration);
Int expand3(unsigned iteration);
Int expand4(unsigned iteration);
Int expand5(unsigned iteration);
Int expand6(unsigned iteration);
Int expand7(unsigned iteration);
Int expand8(unsigned iteration);
Int expand9(unsigned iteration);

Int baseExpansion(unsigned iteration, unsigned delay = 1) noexcept {
    if (iteration < delay) { return 1; }
    return 1 << (iteration - delay);
}

Int expand0(unsigned iteration) {
    if (iteration == 0) { return 1; }
    return expand1(iteration - 1);
}

Int expand1(unsigned iteration) {
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }

    auto shiftedIt = iteration - 3;
    return 2 * expand2(shiftedIt) + expand0(shiftedIt) + expand4(shiftedIt);
}

Int expand2(unsigned iteration) {
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }

    auto shiftedIt = iteration - 3;
    return 2 * expand4(shiftedIt) + expand0(shiftedIt) + expand8(shiftedIt);
}

Int expand3(unsigned iteration) {
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }

    auto shiftedIt = iteration - 3;
    return expand6(shiftedIt) + expand0(shiftedIt) + expand7(shiftedIt) + expand2(shiftedIt);
}

Int expand4(unsigned iteration) {
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }

    auto shiftedIt = iteration - 3;
    return expand8(shiftedIt) + expand0(shiftedIt) + expand9(shiftedIt) + expand6(shiftedIt);
}

Int expand5(unsigned iteration) {
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }

    auto shiftedIt = iteration - 5;
    return 2 * expand2(shiftedIt) + 2 * expand0(shiftedIt) + expand4(shiftedIt) + 3 * expand8(shiftedIt);
}

Int expand6(unsigned iteration) {
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }

    auto shiftedIt = iteration - 5;
    return expand2(shiftedIt) + 2 * expand4(shiftedIt) + 2 * expand5(shiftedIt) + expand6(shiftedIt) +
           expand7(shiftedIt) + expand9(shiftedIt);
}

Int expand7(unsigned iteration) {
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }

    auto shiftedIt = iteration - 5;
    return expand0(shiftedIt) + 2 * expand2(shiftedIt) + expand3(shiftedIt) + 2 * expand6(shiftedIt) +
           expand7(shiftedIt) + expand8(shiftedIt);
}

Int expand8(unsigned iteration) {
    if (iteration <= 4) {
        return baseExpansion(iteration, 2);
    }

    if (iteration == 5) {
        return 7;
    }

    auto shiftedIt = iteration - 5;
    return 2 * expand2(shiftedIt) + expand3(shiftedIt) + expand6(shiftedIt) + 2 * expand7(shiftedIt) +
           expand8(shiftedIt + 1);
}

Int expand9(unsigned iteration) {
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }

    auto shiftedIt = iteration - 5;
    return expand1(shiftedIt) + expand3(shiftedIt) + expand4(shiftedIt) + 2 * expand6(shiftedIt) +
           2 * expand8(shiftedIt) + expand9(shiftedIt);
}


struct Zero {
    bool applicable(Int val) const noexcept {
        return val == 0;
    }

    void apply(Int val, std::vector<Int> &stones) const noexcept {
        assert(val == 0);
        stones.emplace_back(1);
    }
};

struct Split {
    bool applicable(Int val) const noexcept {
        return util::fastLog10(val) % 2;
    }

    void apply(Int val, std::vector<Int> &stones) const noexcept {
        auto len = util::fastLog10(val) + 1;
        auto exponential = util::fastPow<Int, 10>(len / 2);
        auto left = val / exponential;
        auto right = val % exponential;
        stones.emplace_back(left);
        stones.emplace_back(right);
    }
};

struct BaseCase {
    bool applicable(Int) const noexcept {
        return true;
    }

    void apply(Int val, std::vector<Int> &stones) const noexcept {
        stones.emplace_back(val * 2024);
    }
};

template<typename ...Rules>
struct VariantRule : std::variant<Rules...> {
    bool applicable(Int val) const noexcept {
        return std::visit([val](auto &&rule) { return std::forward<decltype(rule)>(rule).applicable(val); }, *this);
    }

    void apply(Int val, std::vector<Int> &stones) const noexcept {
        std::visit([val, &stones](auto &&rule) { std::forward<decltype(rule)>(rule).apply(val, stones); }, *this);
    }
};

using Rule = VariantRule<Zero, Split, BaseCase>;

auto step(const std::vector<Int> &stones) {
    constexpr std::array<Rule, 3> Rules{Zero{}, Split{}, BaseCase{}};
    std::vector<Int> ret;
    for (auto stone : stones) {
        for (auto rule : Rules) {
            if (rule.applicable(stone)) {
                rule.apply(stone, ret);
                break;
            }
        }
    }

    return ret;
}

std::size_t calcNumStones(const std::vector<Int> &stones) {

}

int main() {
    using namespace std::views;
    constexpr auto NumBlinks = 10;
    std::ifstream input(__IFILE__);
    if (!input.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        std::exit(1);
    }

    std::string line;
    if (not std::getline(input, line)) {
        std::cerr << "Failed to read file" << std::endl;
        std::exit(1);
    }

    auto parts = util::splitString<' '>(line) | transform([](const auto& str) { return std::stoi(str); });
    std::vector<Int> configuration(parts.begin(), parts.end());
    util::printRange(configuration);
    for (int i = 0; i < NumBlinks; ++i) {
        util::printRange(configuration);
        std::cout << "iteration " << i << " number of stones " << configuration.size() << std::endl;
        std::cout << "\t\t\t\t\trecursive " << expand4(i) << std::endl;
        configuration = step(configuration);
    }

    util::printRange(configuration);
    std::cout << "num stones after " << NumBlinks << " blinks: " << configuration.size() << std::endl;
    std::cout << "recursive " << expand4(NumBlinks) << std::endl;
    return 0;
}
