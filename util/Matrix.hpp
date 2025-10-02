/**
 * @author Tim Luchterhand
 * @date 21.03.23.
 */

#ifndef AOC24_MATRIX_HPP
#define AOC24_MATRIX_HPP

#include <cmath>
#include <functional>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>
#include <Iterators.hpp>

#include "concepts.hpp"


/**
 * Matrix storage layout types
 */
enum class Layout {
    RowMajor, ColMajor
};

template<typename>
class MatrixView;

namespace detail {
    template<typename Iterator>
    class StrideIterator : public iterators::impl::SynthesizedOperators<StrideIterator<Iterator>> {
        Iterator it;
        typename Iterator::difference_type stride;

    public:
        using value_type = typename Iterator::value_type;
        using reference = typename Iterator::reference;
        using pointer = typename Iterator::pointer;
        using difference_type = typename Iterator::difference_type;
        using iterator_category = typename Iterator::iterator_category;
        using iterator_concept = typename Iterator::iterator_concept;
        using iterator_type = typename Iterator::iterator_type;
        using iterators::impl::SynthesizedOperators<StrideIterator>::operator++;
        using iterators::impl::SynthesizedOperators<StrideIterator>::operator--;

        constexpr StrideIterator() noexcept = default;

        constexpr StrideIterator(Iterator it, difference_type stride) noexcept: it(it), stride(stride) {
        }

        template<typename I>
        constexpr StrideIterator(const StrideIterator<I> &other) noexcept : it(other.getIterator()),
                                                                            stride(other.getStride()) {
        }

        Iterator getIterator() const noexcept {
            return it;
        }

        auto getStride() const noexcept {
            return stride;
        }

        constexpr StrideIterator &operator++() noexcept {
            it += stride;
            return *this;
        }

        constexpr StrideIterator &operator--() noexcept {
            it -= stride;
            return *this;
        }

        constexpr StrideIterator &operator+=(difference_type n) noexcept {
            it += stride * n;
            return *this;
        }

        constexpr StrideIterator &operator-=(difference_type n) noexcept {
            it -= stride * n;
            return *this;
        }

        constexpr difference_type operator-(const StrideIterator &other) const noexcept {
            return static_cast<difference_type>((it - other.it) / other.stride);
        }

        constexpr bool operator==(const StrideIterator &other) const noexcept {
            return it == other.it;
        }

        constexpr reference operator*() const noexcept {
            return *it;
        }

        constexpr reference operator*() noexcept {
            return *it;
        }

        constexpr auto operator->() const noexcept {
            return it.operator->();
        }

        constexpr auto operator->() noexcept {
            return it.operator->();
        }

        constexpr bool operator<(const StrideIterator &other) const noexcept {
            return it < other.it;
        }

        constexpr bool operator>(const StrideIterator &other) const noexcept {
            return it > other.it;
        }
    };

    template<typename Impl>
    class PosIterator {
        std::size_t pos;

        constexpr Impl &getImpl() & noexcept {
            return static_cast<Impl &>(*this);
        }

        constexpr const Impl &getImpl() const & noexcept {
            return static_cast<const Impl &>(*this);
        }

        constexpr Impl &getImpl() && noexcept {
            return static_cast<Impl &&>(*this);
        }

        constexpr const Impl &getImpl() const && noexcept {
            return static_cast<const Impl &&>(*this);
        }

        constexpr PosIterator() noexcept: pos(0) {
        }

        friend Impl;

    public:
        using difference_type = std::ptrdiff_t;

        explicit constexpr PosIterator(std::size_t pos) noexcept : pos(pos) {}

        constexpr Impl &operator++() noexcept {
            ++pos;
            return getImpl();
        }

        constexpr Impl &operator--() noexcept {
            --pos;
            return getImpl();
        }

        constexpr Impl &operator+=(difference_type n) noexcept {
            pos += n;
            return getImpl();
        }

        constexpr Impl &operator-=(difference_type n) noexcept {
            pos -= n;
            return getImpl();
        }

