#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#include "math_ops.h"
#include "worker.h"
#include "blockstore.h"

static const char* ZETA_STR[] = {
    "0", "0",
    "1.6449340668482264364724151666460251892189499012068",
    "1.2020569031595942853997381615114499907649862923405",
    "1.0823232337111381915160036965411679027747509519187",
    "1.0369277551433699263313654864570341680570809195019",
    "1.0173430619844491397145179297909205279018174900329",
    "1.0083492773819228268397975498497967595998635605653",
    "1.0040773561979443393786852385086524652589607906499",
    "1.0020083928260822144178527692324120604856058513949",
    "1.0009945751278180853371459589003190170060195315645"
};
static const int N_ZETA = 11;

static const char* ZEROS_STR[] = {
    "14.134725141734693", "21.022039638771554", "25.010857580145688",
    "30.424876125859513", "32.93506158773919", "37.58617815882567",
    "40.918719012147495", "43.32707328091499", "48.00515088116716",
    "49.7738324776723"
};
static const int N_ZEROS = 10;

static void fill_small(uint64_t block_idx, uint64_t start, uint32_t count,
                       uint64_t* out, void* ctx) {
    (void)block_idx; (void)ctx;
    for (uint32_t j = 0; j < count; j++) {
        uint64_t idx = start + j;
        out[j] = (idx == 0) ? 0 : (idx - 1);
    }
}

static void fill_large(uint64_t block_idx, uint64_t start, uint32_t count,
                       uint64_t* out, void* ctx) {
    (void)block_idx;
    uint64_t n = *(uint64_t*)ctx;
    for (uint32_t j = 0; j < count; j++) {
        uint64_t idx = start + j;
        out[j] = (idx == 0) ? 0 : (n / idx - 1);
    }
}

