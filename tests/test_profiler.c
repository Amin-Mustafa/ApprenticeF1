#include "profiler.h"

#include <math.h>
#include <stdio.h>

static int s_tests_run = 0;
static int s_failures  = 0;

#define CHECK(cond)                                                               \
    do {                                                                          \
        if (!(cond)) {                                                            \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
            s_failures++;                                                         \
            return;                                                               \
        }                                                                         \
    } while (0)

#define RUN_TEST(fn)                                                              \
    do {                                                                          \
        s_tests_run++;                                                            \
        fn();                                                                     \
    } while (0)

static int approx_eq(float a, float b) {
    return fabsf(a - b) < 1e-4f;
}

static void test_init_and_zero_dt(void) {
    Profiler_t p;
    Profiler_Init(&p, 10.0f, 60.0f);
    CHECK(approx_eq(p.current, 10.0f));
    CHECK(approx_eq(p.target, 10.0f));
    CHECK(p.enable_profile);

    Profiler_SetTarget(&p, 70.0f);
    CHECK(approx_eq(Profiler_Update(&p, 0.0f), 10.0f));
    CHECK(approx_eq(Profiler_Update(&p, -0.1f), 10.0f));
}

static void test_profiled_ramp_and_no_overshoot(void) {
    Profiler_t p;
    Profiler_Init(&p, 0.0f, 60.0f);
    Profiler_SetTarget(&p, 45.0f);

    /* 0.5 s at 60 deg/s -> 30 deg */
    CHECK(approx_eq(Profiler_Update(&p, 0.5f), 30.0f));
    /* Another 0.5 s would be 60 deg, must clamp cleanly at 45 deg */
    CHECK(approx_eq(Profiler_Update(&p, 0.5f), 45.0f));

    /* Reverse direction */
    Profiler_SetTarget(&p, -45.0f);
    CHECK(approx_eq(Profiler_Update(&p, 0.5f), 15.0f));
    CHECK(approx_eq(Profiler_Update(&p, 2.0f), -45.0f));
}

static void test_raw_mode_and_invalid_inputs(void) {
    Profiler_t p;
    Profiler_Init(&p, 0.0f, 60.0f);
    Profiler_SetMode(&p, false);
    Profiler_SetTarget(&p, 80.0f);

    CHECK(approx_eq(Profiler_Update(&p, 0.01f), 80.0f));

    /* Non-finite target must be ignored */
    Profiler_SetTarget(&p, NAN);
    CHECK(approx_eq(p.target, 80.0f));
    Profiler_SetTarget(&p, INFINITY);
    CHECK(approx_eq(p.target, 80.0f));

    /* NULL safety */
    Profiler_Init(NULL, 0.0f, 10.0f);
    Profiler_SetTarget(NULL, 10.0f);
    Profiler_SetMode(NULL, true);
    CHECK(approx_eq(Profiler_Update(NULL, 0.01f), 0.0f));
}

int main(void) {
    RUN_TEST(test_init_and_zero_dt);
    RUN_TEST(test_profiled_ramp_and_no_overshoot);
    RUN_TEST(test_raw_mode_and_invalid_inputs);

    if (s_failures != 0) {
        fprintf(stderr, "%d failure(s) across %d test(s)\n", s_failures, s_tests_run);
        return 1;
    }
    printf("OK (%d test groups passed)\n", s_tests_run);
    return 0;
}