#include <iostream>
#include <vector>
#include <cassert>
#include <numeric>
#include <ranges>
#include <sstream>
#include <deque>

#include "util.hpp"
#include "Matrix.hpp"
#include "concepts.hpp"

inline constexpr int Empty = -1;
inline constexpr int Invalid = -2;

template<std::ranges::range Range, typename T>
void printRange(const Range &range, T const *begin) {
    for (const auto &val : range) {
        std::cout << std::distance(begin, &val) << " ";
    }

    std::cout << std::endl;
    for (const auto &val : range) {
        std::cout << std::setw(5) <<val << " ";
    }

    std::cout << std::endl;
}

auto toBlockRepresentation(const std::string &line) -> std::vector<int> {
    std::vector<int> ret;
    for (auto [idx, size]: iterators::enumerate(line | std::views::transform([](char c) { return c - '0'; }), 0)) {
        const bool isFile = idx % 2 == 0;
        const int id = idx / 2;
        for (int i = 0; i < size; ++i) {
            ret.emplace_back(isFile ? id : Empty);
        }
    }

    return ret;
}

auto defragment(const std::vector<int> &block) -> std::vector<int> {
    auto ret = block;
    auto pos = ret.begin();
    auto back = ret.end() - 1;
    while (true) {
        while (*pos != Empty) {
            ++pos;
        }

        while (*back == Empty) {
            --back;
        }

        if (back <= pos) {
            return ret;
        }

        std::swap(*pos, *back);
    }
}

template<concepts::typed_range<int> A, concepts::typed_range<int> B>
void swapRanges(A &&range1, B &&range2) {
    //assert(std::ranges::size(range1) == std::ranges::size(range2));
    //std::ranges::swap_ranges(std::forward<A>(range1), std::forward<B>(range2));
    for (auto [a, b] : iterators::zip(std::forward<A>(range1), std::forward<B>(range2))) {
        std::swap(a, b);
    }
}

template<concepts::typed_range<int> R, typename Fun>
void foreachBlock(R &data, Fun &&fun, bool unique = false) {
    assert(not std::ranges::empty(data));
    auto blockStart = std::ranges::begin(data);
    int id = *blockStart;
    for (auto it = std::ranges::begin(data); it != std::ranges::end(data); ++it) {
        if (id != *it) {
            std::ranges::subrange block(blockStart, it);
            blockStart = it;
            if (not std::forward<Fun>(fun)(block)) {
                return;
            }

            id = *it;
        }
    }

    std::ranges::subrange lastBlock(blockStart, std::ranges::end(data));
    std::forward<Fun>(fun)(lastBlock);
}

unsigned numFiles(const std::vector<int> &block) {
    unsigned ret = 0;
    foreachBlock(block, [&ret](const auto &range) {
        if (not std::ranges::empty(range) and *std::ranges::begin(range) != Empty) {
            ++ret;
        }

        return true;
    });

    return ret;
}

