#include "demo.h"
#include <math.h>

float demo_afr(float seconds) {
    float t = fmodf(seconds, 24.0f);
    if (t < 6.0f) return 14.7f + 0.25f * sinf(t * 4.0f);
    if (t < 9.0f) return 14.7f - (t - 6.0f) * 1.1f;
    if (t < 15.0f) return 11.4f + 0.2f * sinf(t * 3.0f);
    if (t < 18.0f) return 11.4f + (t - 15.0f) * 2.4f;
    if (t < 20.0f) return 18.6f;
    return 18.6f - (t - 20.0f) * 0.975f;
}
