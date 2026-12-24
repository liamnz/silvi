#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { uint64_t rows; double weight; double weighted_residual; } Sums;

static uint64_t state = 2026;
static uint64_t next(void) {
    uint64_t z = (state += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

static double now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e9 + t.tv_nsec;
}

__attribute__((noinline))
static void gather(const double *values, const uint32_t *rows, uint64_t n, double *of_rows) {
    for (uint64_t i = 0; i < n; i++) of_rows[i] = values[rows[i]];
}

__attribute__((noinline))
static void histogram(const uint8_t *codes, const uint32_t *rows, uint64_t n, const double *leaf_residuals, Sums *sums, uint64_t buckets) {
    for (uint64_t b = 0; b < buckets; b++) sums[b] = (Sums){0, 0.0, 0.0};
    for (uint64_t i = 0; i < n; i++) {
        Sums *s = &sums[codes[rows[i]]];
        s->rows += 1;
        s->weighted_residual += leaf_residuals[i];
    }
    for (uint64_t b = 0; b < buckets; b++) sums[b].weight = (double)sums[b].rows;
}

static double loss_removed(Sums s) { return s.weight > 0.0 ? s.weighted_residual * s.weighted_residual / s.weight : 0.0; }

__attribute__((noinline))
static uint64_t best_cut(const Sums *sums, const uint64_t *order, uint64_t value_buckets, uint64_t min_rows, double *best_out) {
    Sums missing = sums[value_buckets], total = missing, below = {0, 0.0, 0.0};
    for (uint64_t b = 0; b < value_buckets; b++) { Sums s = sums[order[b]]; total.rows += s.rows; total.weight += s.weight; total.weighted_residual += s.weighted_residual; }
    double best = 0.0; uint64_t at = 0;
    for (uint64_t first = 1; first <= value_buckets; first++) {
        Sums s = sums[order[first - 1]];
        below.rows += s.rows; below.weight += s.weight; below.weighted_residual += s.weighted_residual;
        for (int with_missing = 0; with_missing < 2; with_missing++) {
            if (with_missing && missing.rows == 0) continue;
            Sums a = below;
            if (with_missing) { a.rows += missing.rows; a.weight += missing.weight; a.weighted_residual += missing.weighted_residual; }
            Sums b = { total.rows - a.rows, total.weight - a.weight, total.weighted_residual - a.weighted_residual };
            if (a.rows < min_rows || b.rows < min_rows) continue;
            double gain = loss_removed(a) + loss_removed(b) - loss_removed(total);
            if (gain > best) { best = gain; at = first; }
        }
    }
    *best_out = best;
    return at;
}

__attribute__((noinline))
static uint64_t divide_in_place(uint32_t *rows, uint64_t n, const uint8_t *codes, const uint8_t *goes_yes, uint32_t *spare) {
    uint64_t y = 0, m = 0;
    for (uint64_t i = 0; i < n; i++) {
        uint32_t row = rows[i]; uint64_t goes = goes_yes[codes[row]];
        rows[y] = row; spare[m] = row;
        y += goes; m += 1 - goes;
    }
    memcpy(rows + y, spare, m * sizeof(uint32_t));
    return y;
}

static void report(const char *step, double ns, double items, const char *item) {
    printf("  %-26s  %6.2f ms  %5.2f ns  per %s\n", step, ns / 1e6, ns / items, item);
}

int main(int argc, char **argv) {
    uint64_t n = argc > 1 ? strtoull(argv[1], 0, 10) : 1000000, features = argc > 2 ? strtoull(argv[2], 0, 10) : 8, repeats = 7, buckets = 256;
    uint8_t **codes = malloc(features * sizeof *codes);
    for (uint64_t f = 0; f < features; f++) { codes[f] = malloc(n); for (uint64_t i = 0; i < n; i++) codes[f][i] = next() % 255; }
    double *residuals = malloc(n * sizeof(double));
    uint32_t *every = malloc(n * sizeof(uint32_t)), *half = malloc(n * sizeof(uint32_t)); uint64_t half_n = 0;
    for (uint64_t i = 0; i < n; i++) { residuals[i] = (double)(next() >> 11) / 9007199254740992.0 - 0.5; every[i] = i; if (next() & 1) half[half_n++] = i; }
    Sums sums[256];
    volatile uint64_t sink = 0;
    printf("The C reference kernel (no bounds or overflow checks): %llu made-up rows, %llu features, fastest of %llu runs\n\n", (unsigned long long)n, (unsigned long long)features, (unsigned long long)repeats);

    double best = 1e300;
    for (uint64_t r = 0; r < repeats; r++) { double t = now_ns(); double *of_rows = malloc(n * sizeof(double)); gather(residuals, every, n, of_rows); for (uint64_t f = 0; f < features; f++) { histogram(codes[f], every, n, of_rows, sums, buckets); sink += sums[0].rows; } free(of_rows); t = now_ns() - t; if (t < best) best = t; }
    report("histogram of every row", best, (double)n * features, "row and feature");

    best = 1e300;
    for (uint64_t r = 0; r < repeats; r++) { double t = now_ns(); double *of_rows = malloc(half_n * sizeof(double)); gather(residuals, half, half_n, of_rows); for (uint64_t f = 0; f < features; f++) { histogram(codes[f], half, half_n, of_rows, sums, buckets); sink += sums[0].rows; } free(of_rows); t = now_ns() - t; if (t < best) best = t; }
    report("histogram of half the rows", best, (double)half_n * features, "row and feature");

    best = 1e300;
    uint64_t order[255];
    for (uint64_t b = 0; b < 255; b++) order[b] = b;
    double *of_rows = malloc(n * sizeof(double));
    gather(residuals, every, n, of_rows);
    histogram(codes[0], every, n, of_rows, sums, buckets);
    for (uint64_t r = 0; r < repeats; r++) { double t = now_ns(); for (int k = 0; k < 1000; k++) { double g; sink += best_cut(sums, order, buckets - 1, 20, &g); } t = now_ns() - t; if (t < best) best = t; }
    report("best cut in a histogram", best, 1000.0 * buckets, "bucket");

    uint8_t goes_yes[256];
    for (int b = 0; b < 256; b++) goes_yes[b] = b % 2 == 0;
    best = 1e300;
    for (uint64_t r = 0; r < repeats; r++) { double t = now_ns(); uint32_t *rows = malloc(n * sizeof(uint32_t)), *spare = calloc(n, sizeof(uint32_t)); memcpy(rows, every, n * sizeof(uint32_t)); sink += divide_in_place(rows, n, codes[0], goes_yes, spare); free(rows); free(spare); t = now_ns() - t; if (t < best) best = t; }
    report("divide rows in two", best, (double)n, "row");
    return 0;
}
