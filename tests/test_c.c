#include "posencode.h"
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "C check failed at line %d\n", __LINE__); exit(1); } } while (0)

static double x[PE_MAX_ELEMENTS], t[PE_MAX_ELEMENTS], y[PE_MAX_ELEMENTS];
static double dy[PE_MAX_ELEMENTS], dx[PE_MAX_ELEMENTS];

static void invalid(void) {
    double a[] = {0, 1, 2, 3, 4}, b[] = {9, 8, 7, 6};
    pe_matrix in = {2, 2, 4, a}, out = {2, 2, 4, b};
    pe_matrix bad[] = {{0, 2, 0, a}, {1, 0, 0, a}, {2, 2, 3, a}, {2, 2, 5, a},
                       {2, 2, 4, NULL}, {SIZE_MAX, 2, 4, a}, {1, 65537, 65537, a}};
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        CHECK(pe_encode(0, bad[i]) == PE_INVALID);
        CHECK(pe_add(bad[i], 0, out) == PE_INVALID);
        CHECK(pe_backward(in, bad[i]) == PE_INVALID);
    }
    CHECK(pe_add((pe_matrix){1, 4, 4, a}, 0, out) == PE_INVALID);
    CHECK(pe_add(in, PE_MAX_POSITION, out) == PE_INVALID);
    CHECK(pe_encode(UINT64_MAX, out) == PE_INVALID);
    CHECK(pe_backward(in, in) == PE_INVALID);
    CHECK(pe_add(in, 0, (pe_matrix){2, 2, 4, a+1}) == PE_INVALID);
    CHECK(pe_backward((pe_matrix){2, 2, 4, a+1}, in) == PE_INVALID);
    a[3] = NAN;
    CHECK(pe_add(in, 0, out) == PE_INVALID);
    a[3] = INFINITY;
    CHECK(pe_backward(in, out) == PE_INVALID);
    CHECK(b[0] == 9 && b[1] == 8 && b[2] == 7 && b[3] == 6);
}

static double objective(pe_matrix in, pe_matrix out, uint64_t start) {
    CHECK(pe_add(in, start, out) == PE_OK);
    double loss = 0;
    for (size_t k = 0; k < in.count; ++k) loss += y[k]*dy[k];
    return loss;
}

int main(void) {
    invalid();
    for (size_t i = 0; i < PE_MAX_ELEMENTS; ++i) {
        x[i] = ((double)(i%17)-8)/8;
        dy[i] = ((double)(i%11)-5)/4;
    }
    size_t n, d;
    uint64_t start;
    while (scanf("%zu %zu %" SCNu64, &n, &d, &start) == 3) {
        CHECK(n && d && n <= PE_MAX_ELEMENTS / d);
        const size_t count = n*d;
        pe_matrix in = {n,d,count,x}, out = {n,d,count,y};
        CHECK(pe_encode(start, (pe_matrix){n,d,count,t}) == PE_OK);
        CHECK(pe_add(in, start, out) == PE_OK);
        CHECK(pe_backward((pe_matrix){n,d,count,dy}, (pe_matrix){n,d,count,dx}) == PE_OK);
        for (size_t i = 0; i < count; ++i) {
            CHECK(isfinite(t[i]) && fabs(t[i]) <= 1 && y[i] == x[i]+t[i] && dx[i] == dy[i]);
            if (count <= 128 || i % 1013 == 0 || i+1 == count)
                printf("%.17g %.17g %.17g\n", t[i], y[i], dx[i]);
        }
        const double h = 1e-5;
        if (count <= 128) for (size_t i = 0; i < count; ++i) {
            double v = x[i];
            x[i] = v+h;
            double plus = objective(in, out, start);
            x[i] = v-h;
            double minus = objective(in, out, start);
            x[i] = v;
            CHECK(fabs((plus-minus)/(2*h)-dx[i]) < 1e-8);
        }
    }
    return 0;
}
