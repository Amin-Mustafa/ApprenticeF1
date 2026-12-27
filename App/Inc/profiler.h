#ifndef PROFILER_H
#define PROFILER_H

#include <stdbool.h>

typedef struct {
    float current;
    float target;
    float max_rate;
    bool  enable_profile;
} Profiler_t;

void  Profiler_Init(Profiler_t* prof, float initial_val, float max_rate);
void  Profiler_SetTarget(Profiler_t* prof, float target);
void  Profiler_SetMode(Profiler_t* prof, bool enable_profile);
float Profiler_Update(Profiler_t* prof, float dt);

#endif /* PROFILER_H */