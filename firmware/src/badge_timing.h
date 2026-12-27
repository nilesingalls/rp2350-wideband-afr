#ifndef DELSOL_BADGE_TIMING_H
#define DELSOL_BADGE_TIMING_H
#include <stdint.h>
#ifndef BADGE_STARTUP_SECONDS
#define BADGE_STARTUP_SECONDS 5
#endif
#ifndef BADGE_SHUTDOWN_SECONDS
#define BADGE_SHUTDOWN_SECONDS 30
#endif
#ifndef BADGE_FLIP_MS
#define BADGE_FLIP_MS 5000u
#endif
#if BADGE_STARTUP_SECONDS < 0 || BADGE_STARTUP_SECONDS > 15 || BADGE_SHUTDOWN_SECONDS < 0 || BADGE_SHUTDOWN_SECONDS > 120 || BADGE_FLIP_MS < 1
#error Invalid badge timing defaults
#endif
#define BADGE_PI 3.14159265358979323846f
static inline float badge_startup_phase(uint32_t elapsed,uint32_t duration){
    if(!duration||elapsed>=duration)return BADGE_PI;
    /* Ease in/out with brief readable face holds within the configured time. */
    float t=(float)elapsed/duration;
    t=(t-.06f)/.88f;
    if(t<0)t=0;
    if(t>1)t=1;
    return BADGE_PI*t*t*(3-2*t);
}
static inline float badge_shutdown_phase(uint32_t elapsed){
    uint32_t turn=elapsed/BADGE_FLIP_MS;
    float t=(float)(elapsed%BADGE_FLIP_MS)/(float)BADGE_FLIP_MS;
    /* A true constant-speed 360-degree turn: never reverse or stop at either face. */
    return BADGE_PI*((turn%2u)+t);
}
static inline unsigned badge_phase_frame(float phase,unsigned frames){
    /* Round to the nearest unique frame; the full-turn wrap is seamless. */
    return ((unsigned)(phase*(float)frames/(2*BADGE_PI)+.5f))%frames;
}
#endif
