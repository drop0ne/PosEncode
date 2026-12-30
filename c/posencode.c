#include "posencode.h"
#include <math.h>
#include <string.h>

static int shape(pe_matrix a) {
    return a.data && a.cols && a.rows && a.rows <= PE_MAX_ELEMENTS / a.cols
        && a.count == a.rows * a.cols;
}

static int valid_pair(pe_matrix x, pe_matrix out) {
    if (!shape(x) || !shape(out) || x.rows != out.rows || x.cols != out.cols)
        return 0;
    for (size_t i = 0; i < x.count; ++i) {
        /* Equal lengths overlap exactly when one starts inside the other. */
        if (x.data + i == out.data || out.data + i == x.data || !isfinite(x.data[i]))
            return 0;
    }
    return 1;
}

static pe_status fill(const double *x, uint64_t start, pe_matrix out) {
    if (!shape(out) || start > PE_MAX_POSITION - (out.rows - 1))
        return PE_INVALID;
    for (size_t j = 0; j < out.cols; j += 2) {
        const double rate = pow(10000.0, -(double)j / (double)out.cols);
        for (size_t i = 0; i < out.rows; ++i) {
            const size_t k = i * out.cols + j;
            const double theta = (double)(start + i) * rate;
            out.data[k] = (x ? x[k] : 0.0) + sin(theta);
            if (j + 1 < out.cols)
                out.data[k + 1] = (x ? x[k + 1] : 0.0) + cos(theta);
        }
    }
    return PE_OK;
}

pe_status pe_encode(uint64_t start, pe_matrix out) {
    return fill(NULL, start, out);
}

pe_status pe_add(pe_matrix x, uint64_t start, pe_matrix out) {
    return valid_pair(x, out) ? fill(x.data, start, out) : PE_INVALID;
}

pe_status pe_backward(pe_matrix dy, pe_matrix dx) {
    if (!valid_pair(dy, dx)) return PE_INVALID;
    memcpy(dx.data, dy.data, dy.count * sizeof(double));
    return PE_OK;
}
