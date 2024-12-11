//
// Created by tim on 07.12.22.
//

#ifndef AOC24_UTIL_HPP
#define AOC24_UTIL_HPP

#include <fstream>
#include <vector>
#include <string>
#include <iterator>
#include <memory>
#include <sstream>
#include <algorithm>
#include <queue>
#include <iomanip>


namespace util {
    namespace impl {
        template<char Delim>
        struct Word : std::string {};

        template<char Delim>
        std::istream &operator>>(std::istream &in, Word<Delim> &word) {
            Word<Delim> part;
            while (std::getline(in, part, Delim) && part.empty()) {}
            word = part;
            return in;
        }
    }
    auto getInputFile(int argc, char **argv) noexcept -> std::fstream;

    template<char Delim>
    auto splitString(const std::string &string) -> std::vector<std::string> {
        std::istringstream iss(string);
        using iter = std::istream_iterator<impl::Word<Delim>>;
        std::vector<std::string> ret(iter{iss}, iter{});
        return ret;
    }

    template<std::ranges::range Range>
    void printRange(const Range &range, int width = 0) {
        for (const auto &val : range) {
            std::cout << std::setw(width) << val << " ";
        }

        std::cout << std::endl;
    }

    template<std::ranges::random_access_range Range, typename T = std::ranges::range_value_t<Range>>
    void printRange(const Range &range, const T* begin) {
        for (const auto &val : range) {
            std::cout << std::distance(begin, &val) << " ";
        }

        std::cout << std::endl;
        printRange(range);
    }

    template<char TrimChar>
    void trim_in_place(std::string &s) {
        auto finder = [](auto c) { return c == TrimChar; };
        s.erase(s.begin(), std::find_if_not(s.begin(), s.end(), finder));
        s.erase(std::find_if_not(s.rbegin(), s.rend(), finder).base(), s.end());
    }

    template<char TrimChar>
    std::string trim(const std::string &s) {
        auto copy = s;
        trim_in_place<TrimChar>(copy);
        return copy;
    }


    template<std::integral T>
    T fastLog10(T x) noexcept {
        T result = 0;
        while (x >= 10) {
            x /= 10;
            ++result;
        }
        return result;
    }

    template<std::integral T, T Base>
    T fastPow(T exp) {
        T result = 1;
        while (exp--) {
            result *= Base;
        }

        return result;
    }

    template <std::equality_comparable T>
    class SearchNode {
    public:
        using NodePtr = std::shared_ptr<SearchNode>;
        template<typename T_>
        SearchNode(T_ state, NodePtr parent, unsigned pathCost) : state(std::forward<T_>(state)), parent(std::move(parent)),
                                                                  pathCost(pathCost) {}

        template<typename T_>
        SearchNode(T_ state, NodePtr parent) : SearchNode(std::forward<T_>(state), std::move(parent), 0) {}

        bool operator==(const SearchNode &other) const {
            return state == other.state;
        }

        const T state;
        NodePtr parent;
        unsigned pathCost = 0;
    };

    template<typename T>
    using NodePtr = std::shared_ptr<SearchNode<T>>;

    template<typename H, typename T>
    concept HeuristicFunction = requires(H instance, SearchNode<T> node) {
        {instance(node.state)} -> std::totally_ordered;
    };


    template<typename T, HeuristicFunction<T> H>
    struct NodeCompare {
        template<typename H_>
        constexpr explicit NodeCompare(H_ && h) : h(std::forward<H_>(h)) {}

        constexpr auto operator()(const NodePtr<T> &lhs, const NodePtr<T> &rhs) const {
            return f(lhs) > f(rhs);
        }

    private:
        [[nodiscard]] constexpr auto f(const NodePtr<T> &n) const {
            return n->pathCost + h(n->state);
        }

        H h;
    };

    template<typename E, typename T>
    concept ExpandFunction = requires(E instance, SearchNode<T> node) {
        requires std::convertible_to<std::ranges::range_value_t<decltype(instance(node.state))>, T>;
    };

    template<typename G, typename T>
    concept GoalTest = requires(G instance, T state) {
        { instance(state) } -> std::convertible_to<bool>;
    };

    template<typename T, GoalTest<T> GoalFun, ExpandFunction<T> ExpFun, HeuristicFunction<T> HFun>
    auto aStar(const NodePtr<T> &start, const GoalFun &goalTest, const ExpFun &expand, HFun &&h) -> NodePtr<T> {
        using NPtr = NodePtr<T>;
        std::vector<NPtr> visited;
        NodeCompare<T, HFun> compare(std::forward<HFun>(h));
        std::priority_queue fringe(compare, std::vector{start});
        while (not fringe.empty()) {
            auto current = std::move(const_cast<NPtr &>(fringe.top()));
            fringe.pop();
            if (goalTest(current->state)) {
                return current;
            }

            auto res = std::find_if(visited.begin(), visited.end(),
                                    [current](const auto &elem) { return *current == *elem; });
            if (res != visited.end()) {
                continue;
            }

            visited.emplace_back(current);
            auto neighbours = expand(current->state);
            for (auto &n : neighbours) {
                auto g = current->pathCost + 1;
                auto nPtr = std::make_shared<SearchNode<T>>(std::move(n), current, g);
                fringe.emplace(std::move(nPtr));
            }
        }

        return nullptr;
    }
}

#endif //AOC24_UTIL_HPP
