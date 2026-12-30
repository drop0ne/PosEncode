# PosEncode 0.1.0

**Copyright © 2026 Jacob Dougherty. All rights reserved.**

This code is public for researchers and testers. For licensing and permissions,
contact [drop0ne@outlook.com](mailto:drop0ne@outlook.com). I’m open to fair,
good-faith proposals. [Read the full notice](LICENSE).

PosEncode adds fixed sinusoidal positions to a sequence of feature vectors.
Use any one of the independent C11, C++17 and Python 3.9+ implementations.
Each uses only its language’s standard library.

## Operation

An input has one row per position and `width` columns per row. For row `i`
and each even column `j`, compute the angle in radians

```text
theta = (start + i) * 10000^(-j / width)
table[i, j]     = sin(theta)
table[i, j + 1] = cos(theta)    if j + 1 < width
```

The exponent uses real division. An odd width leaves one final sine.
`encode` returns the table. `add` returns the input plus the table.
For an upstream gradient `dy`, `backward` copies `dy` to the input gradient
because the table is independent of the input. There are no trainable
parameters. Positions are integers with no associated gradient.

Dimensions must be positive with at most 65,536 elements per matrix.
Every position, including the last, must be in 0 through 2,147,483,647.
To encode consecutive chunks, set the next start to the previous start
plus its row count. Begin each independent sequence with its own offset.
Process padding and masks separately.

Use finite inputs and IEEE binary64 with default rounding, without fast-math.
Angles use absolute positions so chunk boundaries do not accumulate drift.
At very large positions, small differences between math libraries can affect
the phase. Very large input features can absorb a small offset through rounding.

## Python

Add `python` to your import path. All three operations return tuples of rows.
Input rows must be rectangular, indexable sequences of built-in floats or
integers, excluding booleans. Shape and offset arguments must be integers.
Invalid values raise `ValueError`, invalid types can raise `TypeError`, and
integer-to-float overflow raises `OverflowError`.

```python
import posencode as pe

x = [[0, 0, 0], [1, 2, 3]]
table = pe.encode(2, 3, start=8)
y = pe.add(x, start=8)
dx = pe.backward([[1, 0, 1], [0, 1, 0]])
print(y[0], dx[1])
```

## C11

Compile from this directory with
`cc -std=c11 -Ic example.c c/posencode.c -lm`.

```c
#include "posencode.h"
#include <stdio.h>

int main(void) {
    double values[] = {0,0,0, 1,2,3}, grad[] = {1,0,1, 0,1,0};
    double offsets[6], result[6], input_grad[6];
    pe_matrix x = {2,3,6,values}, dy = {2,3,6,grad};
    pe_matrix table = {2,3,6,offsets}, y = {2,3,6,result}, dx = {2,3,6,input_grad};
    if (pe_encode(8, table) != PE_OK || pe_add(x, 8, y) != PE_OK ||
        pe_backward(dy, dx) != PE_OK) return 1;
    printf("%.9g %.9g\n", y.data[0], dx.data[4]);
    return 0;
}
```

A `pe_matrix` contains `{rows, cols, count, data}`. Supply separate,
non-overlapping, row-major buffers of exactly `rows * cols` doubles and
matching shapes. The caller is responsible for the actual allocation.
Each call checks pointers, declared counts, dimensions, overlap and input
values as applicable. `PE_INVALID` leaves output untouched. Calls use
constant extra storage and allocate no memory.

## C++17

Compile with `c++ -std=c++17 -Icpp example.cpp`. The header-only API
returns a new `Matrix{rows, cols, data}` with a row-major vector of doubles.
Input size and values are checked. Invalid arguments throw
`std::invalid_argument` and allocation exceptions propagate. Python and
C++ both default to `start = 0`.

```cpp
#include "posencode.hpp"
#include <iostream>

int main() {
    namespace pe = posencode;
    pe::Matrix x{2,3,{0,0,0, 1,2,3}};
    auto table = pe::encode(2, 3, 8);
    auto y = pe::add(x, 8);
    auto dx = pe::backward({2,3,{1,0,1, 0,1,0}});
    std::cout << table.data[0] << ' ' << y.data[0] << ' ' << dx.data[4] << '\n';
}
```

## Verification

Run `make -j2 test` with GNU Make, GCC/G++ and Python 3.9+ on Linux.
Use `make check` for optimized builds, `make sanitize` for AddressSanitizer
and UndefinedBehaviorSanitizer (leak detection disabled), and `make clean`
to remove executables. Tests run offline.

Each suite processes 75 deterministic cases per language, including eight
65,536-element shapes ending at the maximum position. All elements are
checked for range, additive output and gradient identity. The suite compares
8,397 values per native program with Python at absolute tolerance 1e-12,
including samples from large shapes. A second formula divides by wavelength
and allows angle-dependent rounding error. Each implementation also checks
2,271 input derivatives by central differences at step 1e-5 with absolute
tolerance 1e-8. Rejection checks include oversized shapes, malformed buffers
or rows, nonfinite values and out-of-bounds positions.
