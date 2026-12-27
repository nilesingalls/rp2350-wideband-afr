#ifndef DELSOL_BADGE_DECODE_H
#define DELSOL_BADGE_DECODE_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
/* Row format: high bit marks a black run; low seven bits plus one are the
 * length. Nonblack runs are followed by that many literal 8-bit intensities. */
static inline bool badge_decode_row(const uint8_t *begin,const uint8_t *end,
                                    unsigned width,uint8_t *row){
    unsigned x=0;
    while(begin<end){
        unsigned tag=*begin++,n=(tag&127u)+1u;
        if(n>width-x)return false;
        if(tag&128u)memset(row+x,0,n);
        else{if((size_t)(end-begin)<n)return false;memcpy(row+x,begin,n);begin+=n;}
        x+=n;
    }
    return x==width;
}
#endif
