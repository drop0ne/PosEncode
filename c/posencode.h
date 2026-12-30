#ifndef POSENCODE_H
#define POSENCODE_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PE_MAX_ELEMENTS 65536u
#define PE_MAX_POSITION UINT64_C(2147483647)

/* Dense row-major doubles. Count equals rows * cols. Supply separate
   input and output buffers. Invalid calls leave the output unchanged. */
typedef struct {
    size_t rows, cols, count;
    double *data;
} pe_matrix;
typedef enum { PE_OK, PE_INVALID } pe_status;

pe_status pe_encode(uint64_t start, pe_matrix out);
pe_status pe_add(pe_matrix x, uint64_t start, pe_matrix out);
pe_status pe_backward(pe_matrix dy, pe_matrix dx);

#ifdef __cplusplus
}
#endif
#endif
