#include <iostream>
#include <vector>
#include <cassert>
#include <numeric>
#include <ranges>

#include "util.hpp"
#include "Matrix.hpp"
#include "concepts.hpp"

struct Pos {
    int x, y;
    Pos operator+(const Pos &other) const {
        return {x + other.x, y + other.y};
    }
};

inline constexpr std::array<Pos, 4> Movement = {Pos{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
inline constexpr auto Obstacle = '#';
inline constexpr std::array Markers = {0b0001, 0b0010, 0b0100, 0b1000};

bool isAnyMarker(int i) {
    return (i != Obstacle) and (i & 0b1111);
}

bool isMarker(int i, int marker) {
    return i & marker;
}


template <matrix_like M>
bool inField(const Pos& pos, const M &field) {
    return pos.x >= 0 and pos.x < static_cast<int>(field.numColumns()) and
           pos.y >= 0 and pos.y < static_cast<int>(field.numRows());
}

auto walk(Matrix<int> field, Pos posGuard) -> std::pair<Matrix<int>, bool> {
    unsigned move = 0;
    while (true) {
        auto &posVal = field.at(posGuard.y, posGuard.x);
        if (isMarker(posVal, Markers[move])) {
            return {std::move(field), true};
        }
        posVal |= Markers[move];
        auto next = posGuard + Movement[move];
        if (not inField(next, field)) {
            break;
        }

        if (field.at(next.y, next.x) == Obstacle) {
            move = (move + 1) % 4;
        } else {
            posGuard = next;
        }
    }

    return {std::move(field), false};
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
    std::size_t numRows = 0, numCols = 0;
    Pos posGuard{0, 0};
    while (std::getline(input, line)) {
        content += line;
        auto res = std::ranges::find(line, '^');
        if (res != line.end()) {
            posGuard.x = static_cast<int>(res - line.begin());
            posGuard.y = static_cast<int>(numRows);
        }

        ++numRows;
        numCols = line.length();
    }

    const Matrix<int> field(numRows, numCols,
                            content | std::views::transform([](auto c) { return c == Obstacle ? c : 0; }));
    const auto [firstWalk, _] = walk(field, posGuard);
    auto markerProjection = firstWalk.rawData() | std::views::transform([](int c) {return isAnyMarker(c);}) | std::views::common;
    auto sum = std::accumulate(markerProjection.begin(), markerProjection.end(), 0);
    std::cout << "sum = " << sum << std::endl;
    unsigned numLoops = 0;
    for (auto [row, col, val] : firstWalk.elements()) {
        if (static_cast<unsigned>(posGuard.x) == col and static_cast<unsigned>(posGuard.y) == row) {
            continue;
        }

        if (isAnyMarker(val)) {
            auto fieldCopy = field;
            fieldCopy(row, col) = Obstacle;
            auto [res, isLoop] = walk(std::move(fieldCopy), posGuard);
            numLoops += isLoop;
            if (isLoop) {
                res(row, col) = -1;
            }
        }
    }

    std::cout << "numLoops = " << numLoops << std::endl;
    return 0;
}
