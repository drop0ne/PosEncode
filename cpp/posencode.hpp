#ifndef POSENCODE_HPP
#define POSENCODE_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace posencode {
using std::size_t;
using std::uint64_t;

struct Matrix {
    size_t rows, cols;
    std::vector<double> data;
};
inline constexpr size_t max_elements = 65536;
inline constexpr uint64_t max_position = 2147483647;

namespace detail {
inline size_t count(size_t rows, size_t width) {
    if (!rows || !width || rows > max_elements / width)
        throw std::invalid_argument("invalid matrix dimensions");
    return rows * width;
}

inline void validate(const Matrix& x) {
    if (count(x.rows, x.cols) != x.data.size())
        throw std::invalid_argument("incorrect number of elements");
    for (double v : x.data)
        if (!std::isfinite(v)) throw std::invalid_argument("nonfinite input");
}
} // namespace detail

inline Matrix encode(size_t rows, size_t width, uint64_t start = 0) {
    const size_t n = detail::count(rows, width);
    if (start > max_position - (rows - 1))
        throw std::invalid_argument("position exceeds supported range");
    Matrix out{rows, width, std::vector<double>(n)};
    for (size_t j = 0; j < width; j += 2) {
        const double rate = std::pow(10000.0, -static_cast<double>(j) / static_cast<double>(width));
        for (size_t i = 0; i < rows; ++i) {
            const double theta = static_cast<double>(start + i) * rate;
            out.data[i*width + j] = std::sin(theta);
            if (j + 1 < width) out.data[i*width + j + 1] = std::cos(theta);
        }
    }
    return out;
}

inline Matrix add(const Matrix& x, uint64_t start = 0) {
    detail::validate(x);
    auto out = encode(x.rows, x.cols, start);
    for (size_t i = 0; i < x.data.size(); ++i) out.data[i] += x.data[i];
    return out;
}

inline Matrix backward(const Matrix& dy) {
    detail::validate(dy);
    return dy;
}
} // namespace posencode
#endif
