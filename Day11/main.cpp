#include <iostream>
#include <vector>
#include <cassert>
#include <numeric>
#include <ranges>
#include <sstream>
#include <variant>

#include "util.hpp"
#include "Matrix.hpp"
#include "Profiler.hpp"
#include "concepts.hpp"

using Int = unsigned long;
constexpr auto LookupSize = 40;
using LookUp = Matrix<Int>;

#define MAYBE_LOOKUP(num) if (nullptr != lookup and iteration < LookupSize) { return (*lookup)(num, iteration); }

Int expand0(unsigned iteration, const LookUp *);
Int expand1(unsigned iteration, const LookUp *);
Int expand2(unsigned iteration, const LookUp *);
Int expand3(unsigned iteration, const LookUp *);
Int expand4(unsigned iteration, const LookUp *);
Int expand5(unsigned iteration, const LookUp *);
Int expand6(unsigned iteration, const LookUp *);
Int expand7(unsigned iteration, const LookUp *);
Int expand8(unsigned iteration, const LookUp *);
Int expand9(unsigned iteration, const LookUp *);

Int baseExpansion(unsigned iteration, unsigned delay = 1) noexcept {
    if (iteration < delay) { return 1; }
    return 1 << (iteration - delay);
}

Int expand0(unsigned iteration, const LookUp* lookup = nullptr) {
    if (iteration == 0) { return 1; }
    MAYBE_LOOKUP(0)
    return expand1(iteration - 1, lookup);
}

Int expand1(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(1)
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }
    auto shiftedIt = iteration - 3;
    return 2 * expand2(shiftedIt, lookup) + expand0(shiftedIt, lookup) + expand4(shiftedIt, lookup);
}

Int expand2(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(2)
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }
    auto shiftedIt = iteration - 3;
    return 2 * expand4(shiftedIt, lookup) + expand0(shiftedIt, lookup) + expand8(shiftedIt, lookup);
}

Int expand3(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(3)
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }
    auto shiftedIt = iteration - 3;
    return expand6(shiftedIt, lookup) + expand0(shiftedIt, lookup) + expand7(shiftedIt, lookup) + expand2(shiftedIt, lookup);
}

Int expand4(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(4)
    if (iteration <= 3) {
        return baseExpansion(iteration);
    }
    auto shiftedIt = iteration - 3;
    return expand8(shiftedIt, lookup) + expand0(shiftedIt, lookup) + expand9(shiftedIt, lookup) + expand6(shiftedIt, lookup);
}

Int expand5(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(5)
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }
    auto shiftedIt = iteration - 5;
    return 2 * expand2(shiftedIt, lookup) + 2 * expand0(shiftedIt, lookup) + expand4(shiftedIt, lookup) + 3 * expand8(shiftedIt, lookup);
}

Int expand6(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(6)
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }
    auto shiftedIt = iteration - 5;
    return expand2(shiftedIt, lookup) + 2 * expand4(shiftedIt, lookup) + 2 * expand5(shiftedIt, lookup) + expand6(shiftedIt, lookup) +
           expand7(shiftedIt, lookup) + expand9(shiftedIt, lookup);
}

Int expand7(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(7)
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }
    auto shiftedIt = iteration - 5;
    return expand0(shiftedIt, lookup) + 2 * expand2(shiftedIt, lookup) + expand3(shiftedIt, lookup) + 2 * expand6(shiftedIt, lookup) +
           expand7(shiftedIt, lookup) + expand8(shiftedIt, lookup);
}

Int expand8(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(8)
    if (iteration <= 4) {
        return baseExpansion(iteration, 2);
    }

    if (iteration == 5) {
        return 7;
    }
    auto shiftedIt = iteration - 5;
    return 2 * expand2(shiftedIt, lookup) + expand3(shiftedIt, lookup) + expand6(shiftedIt, lookup) + 2 * expand7(shiftedIt, lookup) +
           expand8(shiftedIt + 1, lookup);
}

Int expand9(unsigned iteration, const LookUp* lookup = nullptr) {
    MAYBE_LOOKUP(9)
    if (iteration <= 5) {
        return baseExpansion(iteration, 2);
    }
    auto shiftedIt = iteration - 5;
    return expand1(shiftedIt, lookup) + expand3(shiftedIt, lookup) + expand4(shiftedIt, lookup) + 2 * expand6(shiftedIt, lookup) +
           2 * expand8(shiftedIt, lookup) + expand9(shiftedIt, lookup);
}

inline constexpr std::array ExpandFunctions{
    expand0, expand1, expand2, expand3, expand4, expand5, expand6, expand7, expand8, expand9
};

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

Int expand(Int num, unsigned iteration, const LookUp &lookUp) {
    if (iteration == 0) {
        return 1;
    }

    auto len = util::fastLog10(num) + 1;
    if (len % 2 == 0) {
        Int left, right;
        {
            auto exponential = util::fastPow<Int, 10>(len / 2);
            left = num / exponential;
            right = num % exponential;
        }
        return expand(left, iteration - 1, lookUp) + expand(right, iteration - 1, lookUp);
    }

    if (len == 1) {
        return ExpandFunctions[num](iteration, &lookUp);
    }

    return expand(num * 2024, iteration - 1, lookUp);
}

Int expandv2(Int num, unsigned iteration, const LookUp &lookUp) {
    if (iteration == 0) {
        return 1;
    }

    if (num == 0) {
        return expandv2(1, iteration - 1, lookUp);
    }

    auto len = util::fastLog10(num) + 1;
    if (len % 2 == 0) {
        Int left, right;
        {
            auto exponential = util::fastPow<Int, 10>(len / 2);
            left = num / exponential;
            right = num % exponential;
        }
        return expandv2(left, iteration - 1, lookUp) + expandv2(right, iteration - 1, lookUp);
    }

    if (len == 1 and iteration < LookupSize) {
        return lookUp(num, iteration);//return ExpandFunctions[num](iteration, &lookUp);
    }

    return expandv2(num * 2024, iteration - 1, lookUp);
}



int main() {
    using namespace std::views;
    constexpr auto NumBlinksPart1 = 25;
    constexpr auto NumBlinksPart2 = 75;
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
    const std::vector<Int> initialConfiguration(parts.begin(), parts.end());
    LookUp lookUp(10, LookupSize);
    for (unsigned i = 0; i < 10; ++i) {
        for (unsigned j = 0; j < LookupSize; ++j) {
            lookUp.at(i, j) = ExpandFunctions[i](j, nullptr);
        }
    }

    auto configuration = initialConfiguration;
    for (int i = 0; i < NumBlinksPart1; ++i) {
        configuration = step(configuration);
    }

    std::cout << "num stones after " << NumBlinksPart1 << " blinks: " << configuration.size() << std::endl;
    util::StopWatch sw;
    Int numStones = 0;
    for (auto val : initialConfiguration) {
        numStones += expand(val, NumBlinksPart2, lookUp);
    }

    std::cout << "num stones after " << NumBlinksPart2 << " iterations : " << numStones << std::endl;
    std::cout << "time elapsed v1 " << sw.elapsed<std::chrono::milliseconds>() << " ms" << std::endl;
    numStones = 0;
    sw.start();
    for (auto val : initialConfiguration) {
        numStones += expandv2(val, NumBlinksPart2, lookUp);
    }

    std::cout << "num stones after " << NumBlinksPart2 << " iterations : " << numStones << std::endl;
    std::cout << "time elapsed v2 " << sw.elapsed<std::chrono::milliseconds>() << " ms" << std::endl;
    return 0;
}