int explicit_formula(const char* x_str,
                     char* out, size_t out_size,
                     char* out_inf, size_t inf_size,
                     char* out_sup, size_t sup_size,
                     double* err_out) {
    mpfr_prec_t prec = 256;
    mpfr_t x, R, lnx, sqrtx, corr, term, tmp, z, gamma, denom, val, pi, err_total, inf_val, sup_val;

    mpfr_init2(x, prec);
    mpfr_init2(R, prec);
    mpfr_init2(lnx, prec);
    mpfr_init2(sqrtx, prec);
    mpfr_init2(corr, prec);
    mpfr_init2(term, prec);
    mpfr_init2(tmp, prec);
    mpfr_init2(z, prec);
    mpfr_init2(gamma, prec);
    mpfr_init2(denom, prec);
    mpfr_init2(val, prec);
    mpfr_init2(pi, prec);
    mpfr_init2(err_total, prec);
    mpfr_init2(inf_val, prec);
    mpfr_init2(sup_val, prec);

    if (err_out) *err_out = 0.0;

    if (mpfr_set_str(x, x_str, 10, MPFR_RNDN) != 0 || mpfr_sgn(x) <= 0) {
        snprintf(out, out_size, "0.0000");
        if (out_inf) snprintf(out_inf, inf_size, "0.0000");
        if (out_sup) snprintf(out_sup, sup_size, "0.0000");
        goto cleanup;
    }

    mpfr_log(lnx, x, MPFR_RNDN);
    mpfr_sqrt(sqrtx, x, MPFR_RNDN);

    /* Serie de Gram con número de términos adaptado a ln(x) */
    double lnx_d = mpfr_get_d(lnx, MPFR_RNDN);
    int kmax = (int)(lnx_d * 2.0) + 50;
    if (kmax < 50) kmax = 50;
    if (kmax > 500) kmax = 500;

    mpfr_set_ui(R, 1, MPFR_RNDN);
    mpfr_set_ui(term, 1, MPFR_RNDN);
    for (int k = 1; k <= kmax; k++) {
        mpfr_mul(term, term, lnx, MPFR_RNDN);
        mpfr_div_ui(term, term, k, MPFR_RNDN);
        mpfr_div_ui(tmp, term, k, MPFR_RNDN);
        if (k + 1 < N_ZETA)
            mpfr_set_str(z, ZETA_STR[k + 1], 10, MPFR_RNDN);
        else
            mpfr_set_ui(z, 1, MPFR_RNDN);
        mpfr_div(tmp, tmp, z, MPFR_RNDN);
        mpfr_add(R, R, tmp, MPFR_RNDN);
    }

    mpfr_set_ui(corr, 0, MPFR_RNDN);
    double used_sum = 0.0;
    for (int i = 0; i < N_ZEROS; i++) {
        mpfr_set_str(gamma, ZEROS_STR[i], 10, MPFR_RNDN);
        double gd = mpfr_get_d(gamma, MPFR_RNDN);
        used_sum += 1.0 / (gd * gd + 0.25);

        mpfr_mul(tmp, gamma, lnx, MPFR_RNDN);
        mpfr_cos(tmp, tmp, MPFR_RNDN);
        mpfr_sqr(denom, gamma, MPFR_RNDN);
        mpfr_add_d(denom, denom, 0.25, MPFR_RNDN);
        mpfr_div(tmp, tmp, denom, MPFR_RNDN);
        mpfr_add(corr, corr, tmp, MPFR_RNDN);
    }

    mpfr_mul(corr, corr, sqrtx, MPFR_RNDN);
    mpfr_div(corr, corr, lnx, MPFR_RNDN);
    mpfr_sub(val, R, corr, MPFR_RNDN);

    mpfr_snprintf(out, out_size, "%.4Rf", val);

    /* Cota de error */
    const double TOTAL_ZERO_SUM = 0.0230957089661210338143; /* 1 + gamma/2 - ln(2 sqrt(pi)) */
    double omitted_sum = TOTAL_ZERO_SUM - used_sum;
    if (omitted_sum < 0.0) omitted_sum = 0.0;

    double x_d = mpfr_get_d(x, MPFR_RNDN);

    if (x_d >= 2657.0) {
        /* Schoenfeld: |pi(x) - li(x)| < sqrt(x) ln(x) / (8 pi) */
        mpfr_const_pi(pi, MPFR_RNDN);
        mpfr_mul(tmp, sqrtx, lnx, MPFR_RNDN);
        mpfr_mul_ui(denom, pi, 8, MPFR_RNDN);
        mpfr_div(err_total, tmp, denom, MPFR_RNDN);

        /* Diferencia li-R y truncamiento de ceros */
        double extra_factor = 2.0 + TOTAL_ZERO_SUM; /* ~2.0231 */
        mpfr_mul_d(tmp, sqrtx, extra_factor, MPFR_RNDN);
        mpfr_div(tmp, tmp, lnx, MPFR_RNDN);
        mpfr_add(err_total, err_total, tmp, MPFR_RNDN);
    } else {
        /* Para x < 2657: pi(x) exacto por división trivial */
        int xi = (int)x_d;
        if (xi < 2) xi = 2;
        unsigned long long exact_pi = 0;
        for (int n = 2; n <= xi; n++) {
            bool is_prime = true;
            for (int d = 2; d * d <= n; d++) {
                if (n % d == 0) { is_prime = false; break; }
            }
            if (is_prime) exact_pi++;
        }
        mpfr_set_ui(tmp, exact_pi, MPFR_RNDN);
        mpfr_sub(err_total, val, tmp, MPFR_RNDN);
        mpfr_abs(err_total, err_total, MPFR_RNDN);
        mpfr_add_ui(err_total, err_total, 1, MPFR_RNDN);
    }

    if (err_out) *err_out = mpfr_get_d(err_total, MPFR_RNDN);

    mpfr_sub(inf_val, val, err_total, MPFR_RNDN);
    if (mpfr_sgn(inf_val) < 0) mpfr_set_ui(inf_val, 0, MPFR_RNDN);
    mpfr_add(sup_val, val, err_total, MPFR_RNDN);

    if (out_inf) mpfr_snprintf(out_inf, inf_size, "%.4Rf", inf_val);
    if (out_sup) mpfr_snprintf(out_sup, sup_size, "%.4Rf", sup_val);

cleanup:
    mpfr_clear(x);
    mpfr_clear(R);
    mpfr_clear(lnx);
    mpfr_clear(sqrtx);
    mpfr_clear(corr);
    mpfr_clear(term);
    mpfr_clear(tmp);
    mpfr_clear(z);
    mpfr_clear(gamma);
    mpfr_clear(denom);
    mpfr_clear(val);
    mpfr_clear(pi);
    mpfr_clear(err_total);
    mpfr_clear(inf_val);
    mpfr_clear(sup_val);
    return 0;
}

