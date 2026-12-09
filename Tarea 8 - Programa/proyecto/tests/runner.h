#ifndef TESTS_RUNNER_H
#define TESTS_RUNNER_H

#include <math.h>
#include <stdio.h>
#include <string.h>

extern int t_total;
extern int t_fallos;

#define SUITE(nombre) do { printf("\n== %s ==\n", (nombre)); } while (0)

#define CHECK(cond)                                                            \
    do {                                                                       \
        t_total++;                                                             \
        if (!(cond)) {                                                         \
            t_fallos++;                                                        \
            printf("  FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond);          \
        }                                                                      \
    } while (0)

#define CHECK_STR(a, b)                                                        \
    do {                                                                       \
        const char *t_a = (a);                                                 \
        const char *t_b = (b);                                                 \
        t_total++;                                                             \
        if (t_a == NULL || t_b == NULL || strcmp(t_a, t_b) != 0) {              \
            t_fallos++;                                                        \
            printf("  FALLO %s:%d  \"%s\" != \"%s\"\n", __FILE__, __LINE__,    \
                   t_a == NULL ? "(null)" : t_a, t_b == NULL ? "(null)" : t_b);\
        }                                                                      \
    } while (0)

#define CHECK_EQ(a, b)                                                         \
    do {                                                                       \
        long long t_a = (long long)(a);                                        \
        long long t_b = (long long)(b);                                        \
        t_total++;                                                             \
        if (t_a != t_b) {                                                      \
            t_fallos++;                                                        \
            printf("  FALLO %s:%d  %lld != %lld\n", __FILE__, __LINE__, t_a,   \
                   t_b);                                                       \
        }                                                                      \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                  \
    do {                                                                       \
        double t_a = (a);                                                      \
        double t_b = (b);                                                      \
        t_total++;                                                             \
        if (fabs(t_a - t_b) > (eps)) {                                         \
            t_fallos++;                                                        \
            printf("  FALLO %s:%d  %.4f != %.4f\n", __FILE__, __LINE__, t_a,   \
                   t_b);                                                       \
        }                                                                      \
    } while (0)

void test_fecha(void);
void test_json(void);
void test_validacion(void);
void test_biblioteca(void);
void test_persistencia(void);
void test_render(void);
void test_zonas(void);

int runner_resumen(void);

#endif
