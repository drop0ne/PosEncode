#include "posencode.hpp"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>

namespace pe = posencode;
using pe::Matrix;
using std::size_t;

static void check(bool ok) {
    if (!ok) throw std::runtime_error("C++ numerical check failed");
}

template<class F>
void reject(F f) {
    try { f(); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("C++ accepted invalid input");
}

int main() {
    reject([] { pe::encode(0, 4); });
    reject([] { pe::encode(4, 0); });
    reject([] { pe::encode(1, 65537); });
    reject([] { pe::encode(SIZE_MAX, 3); });
    reject([] { pe::encode(2, 1, pe::max_position); });
    reject([] { pe::encode(1, 1, UINT64_MAX); });
    reject([] { pe::add({2,2,{0,1,2}}); });
    reject([] { pe::add({1,1,{std::numeric_limits<double>::infinity()}}); });
    reject([] { pe::backward({1,1,{std::numeric_limits<double>::quiet_NaN()}}); });
    reject([] { pe::backward({1,1,{1,2}}); });
    size_t n, d;
    std::uint64_t start;
    std::cout << std::setprecision(17);
    while (std::cin >> n >> d >> start) {
        auto t = pe::encode(n, d, start);
        const size_t count = n*d;
        Matrix x{n,d,{}}, dy{n,d,{}};
        for (size_t i = 0; i < count; ++i) {
            x.data.push_back((static_cast<double>(i%17)-8)/8);
            dy.data.push_back((static_cast<double>(i%11)-5)/4);
        }
        auto y = pe::add(x, start);
        auto dx = pe::backward(dy);
        check(dx.data == dy.data);
        for (size_t i = 0; i < count; ++i) {
            check(std::abs(t.data[i]) <= 1 && y.data[i] == x.data[i]+t.data[i]);
            if (count <= 128 || i % 1013 == 0 || i+1 == count)
                std::cout << t.data[i] << ' ' << y.data[i] << ' ' << dx.data[i] << '\n';
        }
        auto objective = [&] {
            auto z = pe::add(x, start);
            return std::inner_product(z.data.begin(), z.data.end(), dy.data.begin(), 0.0);
        };
        const double h = 1e-5;
        if (count <= 128) for (size_t i = 0; i < count; ++i) {
            double v = x.data[i];
            x.data[i] = v+h;
            double plus = objective();
            x.data[i] = v-h;
            double minus = objective();
            x.data[i] = v;
            check(std::abs((plus-minus)/(2*h)-dx.data[i]) < 1e-8);
        }
    }
}
