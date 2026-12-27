#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "../firmware/src/badge_timing.h"
#include "../firmware/src/badge_decode.h"
int main(void){
    assert(badge_startup_phase(0,5000)==0);
    assert(fabsf(badge_startup_phase(2500,5000)-BADGE_PI/2)<.001f);
    assert(fabsf(badge_startup_phase(5000,5000)-BADGE_PI)<.001f);
    assert(fabsf(badge_startup_phase(0,0)-BADGE_PI)<.001f);
    assert(fabsf(badge_shutdown_phase(5000)-BADGE_PI)<.001f);
    assert(badge_shutdown_phase(10000)==0);
    for(unsigned ms=0;ms<30000;ms+=50){
        unsigned frame=badge_phase_frame(badge_shutdown_phase(ms),200);
        assert(frame==(ms/50)%200);
    }
    uint8_t packed[]={0x81,0x02,11,22,33,0x80},result[6];
    assert(badge_decode_row(packed,packed+sizeof packed,6,result));
    assert(!memcmp(result,(uint8_t[]){0,0,11,22,33,0},6));
    assert(!badge_decode_row(packed,packed+sizeof packed-2,6,result));
    assert(!badge_decode_row(packed,packed+sizeof packed,5,result));
    puts("Continuous 20 FPS rotation, startup and row decoding tests passed");
}
