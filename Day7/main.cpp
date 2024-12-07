#include <iostream>
#include <vector>
#include <cassert>
#include <numeric>
#include <ranges>
#include <variant>
#include <cmath>
#include <Profiler.hpp>

#include "util.hpp"
#include "Matrix.hpp"

using Int = long;

struct Plus {
    Int operator()(Int x, Int y) const {
        return x + y;
    }
};

struct Times {
    Int operator()(Int x, Int y) const {
        return x * y;
    }
};

Int fastPow(Int base, Int exp) {
    Int result = 1;
    while (exp--) {
        result *= base;
    }

    return result;
}

Int fastLog10(Int x) {
    Int result = 0;
    while (x >= 10) {
        x /= 10;
        ++result;
    }

    return result;
}

struct Concat {
    Int operator()(Int x, Int y) const {
        Int lenY = fastLog10(y) + 1;
        return x * fastPow(10, lenY) + y;
    }
};

template<concepts::callable_r<Int, Int, Int> ...Op>
struct Operator : std::variant<Op...> {
    Int operator()(Int x, Int y) const {
        return std::visit([=](const auto &op) { return op(x, y); }, *this);
    }
};

template<concepts::same_template<Operator> Op>
Int evaluate(const std::vector<Int> &numbers, const std::vector<Op> &operators) {
    assert(numbers.size() > 2);
    assert(operators.size() == numbers.size() - 2);
    Int res = operators.front()(numbers[1], numbers[2]);
    for (auto [n, op] : iterators::zip(numbers | std::views::drop(3), operators | std::views::drop(1))) {
        res = op(res, n);
    }

    return res;
}

bool isPlusTimes(const std::vector<Int> &values) {
    using Op = Operator<Plus, Times>;
    const std::size_t numOperators = values.size() - 2;
    const std::size_t numConstellations = 2 << (numOperators - 1);
    std::vector operators(numOperators, Op(Plus{}));
    std::size_t constellation = 0;
    Int res = evaluate(values, operators);
    while (constellation != numConstellations and res != values.front()) {
        for (Int i = 0; i < numOperators; ++i) {
            operators[i] = (constellation & 1 << i) ? Op(Times{}) : Op(Plus{});
        }

        res = evaluate(values, operators);
        ++constellation;
    }

    return res == values.front();
}

bool isSolvable(const std::vector<Int> &values) {
    using Op = Operator<Plus, Times, Concat>;
    constexpr std::array Ops{Op(Plus{}), Op(Times{}), Op(Concat{})};
    const std::size_t numOperators = values.size() - 2;
    const std::size_t numConstellations = fastPow(3, numOperators);
    std::vector operators(numOperators, Op(Plus{}));
    std::size_t constellation = 0;
    Int res = evaluate(values, operators);
    while (constellation != numConstellations and res != values.front()) {
        for (Int i = 0; i < numOperators; ++i) {
            auto opIdx = (constellation / fastPow(3, i) % 3);
            operators[i] = Ops[opIdx];
        }

        res = evaluate(values, operators);
        ++constellation;
    }

    return res == values.front();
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
    std::vector<std::vector<Int>> rows;
    while (std::getline(input, line)) {
        std::vector<Int> numbers;
        auto parts = util::splitString<':'>(line);
        assert(parts.size() == 2);
        auto operands = util::splitString<' '>(parts.back());
        numbers.reserve(operands.size() + 1);
        numbers.emplace_back(std::stol(parts.front()));
        std::ranges::copy(operands | std::views::transform([](const auto &s) { return std::stol(s); }),
                          std::back_inserter(numbers));
        rows.emplace_back(std::move(numbers));
    }

    Int sum = 0;
    Int sumSolvable = 0;
    util::StopWatch sw;
    for (const auto &row : rows) {
        bool plusTimes = isPlusTimes(row);
        if (plusTimes) {
            sum += row.front();
        } else {
            sumSolvable += isSolvable(row) * row.front();
        }
    }

    std::cout << "Sum: " << sum << std::endl;
    std::cout << "SumSolvable: " << sumSolvable + sum << std::endl;
    std::cout << "elapsed time " << sw.elapsed<std::chrono::milliseconds>() << "ms" << std::endl;
    return 0;
}
