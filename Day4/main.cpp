#include <iostream>
#include <vector>
#include <string_view>

#include "util.hpp"
#include "Matrix.hpp"
#include "concepts.hpp"

template<concepts::typed_range<char> Seq>
bool getXmas(const Seq& chars, std::string_view word) {
    return std::ranges::equal(chars | std::views::take(word.size()), word);
}

template<matrix_like M>
bool detectX_Mas(const M& matrix) {
    using namespace std::views;
    if (matrix.numRows() != matrix.numColumns() and matrix.numRows() != 3) {
        throw std::invalid_argument("expected 3x3 matrix");
    }
    return (getXmas(matrix.diag(0), "MAS") or getXmas(matrix.diag(0) | reverse, "MAS")) and
           (getXmas(matrix.adiag(0), "MAS") or getXmas(matrix.adiag(0) | reverse, "MAS"));
}

template<typed_matrix_like<char> M>
unsigned getXmas(const M &matrix, std::ptrdiff_t row, std::ptrdiff_t col) {
    using namespace std::views;
    const auto rRow = static_cast<std::ptrdiff_t>(matrix.numRows()) - row - 1;
    const auto rCol = static_cast<std::ptrdiff_t>(matrix.numColumns()) - col - 1;
    unsigned numResults = 0;
    numResults += getXmas(matrix.row(row) | drop(col), "XMAS");
    numResults += getXmas(matrix.row(row) | reverse | drop(rCol), "XMAS");
    numResults += getXmas(matrix.column(col) | drop(row), "XMAS");
    numResults += getXmas(matrix.column(col) | reverse | drop(rRow), "XMAS");
    numResults += getXmas(matrix.diag(col - row) | drop(std::min(row, col)), "XMAS");
    numResults += getXmas(matrix.diag(col - row) | reverse | drop(std::min(rRow, rCol)), "XMAS");
    numResults += getXmas(matrix.adiag(col - rRow) | drop(std::min(rRow, col)), "XMAS");
    numResults += getXmas(matrix.adiag(col - rRow) | reverse | drop(std::min(row, rCol)), "XMAS");
    return numResults;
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
    std::size_t nRows = 0;
    std::size_t nCols = 0;
    while (std::getline(input, line)) {
        ++nRows;
        nCols = line.size();
        content += line;
    }

    MatrixView matrix(content, nRows, nCols);
    unsigned numXmas = 0;
    unsigned numX_Mas = 0;
    for (auto [row, col, val] : matrix.elements()) {
        if (val == 'X') {
            numXmas += getXmas(matrix, row, col);
        }

        if (row <= matrix.numRows() - 3 and col <= matrix.numColumns() - 3) {
            numX_Mas += detectX_Mas(matrix.block(row, col, 3, 3));
        }
    }

    std::cout << "Number of XMAS: " << numXmas << std::endl;
    std::cout << "Number of X-MAS: " << numX_Mas << std::endl;
    return 0;
}