static double pi_approx(double x) {
    if (x < 2.0) return 0.0;
    if (x < 3.0) return 1.0;
    if (x < 5.0) return 2.0;
    double lnx = log(x);
    if (lnx <= 1.0) return x / 2.0;
    return x / (lnx - 1.0);
}

double work_fraction(double p, double r, double n) {
    if (p <= 1.0 || r <= 1.0 || n < 4.0) return 0.0;

    double k = sqrt(r);
    if (k < 2.0) k = 2.0;
    if (p > r) p = r;

    double lnk = log(k);
    double lnr = log(r);
    if (lnk <= 0.0) lnk = 0.1;
    if (lnr <= 0.0) lnr = 0.1;

    double pi_k = pi_approx(k);
    double work1_total = 2.0 * r * pi_k;
    double work2_total = 0.0;
    if (r > k) {
        work2_total = n * (1.0 / (k * lnk) - 1.0 / (r * lnr));
    }
    if (work2_total < 0.0) work2_total = 0.0;

    double total = work1_total + work2_total;
    if (total <= 0.0) return 0.0;

    double done = 0.0;
    if (p <= k) {
        done = 2.0 * r * pi_approx(p);
    } else {
        double lnp = log(p);
        if (lnp <= 0.0) lnp = 0.1;
        done = work1_total + n * (1.0 / (k * lnk) - 1.0 / (p * lnp));
    }

    if (done < 0.0) done = 0.0;
    if (done > total) done = total;
    return done / total;
}

int comb_worker(void* data) {
    uint64_t n = *(uint64_t*)data;

    if (n < 2) {
        g_comb_result = 0;
        g_comb_partial = 0;
        g_worker_done = 1;
        return 0;
    }

    uint64_t r = (uint64_t)sqrt((double)n);
    while ((r + 1) * (r + 1) <= n) r++;
    while (r * r > n) r--;

    BlockStore* small = bs_create(r + 1, g_ram_limit);
    BlockStore* large = bs_create(r + 1, g_ram_limit);
    if (!small || !large) {
        if (small) bs_destroy(small);
        if (large) bs_destroy(large);
        g_worker_mem_error = 1;
        g_worker_done = 1;
        return 0;
    }

    bs_init_blocks(small, fill_small, NULL);
    bs_init_blocks(large, fill_large, &n);

    g_prog_max = r;
    g_comb_partial = bs_get(large, 1);

    for (uint64_t p = 2; p <= r; p++) {
        if (g_cancel) {
            g_worker_cancelled = 1;
            break;
        }

        uint64_t sp = bs_get(small, p - 1);
        uint64_t cp = bs_get(small, p);

        if (cp > sp) {
            uint64_t p2 = p * p;

            uint64_t max_i = n / p2;
            if (max_i > r) max_i = r;

            bool cancelled = false;
            for (uint64_t i = 1; i <= max_i; i++) {
                if ((i & 0x1FFF) == 0 && g_cancel) {
                    cancelled = true;
                    break;
                }

                uint64_t v = n / i;
                uint64_t vp = v / p;
                uint64_t s_vp = (vp <= r)
                    ? bs_get(small, vp)
                    : bs_get(large, n / vp);

                uint64_t li = bs_get(large, i);
                bs_set(large, i, li - (s_vp - sp));
            }

            if (cancelled) {
                g_worker_cancelled = 1;
                break;
            }

            if (p2 <= r) {
                uint64_t v = r;
                for (;;) {
                    if ((v & 0x1FFF) == 0 && g_cancel) {
                        g_worker_cancelled = 1;
                        cancelled = true;
                        break;
                    }

                    uint64_t vp = v / p;
                    uint64_t sv = bs_get(small, v);
                    uint64_t svp = bs_get(small, vp);
                    bs_set(small, v, sv - (svp - sp));
                    if (v == p2) break;
                    v--;
                }
            }

            if (cancelled) break;
        }

        g_prog_cur = p;
        g_comb_partial = bs_get(large, 1);

        bs_free_small_dead(small, p);
        bs_free_large_dead(large, n, p);
    }

    if (!g_worker_cancelled) {
        g_comb_result = (n <= r) ? bs_get(small, n) : bs_get(large, 1);
    }

    bs_destroy(small);
    bs_destroy(large);

    g_prog_cur = r;
    g_worker_done = 1;
    return 0;
}
