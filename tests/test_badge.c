#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../firmware/src/badge_geometry.h"
#include "../firmware/src/badge_timing.h"
static unsigned count;
static void check(void *ctx,const badge_pt *p,unsigned n,uint32_t top,uint32_t bottom){
    (void)ctx;(void)top;(void)bottom;
    assert(n>=3&&n<=4);
    for(unsigned i=0;i<n;i++){
        assert(isfinite(p[i].x)&&isfinite(p[i].y));
        assert(p[i].x>=0&&p[i].x<=480&&p[i].y>=0&&p[i].y<=480);
    }
    count++;
}
int main(void){
    assert(badge_startup_phase(0,5000)==0);
    assert(fabsf(badge_startup_phase(2500,5000)-BADGE_PI/2)<.001f);
    assert(fabsf(badge_startup_phase(5000,5000)-BADGE_PI)<.001f);
    assert(fabsf(badge_startup_phase(0,0)-BADGE_PI)<.001f);
    assert(fabsf(badge_shutdown_phase(5000)-BADGE_PI)<.001f);
    assert(badge_shutdown_phase(10000)==0);
    for(unsigned ms=0;ms<30000;ms+=50){
        count=0;badge_render(NULL,check,badge_shutdown_phase(ms));assert(count>0);
    }
    puts("Badge geometry and startup/shutdown phase tests passed");
}
