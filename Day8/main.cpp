#include <iostream>
#include <vector>
#include <cassert>
#include <numeric>
#include <ranges>
#include <unordered_map>

#include "util.hpp"
#include "Matrix.hpp"
#include "concepts.hpp"

inline constexpr auto Antinode = '#';
inline constexpr auto Emtpy = '.';

int gcd(int a, int b) {
    return b == 0 ? a : gcd(b, a % b);
}

struct Vec2d {
    int x, y;
    constexpr Vec2d(int x, int y) noexcept: x(x), y(y) {}
    Vec2d operator+(const Vec2d& rhs) const noexcept {
        return Vec2d(x + rhs.x, y + rhs.y);
    }

    Vec2d operator-(const Vec2d& rhs) const noexcept {
        return Vec2d(x - rhs.x, y - rhs.y);
    }

    Vec2d operator*(int len) const noexcept {
        return Vec2d(x * len, y * len);
    }

    int len() {
        return static_cast<int>(std::sqrt(x * x + y * y));
    }

    Vec2d normalize() {
        auto gcdVal = gcd(x, y);
        return {x / gcdVal, y / gcdVal};
    }

};

auto getAntinodes(const Vec2d &a1, const Vec2d &a2) -> std::pair<Vec2d, Vec2d> {
    return {(a1 - a2) * 2 + a2, (a2 - a1) * 2 + a1};
}

bool markAntinode(Matrix<char> &map, const Vec2d &pos) {
    if (pos.x >= 0 and pos.x < static_cast<int>(map.numColumns()) and
        pos.y >= 0 and pos.y < static_cast<int>(map.numRows())) {
        map.at(pos.y, pos.x) = Antinode;
        return true;
    }

    return false;
}

void placeHarmonicMarkersOnLine(Matrix<char> &map, const Vec2d &a1, const Vec2d &a2) {
    const auto dir = (a1 - a2).normalize();
    auto pos = a2;
    while (markAntinode(map, pos)) {
        pos = pos + dir;
    }

    pos = a2 - dir;
    while (markAntinode(map, pos)) {
        pos = pos - dir;
    }
}

template<typename Fun>
void placeMarkers(Matrix<char> &map, const std::vector<Vec2d> &antennas, Fun &&placeFunction) {
    for (auto [idx, a1] : iterators::enumerate(antennas)) {
        for (const auto &a2 : antennas | std::views::drop(idx + 1)) {
            std::forward<Fun>(placeFunction)(map, a1, a2);
        }
    }
}

int countAntinodes(const Matrix<char> &map) {
    auto antinodeView = map.rawData() | std::views::transform([](char c) {return c == Antinode; });
    return std::accumulate(antinodeView.begin(), antinodeView.end(), 0);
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
    unsigned numRows = 0, numCols = 0;
    std::unordered_map<char, std::vector<Vec2d>> antennas;
    while (std::getline(input, line)) {
        content += line;
        for (auto [x, c] : iterators::const_enumerate(line)) {
            if (c != Emtpy) {
                antennas[c].emplace_back(x, numRows);
            }
        }

        ++numRows;
        numCols = line.size();
    }

    Matrix<char> mapEx1(numRows, numCols, content);
    Matrix<char> mapEx2(numRows, numCols, content);
    std::cout << mapEx1 << std::endl;
    for (const auto &antennaList : antennas | std::views::values) {
        placeMarkers(mapEx1, antennaList, [](auto &mat, const auto &a1, const auto &a2) {
            auto [an1, an2] = getAntinodes(a1, a2);
            markAntinode(mat, an1);
            markAntinode(mat, an2);
        });

        placeMarkers(mapEx2, antennaList, [](auto &mat, const auto &a1, const auto &a2) {
           placeHarmonicMarkersOnLine(mat, a1, a2);
        });
    }

    std::cout << mapEx1 << std::endl;
    int numAntinodes = countAntinodes(mapEx1);
    std::cout << "num antinodes: " << numAntinodes << std::endl;

    std::cout << mapEx2 << std::endl;
    int numHarmonicAntinodes = countAntinodes(mapEx2);
    std::cout << "num harmonic antinodes: " << numHarmonicAntinodes << std::endl;
    return 0;
}
