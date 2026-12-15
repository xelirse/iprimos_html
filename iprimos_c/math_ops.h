#ifndef MATH_OPS_H
#define MATH_OPS_H

#include <stddef.h>

int explicit_formula(const char* x_str,
                     char* out, size_t out_size,
                     char* out_inf, size_t inf_size,
                     char* out_sup, size_t sup_size,
                     double* err_out);

double work_fraction(double p, double r, double n);
int comb_worker(void* data);

#endif