        constexpr difference_type operator-(const Impl &other) const noexcept {
            return static_cast<difference_type>(pos - other.pos);
        }

        constexpr auto operator<=>(const PosIterator &) const = default;
    };

    class ModuloIterator : public PosIterator<ModuloIterator>, public iterators::impl::SynthesizedOperators<ModuloIterator> {
        std::size_t module;

    public:
        using value_type = std::size_t;
        using reference = value_type;
        using iterator_category = std::random_access_iterator_tag;
        using pointer = void;
        using PosIterator<ModuloIterator>::operator++;
        using PosIterator<ModuloIterator>::operator--;
        using iterators::impl::SynthesizedOperators<ModuloIterator>::operator++;
        using iterators::impl::SynthesizedOperators<ModuloIterator>::operator--;

        constexpr ModuloIterator() noexcept: PosIterator(0), module(1) {
        }

        explicit constexpr
        ModuloIterator(std::size_t module, std::size_t pos = 0) noexcept : PosIterator(pos), module(module) {
        }

        constexpr std::size_t operator*() const noexcept {
            return this->pos % module;
        }
    };

    class FractionalIterator : public PosIterator<FractionalIterator>, public iterators::impl::SynthesizedOperators<FractionalIterator>{
        std::size_t denom;

    public:
        using value_type = std::size_t;
        using reference = value_type;
        using iterator_category = std::random_access_iterator_tag;
        using pointer = void;
        using PosIterator<FractionalIterator>::operator++;
        using PosIterator<FractionalIterator>::operator--;
        using iterators::impl::SynthesizedOperators<FractionalIterator>::operator++;
        using iterators::impl::SynthesizedOperators<FractionalIterator>::operator--;

        constexpr FractionalIterator() noexcept: PosIterator(0), denom(1) {
        }

        explicit constexpr
        FractionalIterator(std::size_t denom, std::size_t pos = 0) noexcept : PosIterator(pos), denom(denom) {
        }

        constexpr std::size_t operator*() const noexcept {
            return this->pos / denom;
        }
    };

    template<typename Iterator>
    class HopIterator : public PosIterator<HopIterator<Iterator>>, public iterators::impl::SynthesizedOperators<HopIterator<Iterator>> {
        Iterator base{};
        std::size_t hop;
        std::size_t module;

    public:
        using value_type = typename Iterator::value_type;
        using reference = typename Iterator::reference;
        using pointer = typename Iterator::pointer;
        using difference_type = typename Iterator::difference_type;
        using iterator_category = typename Iterator::iterator_category;
        using iterator_concept = typename Iterator::iterator_concept;
        using iterator_type = typename Iterator::iterator_type;
        using PosIterator<HopIterator<Iterator>>::operator++;
        using PosIterator<HopIterator<Iterator>>::operator--;
        using iterators::impl::SynthesizedOperators<HopIterator>::operator++;
        using iterators::impl::SynthesizedOperators<HopIterator>::operator--;

        constexpr HopIterator() noexcept: PosIterator<HopIterator>(0), hop(1), module(1) {}

        explicit constexpr
        HopIterator(Iterator it, std::size_t hop, std::size_t module, std::size_t pos = 0) noexcept
            : PosIterator<HopIterator>(pos), base(std::move(it)), hop(hop), module(module) {
        }

        constexpr decltype(auto) operator*() const noexcept {
            return base[this->pos % module + (this->pos / module) * hop];
        }

        constexpr decltype(auto) operator*() noexcept {
            return base[this->pos % module + (this->pos / module) * hop];
        }
    };

    template<std::ranges::random_access_range BaseStorage> requires(std::ranges::sized_range<BaseStorage>)
    class ViewStorage {
        BaseStorage &base;
        std::size_t offset;
        std::size_t stride;
        std::size_t module;
        std::size_t numel;

    public:
        constexpr ViewStorage(BaseStorage &base, std::size_t offset, std::size_t stride,
                              std::size_t module, std::size_t numel) noexcept: base(base), offset(offset),
                                                                               stride(stride),
                                                                               module(module), numel(numel) {}

