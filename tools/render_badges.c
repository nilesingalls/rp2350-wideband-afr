/* Host-side renderer for the Del Sol chrome badge animation.
 * Builds actual rounded 3D surfaces from smooth 2D contours and casts camera rays
 * against their signed distance fields. The environment is fixed in camera/world
 * space, so reflected light moves naturally across the turning metal.
 * No external image assets or rendering libraries are required. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#define W 320
#define H 260
#define FRAMES 200
#define GRID 640
#define PI 3.14159265358979323846f
#define EXT 1.22f
#define STEP (2*EXT/(GRID-1))
typedef struct{float x,y;} P;
typedef struct{float x,y,z;} V;
typedef struct{P p[512];int n;} Poly;
typedef struct{uint8_t *data;uint32_t row[H+1],size;} Frame;
static float field[2][GRID][GRID];
static Frame frames[FRAMES];
static atomic_uint next;
static int preview;
static const char *preview_dir;
static float clamp(float x,float a,float b){return fmaxf(a,fminf(b,x));}
static float mix(float a,float b,float t){return a+(b-a)*t;}
static float smooth(float a,float b,float x){float t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t);}
static void pt(Poly *p,float x,float y){p->p[p->n++]=(P){x,y};}
static void bez(Poly *p,float x1,float y1,float x2,float y2,float x3,float y3){
    P a=p->p[p->n-1];
    for(int i=1;i<=12;i++){float t=i/12.f,u=1-t;pt(p,u*u*u*a.x+3*u*u*t*x1+3*u*t*t*x2+t*t*t*x3,u*u*u*a.y+3*u*u*t*y1+3*u*t*t*y2+t*t*t*y3);}
}
static Poly ring(float rx,float ry,float exp){
    Poly p={0};for(int i=0;i<128;i++){float a=2*PI*i/128.f,c=cosf(a),s=sinf(a);pt(&p,rx*copysignf(powf(fabsf(c),exp),c),ry*copysignf(powf(fabsf(s),exp),s));}return p;
}
static Poly honda(void){
    Poly p={0};
    pt(&p,-.65f,-.73f);bez(&p,-.59f,-.75f,-.49f,-.75f,-.44f,-.72f);
    bez(&p,-.41f,-.56f,-.34f,-.30f,-.27f,-.13f);
    bez(&p,-.23f,-.032f,-.13f,-.025f,0,-.025f);
    bez(&p,.13f,-.025f,.23f,-.032f,.27f,-.13f);
    bez(&p,.34f,-.30f,.41f,-.56f,.44f,-.72f);
    bez(&p,.49f,-.75f,.59f,-.75f,.65f,-.73f);
    bez(&p,.64f,-.28f,.59f,.32f,.53f,.73f);
    pt(&p,.34f,.73f);bez(&p,.30f,.57f,.275f,.38f,.20f,.30f);
    bez(&p,.16f,.26f,.08f,.25f,0,.25f);
    bez(&p,-.08f,.25f,-.16f,.26f,-.20f,.30f);
    bez(&p,-.275f,.38f,-.30f,.57f,-.34f,.73f);
    pt(&p,-.53f,.73f);bez(&p,-.59f,.32f,-.64f,-.28f,-.65f,-.73f);
    return p;
}
static Poly acura(void){
    /* One continuous caliper silhouette, with a narrow tapered slit at the top. */
    Poly p={0};pt(&p,-.053f,-.75f);
    bez(&p,-.092f,-.59f,-.17f,-.37f,-.255f,-.16f);
    bez(&p,-.34f,.10f,-.40f,.38f,-.49f,.74f);
    bez(&p,-.49f,.76f,-.47f,.76f,-.45f,.73f);
    bez(&p,-.34f,.51f,-.19f,.21f,-.10f,.065f);
    bez(&p,-.065f,.015f,-.036f,-.007f,0,-.007f);
    bez(&p,.036f,-.007f,.065f,.015f,.10f,.065f);
    bez(&p,.19f,.21f,.34f,.51f,.45f,.73f);
    bez(&p,.47f,.76f,.49f,.76f,.49f,.74f);
    bez(&p,.40f,.38f,.34f,.10f,.255f,-.16f);
    bez(&p,.17f,-.37f,.092f,-.59f,.053f,-.75f);
    pt(&p,.017f,-.75f);pt(&p,.018f,-.11f);
    bez(&p,.018f,-.080f,-.018f,-.080f,-.018f,-.11f);
    pt(&p,-.017f,-.75f);return p;
}
static float poly_dist(const Poly *p,float x,float y){
    float best=1e9f;int inside=0;
    for(int i=0,j=p->n-1;i<p->n;j=i++){
        P a=p->p[j],b=p->p[i];float dx=b.x-a.x,dy=b.y-a.y,xx=x-a.x,yy=y-a.y;
        float dd=dx*dx+dy*dy;
        if(dd>1e-12f){float t=clamp((xx*dx+yy*dy)/dd,0,1);float ex=xx-t*dx,ey=yy-t*dy;best=fminf(best,ex*ex+ey*ey);}
        if((a.y>y)!=(b.y>y)&&x<(b.x-a.x)*(y-a.y)/(b.y-a.y)+a.x)inside=!inside;
    }
    return sqrtf(best)*(inside?-1:1);
}
static void make_field(int logo){
    float rx=logo?.849f:1.025f,ry=.804f,th=logo?.087f:.080f,e=logo?.76f:.58f;
    Poly out=ring(rx,ry,e),in=ring(rx-th,ry-th,e),glyph=logo?acura():honda();
    for(int j=0;j<GRID;j++)for(int i=0;i<GRID;i++){
        float x=-EXT+i*STEP,y=-EXT+j*STEP;
        float a=poly_dist(&out,x,y),b=poly_dist(&in,x,y);
        field[logo][j][i]=fminf(fmaxf(a,-b),poly_dist(&glyph,x,y));
    }
}
static float planar(int logo,float x,float y){
    float gx=(x+EXT)/STEP,gy=(y+EXT)/STEP;
    if(gx<0||gy<0||gx>=GRID-1||gy>=GRID-1)return fmaxf(fabsf(x)-1.025f,fabsf(y)-.804f);
    int i=(int)gx,j=(int)gy;
    return mix(mix(field[logo][j][i],field[logo][j][i+1],gx-i),mix(field[logo][j+1][i],field[logo][j+1][i+1],gx-i),gy-j);
}
static float sdf(int logo,V p){
    float d=planar(logo,p.x,p.y);
    /* Rounded edges with a subtly convex polished face. */
    float r=.033f,half=.053f+.035f*smooth(0,.11f,-d);
    float a=d+r,b=fabsf(p.z)-half+r;
    float aa=fmaxf(0,a),bb=fmaxf(0,b);
    return sqrtf(aa*aa+bb*bb)+fminf(fmaxf(a,b),0)-r;
}
static V norm(V a){float k=1/sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);return(V){a.x*k,a.y*k,a.z*k};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V yaw(V a,float c,float s){return(V){c*a.x+s*a.z,a.y,-s*a.x+c*a.z};}
static V normal(int l,V p){
    const float e=.0025f;
    return norm((V){sdf(l,(V){p.x+e,p.y,p.z})-sdf(l,(V){p.x-e,p.y,p.z}),sdf(l,(V){p.x,p.y+e,p.z})-sdf(l,(V){p.x,p.y-e,p.z}),sdf(l,(V){p.x,p.y,p.z+e})-sdf(l,(V){p.x,p.y,p.z-e})});
}
static float shade(V n,V v){
    float d=fmaxf(0,dot(n,v));V r={2*d*n.x-v.x,2*d*n.y-v.y,2*d*n.z-v.z};
    /* Stationary studio/vehicle reflection environment: overhead panel, dark
     * horizon, bright lower bounce, and a narrow softbox behind the viewer. */
    float sky=smooth(.04f,.40f,-r.y),floor=smooth(.12f,.65f,r.y);
    float env=.075f+.38f*sky+.21f*floor;
    float horizon=expf(-powf((r.y-.13f)/.105f,2));
    env*=1-.70f*horizon;
    float key=smooth(.79f,.99f,dot(r,(V){-.36f,-.24f,.902f}));
    float strip=smooth(.82f,.985f,dot(r,(V){.59f,-.07f,.805f}));
    float fill=smooth(.70f,.97f,dot(r,(V){.05f,.69f,.722f}));
    env+=1.15f*key+.42f*strip+.23f*fill;
    /* Fresnel brightening at glancing angles. */
    env+=.12f*powf(1-d,3);
    return 255*powf(clamp(env,0,1),.52f);
}
static float ray(int logo,float c,float s,float stretch,float px,float py){
    /* Small perspective from a virtual camera about five badge widths away. */
    V worlddir=norm((V){px,py,-5.6f}),v={-worlddir.x,-worlddir.y,-worlddir.z};
    V origin=yaw((V){0,0,5.6f},c,-s),dir=yaw(worlddir,c,-s);
    origin.x/=stretch;dir.x/=stretch;
    float t=4.20f/(-worlddir.z),end=7.0f/(-worlddir.z);
    for(int i=0;i<75&&t<end;i++){
        V p={origin.x+t*dir.x,origin.y+t*dir.y,origin.z+t*dir.z};
        float d=sdf(logo,p);
        if(d<.0014f){V local=normal(logo,p);local.x/=stretch;V n=yaw(norm(local),c,s);return shade(n,v);}
        t+=fmaxf(.0017f,d*.81f);
    }
    return 0;
}
static void render(unsigned f,uint8_t *pixels){
    float phase=2*PI*f/FRAMES;int logo=(phase>PI/2&&phase<3*PI/2);
    float a=phase-(logo?PI:phase>3*PI/2?2*PI:0),c=cosf(a),s=sinf(a);
    /* Match both side profiles at the edge-on transition while keeping the
     * original face-on proportions of each emblem. */
    float stretch=logo?1+.20f*(1-smooth(0,.32f,fabsf(c))):1;
    const float pxscale=2.18f/W;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float px=(x+.5f-W*.5f)*pxscale,py=(y+.5f-H*.5f)*pxscale;
        if(fabsf(px)>(logo?.86f:1.04f)*stretch*fabsf(c)+.12f*fabsf(s)+.18f||fabsf(py)>.99f){pixels[y*W+x]=0;continue;}
        /* 2x2 subpixel coverage softens contours and reflection edges. */
        float sum=0;
        for(int sy=-1;sy<=1;sy+=2)for(int sx=-1;sx<=1;sx+=2)
            sum+=ray(logo,c,s,stretch,px+sx*.25f*pxscale,py+sy*.25f*pxscale);
        pixels[y*W+x]=(uint8_t)clamp(sum*.25f+.5f,0,255);
    }
}
static void pack(Frame *f,const uint8_t *p){
    f->data=malloc(W*H*2u);if(!f->data){perror("malloc");exit(1);}
    uint32_t k=0;
    for(int y=0;y<H;y++){
        f->row[y]=k;
        for(int x=0;x<W;){
            int zero=p[y*W+x]==0,n=1;
            while(x+n<W&&n<128&&(p[y*W+x+n]==0)==zero)n++;
            f->data[k++]=(uint8_t)((zero?128:0)|(n-1));
            if(!zero){memcpy(f->data+k,p+y*W+x,n);k+=(uint32_t)n;}
            x+=n;
        }
    }
    f->row[H]=f->size=k;
}
static void write_ppm(unsigned f,const uint8_t *p){
    char path[1024];snprintf(path,sizeof path,"%s/frame-%03u.pgm",preview_dir,f);
    FILE *o=fopen(path,"wb");if(!o){perror(path);exit(1);}
    fprintf(o,"P5\n%d %d\n255\n",W,H);fwrite(p,1,W*H,o);fclose(o);
}
static void *worker(void *unused){
    (void)unused;uint8_t p[W*H];
    for(;;){unsigned f=atomic_fetch_add(&next,1);if(f>=FRAMES)break;
        render(f,p);if(preview)write_ppm(f,p);pack(&frames[f],p);
    }return NULL;
}
int main(int argc,char **argv){
    if(argc<2||argc>3){fprintf(stderr,"Usage: %s OUTPUT_HEADER [PGM_PREVIEW_DIR]\n",argv[0]);return 1;}
    preview=argc==3;preview_dir=preview?argv[2]:NULL;
    make_field(0);make_field(1);
    pthread_t threads[4];for(int i=0;i<4;i++)if(pthread_create(&threads[i],NULL,worker,NULL)){fputs("pthread_create failed\n",stderr);return 1;}
    for(int i=0;i<4;i++)pthread_join(threads[i],NULL);
    FILE *o=fopen(argv[1],"w");if(!o){perror(argv[1]);return 1;}
    fprintf(o,"/* Generated by tools/render_badges.c. */\n#ifndef DELSOL_BADGE_FRAMES_H\n#define DELSOL_BADGE_FRAMES_H\n#include <stdint.h>\n#define BADGE_FRAME_W %d\n#define BADGE_FRAME_H %d\n#define BADGE_FRAME_COUNT %d\n",W,H,FRAMES);
    fputs("static const uint32_t badge_rows[BADGE_FRAME_COUNT][BADGE_FRAME_H+1]={\n",o);
    uint32_t base=0;
    for(unsigned f=0;f<FRAMES;f++){
        fputc('{',o);for(int y=0;y<=H;y++)fprintf(o,"%u,",base+frames[f].row[y]);
        fputs("},\n",o);base+=frames[f].size;
    }
    fputs("};\nstatic const uint8_t badge_pixels[]={\n",o);
    unsigned n=0;
    for(unsigned f=0;f<FRAMES;f++){for(uint32_t i=0;i<frames[f].size;i++){fprintf(o,"%u,",frames[f].data[i]);if(++n%32==0)fputc('\n',o);}free(frames[f].data);}
    fputs("};\n#endif\n",o);int ok=!ferror(o);if(fclose(o))ok=0;
    fprintf(stderr,"Chrome frames: %u bytes pixels + %zu bytes rows\n",base,(size_t)FRAMES*(H+1)*sizeof(uint32_t));return ok?0:1;
}
