#include <assert.h>
#include <stdio.h>
#include "badge_frames.h"
#include "../firmware/src/badge_decode.h"
int main(void){
    uint8_t gray[BADGE_FRAME_W];
    size_t previous=0;
    for(unsigned f=0;f<BADGE_FRAME_COUNT;f++){
        unsigned nonzero=0;
        for(unsigned y=0;y<BADGE_FRAME_H;y++){
            size_t a=badge_rows[f][y],b=badge_rows[f][y+1];
            assert(a==previous&&b>a&&b<=sizeof badge_pixels);
            assert(badge_decode_row(badge_pixels+a,badge_pixels+b,BADGE_FRAME_W,gray));
            for(unsigned x=0;x<BADGE_FRAME_W;x++)nonzero+=gray[x]!=0;
            previous=b;
        }
        assert(nonzero>0);
    }
    assert(previous==sizeof badge_pixels);
    printf("Decoded all %d rows of %d frames; %zu bytes of pixel data\n",BADGE_FRAME_COUNT*BADGE_FRAME_H,BADGE_FRAME_COUNT,sizeof badge_pixels);
}