        constexpr auto begin() const noexcept {
            return HopIterator(std::ranges::begin(base) + offset, stride, module);
        }

        constexpr auto begin() noexcept {
            return HopIterator(std::ranges::begin(base) + offset, stride, module);
        }

        constexpr auto end() const noexcept {
            return HopIterator(std::ranges::end(base), stride, module, numel);
        }

        constexpr auto end() noexcept {
            return HopIterator(std::ranges::end(base), stride, module, numel);
        }

        constexpr decltype(auto) operator[](std::size_t pos) const noexcept {
            return begin()[pos];
        }

        constexpr decltype(auto) operator[](std::size_t pos) noexcept {
            return begin()[pos];
        }

        constexpr auto size() const noexcept {
            return numel;
        }
    };

    template<typename Impl>
    class MatrixAccess {
        constexpr Impl &getImpl() noexcept {
            return static_cast<Impl &>(*this);
        }

        constexpr const Impl &getImpl() const noexcept {
            return static_cast<const Impl &>(*this);
        }

        constexpr MatrixAccess() = default;

        constexpr MatrixAccess(std::size_t rows, std::size_t cols, Layout layout) noexcept: nRows(rows), nCols(cols),
            layout(layout) {}

        friend Impl;

    protected:
        std::size_t nRows{}, nCols{};
        Layout layout{};

        constexpr auto rowIterators(std::size_t r) noexcept {
            std::ptrdiff_t stride = layout == Layout::RowMajor ? 1 : this->nRows;
            StrideIterator begin(getImpl().rawData().begin() + index(r, 0), stride);
            StrideIterator end(getImpl().rawData().begin() + index(r, nCols), stride);
            return std::make_pair(begin, end);
        }

        constexpr auto colIterators(std::size_t c) noexcept {
            std::ptrdiff_t stride = layout == Layout::RowMajor ? this->nCols : 1;
            StrideIterator begin(getImpl().rawData().begin() + index(0, c), stride);
            StrideIterator end(getImpl().rawData().begin() + index(nRows, c), stride);
            return std::make_pair(begin, end);
        }

        constexpr std::ptrdiff_t numDiagElements(std::ptrdiff_t d) const noexcept {
            if (d == 0) {
                return std::min(nRows, nCols);
            }

            return d > 0 ? nCols - d : nRows + d;
        }

        constexpr auto diagIterators(std::ptrdiff_t d) noexcept {
            std::ptrdiff_t stride = (layout == Layout::RowMajor ? nCols : nRows) + 1;
            auto offset = d < 0 ? index(-d, 0) : index(0, d);
            auto endOffset = offset + stride * numDiagElements(d);
            StrideIterator begin(getImpl().rawData().begin() + offset, stride);
            StrideIterator end(getImpl().rawData().begin() + endOffset, stride);
            return std::make_pair(begin, end);
        }

        constexpr auto adiagIterators(std::ptrdiff_t d) noexcept {
            std::ptrdiff_t stride = layout == Layout::RowMajor ? 1 - nCols : nRows - 1;
            auto offset = d < 0 ? index(nRows - 1 + d, 0) : index(nRows - 1, d);
            auto endOffset = offset + stride * numDiagElements(d);
            StrideIterator begin(getImpl().rawData().begin() + offset, stride);
            StrideIterator end(getImpl().rawData().begin() + endOffset, stride);
            return std::make_pair(begin, end);
        }

        [[nodiscard]] constexpr std::ptrdiff_t index(std::ptrdiff_t i, std::ptrdiff_t j) const noexcept {
            return i * (layout == Layout::RowMajor ? this->nCols : 1)
                   + j * (layout == Layout::RowMajor ? 1 : this->nRows);
        }

    public:
        /**
         * Element access without bounds checking
         * @param i row index
         * @param j column index
         * @return reference to value
         */
        constexpr decltype(auto) operator()(std::size_t i, std::size_t j) noexcept {
            return getImpl().rawData()[index(i, j)];
        }