auto defragmentBlocks(const std::vector<int> &block) -> std::vector<int> {
    namespace r = std::ranges;
    namespace v = std::views;
    std::array<std::deque<std::vector<int>::iterator>, 9> freeSpaceMap;
    auto ret = block;
    foreachBlock(ret, [&freeSpaceMap](const auto &range) {
        if (not std::ranges::empty(range) and *std::ranges::begin(range) == Empty) {
            freeSpaceMap.at(r::size(range) - 1).emplace_back(r::begin(range));
        }

        return true;
    });

    auto rView = ret | v::reverse;
    foreachBlock(rView,
        [&freeSpaceMap, &ret](const auto &range) {
            //std::cout << "got range" << std::endl;
            //printRange(range);
            if (std::ranges::empty(range) or *std::ranges::begin(range) == Empty) {
                return true;
            }

            auto len = std::ranges::size(range);
            auto entry = std::ranges::find_if(freeSpaceMap | v::drop(len - 1),
                                              [](const auto &list) { return not list.empty(); });
            if (entry != freeSpaceMap.end()) {
                auto blockIt = entry->front();
                entry->pop_front();
                auto freeBlock = v::counted(blockIt, len);
                const auto freeBlockSize = std::distance(freeSpaceMap.begin(), entry) + 1;
                auto sizeDiff = freeBlockSize - len;
                auto freeBegin = std::distance(&ret.front(), &freeBlock.front());
                auto dataBegin = std::distance(&ret.front(), &*range.begin());
                //std::cout << "free block " << std::distance(&ret.front(), &freeBlock.front()) << std::endl;
                //std::cout << "data block " << std::distance(&ret.front(), &*range.begin()) << std::endl;
                if (freeBegin < dataBegin) {
                    swapRanges(freeBlock, range);
                    if (sizeDiff > 0) {
                        freeSpaceMap.at(sizeDiff - 1).emplace_front(blockIt + len);
                        std::ranges::sort(freeSpaceMap.at(sizeDiff - 1));
                    }
                }
            }
            return true;
        });

    return ret;
}

auto defrag2(const std::vector<int> &block) -> std::vector<int> {
    auto ret = block;
    auto rev = ret | std::views::reverse;
    foreachBlock(rev, [&ret](auto &range) {
        if (std::ranges::empty(range) or *std::ranges::begin(range) == Empty) {
            return true;
        }

        foreachBlock(ret, [&ret, &range](auto &freeSpace) {
            if (std::distance(&ret[0], &*freeSpace.begin()) >= std::distance(&ret[0], &*range.begin())) {
                return false;
            }
            if (std::ranges::size(freeSpace) < std::ranges::size(range) or
                *std::ranges::begin(freeSpace) != Empty) {
                return true;
            }

            //std::cout << "got range" << std::endl;
            //printRange(range);
            //printRange(freeSpace);
            auto nf = numFiles(ret);
            auto freeBegin = std::distance(&ret[0], &*freeSpace.begin());
            auto freeEnd = std::distance(&ret[0], &*freeSpace.end());
            auto rBegin = std::distance(&ret[0], &*range.begin());
            auto rEnd = std::distance(&ret[0], &*range.end());
            std::cout << "free from " << freeBegin << " to " << freeEnd << std::endl;
            printRange(freeSpace, &ret[0]);
            std::cout << "data from " << rBegin << " to " << rEnd << std::endl;
            printRange(range, &ret[0]);
            std::ranges::subrange cover(range.begin() - 10, range.end() + 10);
            std::cout << "cover" << std::endl;
            printRange(cover, &ret[0]);
            swapRanges(range, freeSpace | std::views::take(std::ranges::size(range)));
            printRange(cover, &ret[0]);
            std::cout << "-------" << std::endl;
            if (nf != numFiles(ret)) {
                std::exit(1);
            }
            //printRange(ret);
            return false;
        });

        return true;
    });

    return ret;
}

unsigned long checksum(const std::vector<int> &block) {
    unsigned long ret = 0;
    for (auto [idx, fileId]: iterators::enumerate(block)) {
        ret += (fileId != Empty) * idx * fileId;
    }

    return ret;
}

int main() {
    using namespace std::views;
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

    const auto block = toBlockRepresentation(line);
    std::cout << "num files = " << numFiles(block) << std::endl;
    //printRange(block);
    auto defragmented = defragment(block);
    std::cout << "checksum: " << checksum(defragmented) << std::endl;
    auto defragmentedBlocks = defragmentBlocks(block);
    auto defragB2 = defrag2(block);
    std::cout << "num files = " << numFiles(defragmentedBlocks) << std::endl;
    std::cout << "num files = " << numFiles(defragB2) << std::endl;
    //printRange(defragmentedBlocks);
    std::cout << "checksum blocks: " << checksum(defragmentedBlocks) << std::endl;
    std::cout << "checksum blocks: " << checksum(defragB2) << std::endl;
    return 0;
}
