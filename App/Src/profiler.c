#include "profiler.h"
#include <math.h>

void Profiler_Init(Profiler_t* prof, float initial_val, float max_rate) {
    if (!prof) return;
    prof->current        = initial_val;
    prof->target         = initial_val;
    prof->max_rate       = (max_rate > 0.0f) ? max_rate : 0.0f;
    prof->enable_profile = (prof->max_rate > 0.0f);
}

void Profiler_SetTarget(Profiler_t* prof, float target) {
    if (!prof || !isfinite(target)) return;
    prof->target = target;
}

void Profiler_SetMode(Profiler_t* prof, bool enable_profile) {
    if (!prof) return;
    prof->enable_profile = enable_profile;
}

float Profiler_Update(Profiler_t* prof, float dt) {
    if (!prof) return 0.0f;

    if (!prof->enable_profile || prof->max_rate <= 0.0f || dt <= 0.0f) {
        if (!prof->enable_profile) {
            prof->current = prof->target;
        }
        return prof->current;
    }

    float max_step = prof->max_rate * dt;
    float err      = prof->target - prof->current;

    if (fabsf(err) <= max_step) {
        prof->current = prof->target;
    } else if (err > 0.0f) {
        prof->current += max_step;
    } else {
        prof->current -= max_step;
    }

    return prof->current;
}