        /**
         * @copydoc operator()()
         */
        constexpr decltype(auto) operator()(std::size_t i, std::size_t j) const noexcept {
            return getImpl().rawData()[index(i, j)];
        }

        /**
         * Element access with bounds checking
         * @param i row index
         * @param j column index
         * @return reference to value
         * @throws std::out_of_range if index out of range
         */
        constexpr decltype(auto) at(std::size_t i, std::size_t j) {
            if (i >= nRows || j >= nCols) {
                throw std::out_of_range(std::string(
                    "access element at (" + std::to_string(i) + ", " + std::to_string(j) +
                    ") but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return (*this)(i, j);
        }

        /**
         * \copydoc at
         */
        constexpr decltype(auto) at(std::size_t i, std::size_t j) const {
            return const_cast<MatrixAccess *>(this)->at(i, j);
        }

        /**
         * Get the number of rows
         * @return
         */
        [[nodiscard]] constexpr std::size_t numRows() const noexcept {
            return nRows;
        }

        /**
         * Get the number of columns
         * @return
         */
        [[nodiscard]] constexpr std::size_t numColumns() const noexcept {
            return nCols;
        }

        constexpr Layout getLayout() const noexcept {
            return layout;
        }

        /**
         * Applies a given functor to all elements of the matrix
         * @param functor callable that takes a mutable reference to a matrix element
         */
        constexpr void for_each(auto &&functor) {
            for (auto &&val: getImpl().rawData()) {
                std::forward<decltype(functor)>(functor)(std::forward<decltype(val)>(val));
            }
        }

        /**
         * @copydoc for_each
         */
        constexpr void for_each(auto &&functor) const {
            for (auto &&val: getImpl().rawData()) {
                std::forward<decltype(functor)>(functor)(std::forward<decltype(val)>(val));
            }
        }

        constexpr auto elements() noexcept {
            return iterators::zip(std::ranges::subrange(FractionalIterator(nCols),
                                                        FractionalIterator(nCols, getImpl().rawData().size())),
                                  std::ranges::subrange(ModuloIterator(nCols),
                                                        ModuloIterator(nCols, getImpl().rawData().size())),
                                  getImpl().rawData());
        }

        constexpr auto elements() const noexcept {
            return iterators::zip(std::ranges::subrange(FractionalIterator(nCols),
                                                        FractionalIterator(nCols, getImpl().rawData().size())),
                                  std::ranges::subrange(ModuloIterator(nCols),
                                                        ModuloIterator(nCols, getImpl().rawData().size())),
                                  getImpl().rawData());
        }


        /**
         * equality comparison
         * @param other
         * @return returns true if the matrices have the same dimensions and the same elements (independent of storage
         * layout), else false
         */
        constexpr bool operator==(const MatrixAccess &other) const noexcept {
            if (numRows() != other.numRows() or numColumns() != other.numColumns()) {
                return false;
            }

            for (auto r = 0ul; r < numRows(); ++r) {
                for (auto c = 0ul; c < numColumns(); ++c) {
                    if ((*this)(r, c) != other(r, c)) {
                        return false;
                    }
                }
            }

            return true;
        }

        /**
         * Row view of the matrix without bounds checking
         * @param r row index
         * @return row view of the specified row
         */
        constexpr auto row_unsafe(std::size_t r) noexcept {
            auto [begin, end] = rowIterators(r);
            return std::ranges::subrange(begin, end);
        }

        /**
         * @copydoc row_unsafe()
         */
        constexpr auto row_unsafe(std::size_t r) const noexcept {
            using It = StrideIterator<decltype(getImpl().rawData().begin())>;
            auto [begin, end] = const_cast<MatrixAccess *>(this)->rowIterators(r);
            return std::ranges::subrange(It(begin), It(end));
        }

        /**
         * Column view of the matrix without bounds checking
         * @param c column index
         * @return column view of the specified column
         */
        constexpr auto column_unsafe(std::size_t c) noexcept {
            auto [begin, end] = colIterators(c);
            return std::ranges::subrange(begin, end);
        }

        /**
         * @copydoc column_unsafe()
         */
        constexpr auto column_unsafe(std::size_t c) const noexcept {
            using It = StrideIterator<decltype(getImpl().rawData().begin())>;
            auto [begin, end] = const_cast<MatrixAccess *>(this)->colIterators(c);
            return std::ranges::subrange(It(begin), It(end));
        }

        constexpr auto diag_unsafe(std::ptrdiff_t d) noexcept {
            using It = StrideIterator<decltype(getImpl().rawData().begin())>;
            auto [begin, end] = diagIterators(d);
            return std::ranges::subrange(It(begin), It(end));
        }

        constexpr auto diag_unsafe(std::ptrdiff_t d) const noexcept {
            using It = StrideIterator<decltype(getImpl().rawData().begin())>;
            auto [begin, end] = const_cast<MatrixAccess*>(this)->diagIterators(d);
            return std::ranges::subrange(It(begin), It(end));
        }

        constexpr auto adiag_unsafe(std::ptrdiff_t d) noexcept {
            using It = StrideIterator<decltype(getImpl().rawData().begin())>;
            auto [begin, end] = adiagIterators(d);
            return std::ranges::subrange(It(begin), It(end));
        }

        constexpr auto adiag_unsafe(std::ptrdiff_t d) const noexcept {
            using It = StrideIterator<decltype(getImpl().rawData().begin())>;
            auto [begin, end] = const_cast<MatrixAccess*>(this)->adiagIterators(d);
            return std::ranges::subrange(It(begin), It(end));
        }

        /**
         * Row view of the matrix
         * @param r row index
         * @return row view of the specified row
         * @throws std::out_of_range if row index is out of bounds
         */
        constexpr auto row(std::size_t r) {
            if (r >= nRows) {
                throw std::out_of_range(std::string(
                    "access row " + std::to_string(r) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return row_unsafe(r);
        }

        /**
         * @copydoc row()
         */
        constexpr auto row(std::size_t r) const {
            if (r >= nRows) {
                throw std::out_of_range(std::string(
                    "access row " + std::to_string(r) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return row_unsafe(r);
        }

        /**
         * Column view of the matrix
         * @param c column index
         * @return column view of the specified column
         * @throws std::out_of_range if column index is out of bounds
         */
        constexpr auto column(std::size_t c) {
            if (c >= nCols) {
                throw std::out_of_range(std::string(
                    "access col " + std::to_string(c) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return column_unsafe(c);
        }

        /**
         * @copydoc column()
         */
        constexpr auto column(std::size_t c) const {
            if (c >= nCols) {
                throw std::out_of_range(std::string(
                    "access col " + std::to_string(c) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return column_unsafe(c);
        }

        /**
         * Diagonal view of the matrix
         * @param d diagonal index. = is main diagonal, positive values are above the diagonal, negative below
         * @return diagonal view of the specified column
         * @throws std::out_of_range if column index is out of bounds
         */
        constexpr auto diag(std::ptrdiff_t d) {
            if (d >= static_cast<std::ptrdiff_t>(nCols) or -d >= static_cast<std::ptrdiff_t>(nRows)) {
                throw std::out_of_range(std::string(
                    "access diag " + std::to_string(d) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return diag_unsafe(d);
        }

        /**
         * @copydoc diag()
         */
        constexpr auto diag(std::ptrdiff_t d) const {
            if (d >= static_cast<std::ptrdiff_t>(nCols) or -d >= static_cast<std::ptrdiff_t>(nRows)) {
                throw std::out_of_range(std::string(
                    "access diag " + std::to_string(d) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return diag_unsafe(d);
        }

        /**
         * Anti-diagonal view of the matrix
         * @param d diagonal index. = is main diagonal, positive values are below the anti-diagonal, negative above
         * @return diagonal view of the specified column
         * @throws std::out_of_range if column index is out of bounds
         */
        constexpr auto adiag(std::ptrdiff_t d) {
            if (d >= static_cast<std::ptrdiff_t>(nCols) or -d >= static_cast<std::ptrdiff_t>(nRows)) {
                throw std::out_of_range(std::string(
                    "access diag " + std::to_string(d) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return adiag_unsafe(d);
        }

        /**
         * @copydoc adiag()
         */
        constexpr auto adiag(std::ptrdiff_t d) const {
            if (d >= static_cast<std::ptrdiff_t>(nCols) or -d >= static_cast<std::ptrdiff_t>(nRows)) {
                throw std::out_of_range(std::string(
                    "access diag " + std::to_string(d) +
                    " but matrix has dimensions (" + std::to_string(nRows) + ", " + std::to_string(nCols) + ")"));
            }

            return adiag_unsafe(d);
        }

        [[nodiscard]] unsigned printLength() const noexcept {
            using T = std::remove_cvref_t<decltype(at(0, 0))>;
            unsigned max = 0;
            this->for_each([&max](const auto &val) {
                if constexpr (std::integral<T>) {
                    T absVal = val;
                    if constexpr (std::signed_integral<T>) {
                        absVal = std::abs(val);
                    }
                    auto decimals = static_cast<unsigned>(std::log(static_cast<float>(absVal) + 1)
                            / std::log(10)) + (val < 0);
                    max = std::max(max, decimals);
                } else {
                    std::stringstream ss;
                    ss << val;
                    max = std::max(max, static_cast<unsigned>(ss.str().length()));
                }
            });

            return max + 2;
        }

        constexpr auto block(std::size_t row, std::size_t col, std::size_t numRows, std::size_t numColumns) {
            using Data = std::remove_reference_t<decltype(getImpl().rawData())>;
            if (row + numRows > this->numRows() or col + numColumns > this->numColumns()) {
                throw std::runtime_error("block view of size (" + std::to_string(numRows) + ", "
                    + std::to_string(numColumns) + ") at position (" + std::to_string(row) + ", "
                    + std::to_string(col) + ") but matrix has dimensions (" + std::to_string(this->nRows) + ", "
                    + std::to_string(this->nCols) + ")");
            }

            return MatrixView<Data>(getImpl(), numRows, numColumns, this->index(row, col));
        }

        constexpr auto block(std::size_t row, std::size_t col, std::size_t numRows, std::size_t numColumns) const  {
            using Data = std::remove_reference_t<decltype(getImpl().rawData())>;
            if (row + numRows > this->numRows() or col + numColumns > this->numColumns()) {
                throw std::runtime_error("block view of size (" + std::to_string(numRows) + ", "
                    + std::to_string(numColumns) + ") at position (" + std::to_string(row) + ", "
                    + std::to_string(col) + ") but matrix has dimensions (" + std::to_string(this->nRows) + ", "
                    + std::to_string(this->nCols) + ")");
            }

            return MatrixView<Data>(getImpl(), numRows, numColumns, this->index(row, col));
        }
    };
}

template<typename M>
concept matrix_like = std::derived_from<std::remove_cvref_t<M>, detail::MatrixAccess<std::remove_cvref_t<M>>>;

template<typename M, typename T>
concept typed_matrix_like = matrix_like<M> and requires (M m) {
    requires std::same_as<std::remove_cvref_t<decltype(m(0, 0))>, T>;
};

template<typename VectorRef>
class MatrixView : public detail::MatrixAccess<MatrixView<VectorRef>> {
    detail::ViewStorage<VectorRef> data;

public:
    constexpr MatrixView(VectorRef &data, std::size_t numRows, std::size_t numCols,
                         Layout layout = Layout::RowMajor) noexcept:
        detail::MatrixAccess<MatrixView>(numRows, numCols, layout),
        data(data, 0, layout == Layout::RowMajor ? numRows : numCols,
             layout == Layout::RowMajor ? numCols : numRows, numRows * numCols) {}

    template<matrix_like M>
    constexpr MatrixView(M &&matrix, std::size_t numRows, std::size_t numColumns, std::size_t pos) noexcept:
        detail::MatrixAccess<MatrixView>(numRows, numColumns, matrix.getLayout()),
            data(std::forward<M>(matrix).rawData(), pos,
                 this->getLayout() == Layout::RowMajor ? matrix.numRows() : matrix.numColumns(),
                 this->getLayout() == Layout::RowMajor ? this->nCols : this->nRows, numRows * numColumns) {
    }

    /**
     * reference to underlying data structure
     * @return
     */
    constexpr const auto &rawData() const noexcept {
        return data;
    }

    /**
     * @copydoc rawData
     */
    constexpr auto &rawData() noexcept {
        return data;
    }
};

/**
 * @brief Very simple implementation of a matrix using a single vector
 * @tparam T element type
 */
template<typename T>
class Matrix : public detail::MatrixAccess<Matrix<T>> {
    std::vector<T> data;
public:
    using reference = typename std::vector<T>::reference;
    using const_reference = typename std::vector<T>::const_reference;
    using value_type = typename std::vector<T>::value_type;

    /**
     * Default CTor. Constructs an empty Matrix
     */
    constexpr Matrix() = default;

    constexpr void swap(Matrix &other) noexcept {
        using std::swap;
        swap(data, other.data);
        swap(this->nRows, other.nRows);
        swap(this->nCols, other.nCols);
        swap(this->layout, other.layout);
    }

    constexpr Matrix(const Matrix &other) = default;

    constexpr Matrix(Matrix &&other) noexcept: Matrix() {
        swap(other);
    }

    constexpr Matrix &operator=(Matrix other) noexcept {
        swap(other);
        return *this;
    }

    constexpr ~Matrix() = default;


    /**
     * CTor. Initializes a matrix with a given value
     * @param nRows number of rows
     * @param nCols  number of columns
     * @param initValue initial value (optional, if non is specified, default constructs elements)
     * @param layout storage layout (default is row major)
     */
    constexpr Matrix(std::size_t nRows, std::size_t nCols, const T &initValue = T(),
                     Layout layout = Layout::RowMajor) : detail::MatrixAccess<Matrix>(nRows, nCols, layout),
                                                         data(nCols * nRows, initValue) {}

    /**
     * Ctor. Initializes a matrix with the values from the given range
     * @tparam R type of range
     * @param nRows number of rows
     * @param nCols  number of columns
     * @param values range of values to
     * @param layout storage layout (default is row major)
     */
    template<std::ranges::range R>
    constexpr
    Matrix(std::size_t nRows, std::size_t nCols, const R &values,
           Layout layout = Layout::RowMajor): detail::MatrixAccess<Matrix>(nRows, nCols, layout),
                                              data(std::ranges::begin(values), std::ranges::end(values)) {
        if (data.size() != nRows * nCols) {
            throw std::runtime_error("wrong number of values for matrix initialization.");
        }
    }

    /**
     * Ctor. Initializes a matrix with the values from the given initializer list
     * @param nRows number of rows
     * @param nCols  number of columns
     * @param values range of values to
     * @param layout storage layout (default is row major)
     */
    constexpr Matrix(std::size_t nRows, std::size_t nCols, std::initializer_list<T> values,
                     Layout layout = Layout::RowMajor) : detail::MatrixAccess<Matrix>(nRows, nCols, layout),
                                                         data(values.begin(), values.end()) {
        if (data.size() != nRows * nCols) {
            throw std::runtime_error("wrong number of values for matrix initialization.");
        }
    }

    /**
     * @tparam F matrix like type that supports function call operator
     * @param nRows number of rows
     * @param nCols  number of columns
     * @param matrixLike functor object with init values
     * @param initValue initial value (optional, if non is specified, default constructs elements)
     * @param layout storage layout (default is row major)
     */
    template<concepts::callable_r<T, std::size_t, std::size_t> F>
    constexpr Matrix(std::size_t nRows, std::size_t nCols, F &&matrixLike, Layout layout = Layout::RowMajor)
        : detail::MatrixAccess<Matrix>(nRows, nCols, layout), data(nRows * nCols) {
        if (layout == Layout::RowMajor) {
            for (std::size_t i = 0; i < this->numRows(); ++i) {
                for (std::size_t j = 0; j < this->numColumns(); ++j) {
                    this->operator()(i, j) = std::forward<F>(matrixLike)(i, j);
                }
            }
        } else {
            for (std::size_t j = 0; j < this->numColumns(); ++j) {
                for (std::size_t i = 0; i < this->numRows(); ++i) {
                    this->operator()(i, j) = std::forward<F>(matrixLike)(i, j);
                }
            }
        }
    }

    /**
     * Convert a view into a matrix
     * @tparam Storage storage type of the matrix view
     */
    template<typename Storage>
    explicit constexpr Matrix(const MatrixView<Storage> &matrix)
        : detail::MatrixAccess<Matrix>(matrix.numRows(), matrix.numColumns(), matrix.getLayout()),
          data(matrix.rawData().begin(), matrix.rawData().end()) {}

    /**
     * Resize the matrix. Does not change the stored items. Depending on the new size, old items might be lost
     * @param numRows new number of rows
     * @param numCols new number of columns
     * @param value value to insert in case of insertion
     */
    constexpr void resize(std::size_t numRows, std::size_t numCols, const T &value = T{}) {
        data.resize(numRows * numCols, value);
        this->nRows = numRows;
        this->nCols = numCols;
    }

    /**
     * Fill the matrix with the given value
     * @param value value to insert at every position
     */
    constexpr void fill(const T &value) {
        this->for_each([&value](auto &val) { val = value; });
    }

    /**
     * Set the size of the matrix and insert the given value at every position
     * @param numRows number of rows
     * @param numCols number of columns
     * @param value value to insert at every position
     * @note in contrast to resize this method overwrites existing elements
     */
    constexpr void fill(std::size_t numRows, std::size_t numCols, const T &value) {
        std::size_t newSize = numRows * numCols;
        this->nRows = numRows;
        this->nCols = numCols;
        if (newSize > data.size()) {
            data = std::vector<T>(newSize, value);
        } else {
            data.resize(newSize);
            fill(value);
        }
    }

    /**
     * Change the storage layout
     * @param newLayout new layout
     */
    constexpr void changeLayout(Layout newLayout) noexcept {
        this->layout = newLayout;
    }

    /**
     * get the current storage layout
     * @return
     */
    [[nodiscard]] constexpr Layout storageLayout() const noexcept {
        return this->layout;
    }

    /**
     * reference to underlying data structure
     * @return
     */
    constexpr const auto &rawData() const noexcept {
        return data;
    }

    /**
     * @copydoc rawData
     */
    constexpr auto &rawData() noexcept {
        return data;
    }

};

template<typename Storage>
Matrix(const MatrixView<Storage> &matrix) -> Matrix<std::remove_cvref_t<decltype(matrix(0, 0))>>;

template<matrix_like M>
std::ostream &operator<<(std::ostream &os, const M &matrix) {
    auto printLen =
                        std::max(matrix.printLength(), static_cast<unsigned>(std::log10(matrix.numColumns() + 1) + 2));
    os << std::setprecision(2) << "" << std::setw(printLen + 1) << " ";
    for (std::size_t col = 0; col < matrix.numColumns(); ++col) {
        os << std::setw(printLen) << col;
    }

    os << std::endl;
    os << std::setw(printLen + 1) << " ";
    for (std::size_t i = 0; i < matrix.numColumns() * printLen; ++i) {
        os << "-";
    }

    os << std::endl;
    for (std::size_t i = 0; i < matrix.numRows(); ++i) {
        os << std::setw(printLen) << i << "|";
        for (std::size_t j = 0; j < matrix.numColumns(); ++j) {
            os << std::setw(printLen) << matrix(i, j);
        }

        os << std::setw(0) << std::endl;
    }

    return os;

}



#endif //AOC24_MATRIX_HPP
