#include <iostream>
#include <vector>
#include <cassert>
#include <numeric>
#include <ranges>
#include <sstream>

#include "util.hpp"
#include "Matrix.hpp"
#include "concepts.hpp"

struct Pos {
    int x, y;
    Pos operator+(const Pos &other) const {
        return {x + other.x, y + other.y};
    }

    bool operator==(const Pos &) const = default;
};

class Compare {
    int numCols;
public:
    explicit constexpr Compare(int numRows) noexcept: numCols(numRows) {}

    constexpr std::size_t operator()(const Pos &p1, const Pos &p2) const noexcept {
        return (p1.y * numCols + p1.x) < (p2.y * numCols + p2.x);
    }
};

auto getNeighbors(const Pos &pos, const Matrix<int> &map) -> std::vector<Pos> {
    std::vector<Pos> result;
    result.reserve(4);
    const int altitude = map.at(pos.y, pos.x);
    auto candidates = {pos + Pos{0, 1}, pos + Pos{1, 0}, pos + Pos{0, -1}, pos + Pos{-1, 0}};
    for (const auto &candidate: candidates) {
        if (candidate.x >= 0 and candidate.x < map.numColumns() and
            candidate.y >= 0 and candidate.y < map.numRows() and
            map.at(candidate.y, candidate.x) == altitude + 1) {
            result.emplace_back(candidate);
        }
    }

    return result;
}

auto analyzeTrails(int x, int y, const Matrix<int> &map) -> std::pair<unsigned, unsigned> {
    assert(map.at(y, x) == 0);
    std::vector stack{Pos{x, y}};
    std::vector<Pos> trailEnds;
    while (not stack.empty()) {
        const auto current = stack.back();
        stack.pop_back();
        if (map.at(current.y, current.x) == 9) {
            trailEnds.emplace_back(current);
        } else {
            auto neighbors = getNeighbors(current, map);
            std::ranges::copy(neighbors, std::back_inserter(stack));
        }
    }

    auto numPaths = static_cast<unsigned>(trailEnds.size());
    std::ranges::sort(trailEnds, Compare(static_cast<int>(map.numColumns())));
    auto result = std::ranges::unique(trailEnds);
    trailEnds.erase(result.begin(), result.end());
    return {trailEnds.size(), numPaths};
}


int main() {
    using namespace std::views;
    std::ifstream input(__IFILE__);
    if (!input.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        std::exit(1);
    }

    std::string line;
    std::string content;
    unsigned nRows = 0, nColumns = 0;
    while (std::getline(input, line)) {
        content += line;
        nColumns = line.size();
        ++nRows;
    }

    const Matrix<int> map(nRows, nColumns, content  | std::views::transform([](char c) {return c - '0';}));
    unsigned score = 0;
    unsigned rating = 0;
    for (auto [y, x, altitude] : map.elements()) {
        if (altitude == 0) {
            auto [scoreIncrement, ratingIncrement] = analyzeTrails(static_cast<int>(x), static_cast<int>(y), map);
            score += scoreIncrement;
            rating += ratingIncrement;
        }
    }

    std::cout << "Sum scores: " << score << std::endl;
    std::cout << "Sum ratings: " << rating << std::endl;
    return 0;
}
