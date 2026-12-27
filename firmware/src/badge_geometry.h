#ifndef DELSOL_BADGE_GEOMETRY_H
#define DELSOL_BADGE_GEOMETRY_H
#include <math.h>
#include <stdint.h>
#include <stdbool.h>

/* Original vector models based on the supplied Honda and Acura badge reference.
 * Units are normalized to the badge half width. Nothing is rasterized in RAM. */
typedef struct { float x, y; } badge_pt;
typedef void (*badge_draw_fn)(void *, const badge_pt *, unsigned, uint32_t, uint32_t);
typedef struct { void *ctx; badge_draw_fn draw; float scale, tilt, light; } badge_view;

static uint32_t badge_gray(float v){
    unsigned n=(unsigned)fmaxf(0,fminf(255,v));
    return (n<<16)|(n<<8)|(unsigned)fminf(255,n+5);
}
/* A dark reflected horizon and bright sky bands make the faces read as chrome. */
static uint32_t badge_chrome(float y,float light){
    const float stops[]={-1,-.78f,-.48f,-.18f,-.035f,.035f,.12f,.38f,.66f,1};
    const float shades[]={95,250,175,230,250,47,85,190,245,114};
    y=fmaxf(-1,fminf(1,y+light*.07f));
    unsigned i=0;while(i<8 && y>stops[i+1])i++;
    float t=(y-stops[i])/(stops[i+1]-stops[i]);
    return badge_gray(shades[i]+t*(shades[i+1]-shades[i]));
}
static badge_pt badge_project(const badge_view *v,badge_pt p,float depth){
    float perspective=1.0f/(1.0f-.16f*v->tilt*p.x);
    return (badge_pt){240+145*(v->scale*p.x+v->tilt*depth)*perspective,
                      240+145*p.y*perspective};
}
static void badge_emit(const badge_view *v,const badge_pt *p,unsigned n,float z,uint32_t c1,uint32_t c2){
    badge_pt q[4];for(unsigned i=0;i<n;i++)q[i]=badge_project(v,p[i],z);
    v->draw(v->ctx,q,n,c1,c2);
}
static badge_pt badge_ring_pt(float a,float aspect,float power,float inset){
    float c=cosf(a),s=sinf(a);
    return (badge_pt){copysignf(powf(fabsf(c),power),c)*(1-inset),
        copysignf(powf(fabsf(s),power),s)*(aspect-inset)};
}
static void badge_ring(const badge_view *v,bool acura){
    enum { n=64 };
    static badge_pt rings[2][n+1][4];
    static bool ready=false;
    if(!ready){
        static const float inset[]={0,.023f,.105f,.083f};
        for(unsigned f=0;f<2;f++)
            for(unsigned i=0;i<=n;i++)
                for(unsigned j=0;j<4;j++)
                    rings[f][i][j]=badge_ring_pt(6.283185307f*i/n,f?.94f:.79f,f?.75f:.56f,inset[j]);
        ready=true;
    }
    for(unsigned i=0;i<n;i++){
        float a=6.283185307f*i/n;
        badge_pt outer[]={rings[acura][i][0],rings[acura][i+1][0]};
        badge_pt shoulder[]={rings[acura][i][1],rings[acura][i+1][1]};
        badge_pt inner[]={rings[acura][i][2],rings[acura][i+1][2]};
        badge_pt lip[]={rings[acura][i][3],rings[acura][i+1][3]};
        badge_pt p[4]={outer[0],outer[1],shoulder[1],shoulder[0]};
        float normal=cosf(a+v->light*.7f);
        badge_emit(v,p,4,0,badge_gray(115+110*fabsf(normal)),badge_gray(240-80*fabsf(normal)));
        p[0]=shoulder[0];p[1]=shoulder[1];p[2]=lip[1];p[3]=lip[0];
        badge_emit(v,p,4,0,badge_chrome(p[0].y,v->light),badge_chrome(p[1].y,v->light));
        p[0]=lip[0];p[1]=lip[1];p[2]=inner[1];p[3]=inner[0];
        badge_emit(v,p,4,0,badge_gray(80+160*fabsf(normal)),badge_gray(45+100*fabsf(normal)));
    }
}
/* Fill simple silhouettes with horizontal chrome bands. Each intersection pair
 * forms a convex trapezoid, so LVGL's polygon primitive never sees a concavity.
 * Split at every vertex as well as at fixed bands to handle notches correctly. */
static void badge_fill(const badge_view *v,const badge_pt *p,unsigned n){
    float ys[64];unsigned ny=0;
    for(unsigned i=0;i<n;i++)ys[ny++]=p[i].y;
    for(int i=-19;i<=19;i++)ys[ny++]=i*.05f;
    for(unsigned i=1;i<ny;i++){float k=ys[i];unsigned j=i;while(j&&ys[j-1]>k){ys[j]=ys[j-1];j--;}ys[j]=k;}
    for(unsigned r=1;r<ny;r++){
        float y0=ys[r-1],y1=ys[r],mid=(y0+y1)*.5f;
        if(y1-y0<.0001f)continue;
        float xm[20],xa[20],xb[20];unsigned k=0;
        for(unsigned i=0;i<n;i++){
            badge_pt a=p[i],b=p[(i+1)%n];
            if(!((a.y<=mid&&mid<b.y)||(b.y<=mid&&mid<a.y)))continue;
            float slope=(b.x-a.x)/(b.y-a.y);
            float m=a.x+(mid-a.y)*slope;
            unsigned j=k++;while(j&&xm[j-1]>m){xm[j]=xm[j-1];xa[j]=xa[j-1];xb[j]=xb[j-1];j--;}
            xm[j]=m;xa[j]=a.x+(y0-a.y)*slope;xb[j]=a.x+(y1-a.y)*slope;
        }
        for(unsigned j=0;j+1<k;j+=2){
            badge_pt q[4]={{xa[j],y0},{xa[j+1],y0},{xb[j+1],y1},{xb[j],y1}};
            badge_emit(v,q,4,0,badge_chrome(y0,v->light),badge_chrome(y1,v->light));
        }
    }
    /* A thin polished bevel around the contour. */
    for(unsigned i=0;i<n;i++){
        badge_pt a=p[i],b=p[(i+1)%n];
        float dx=b.x-a.x,dy=b.y-a.y,len=sqrtf(dx*dx+dy*dy);
        if(len<.001f)continue;
        float nx=-dy/len*.015f,ny=dx/len*.015f;
        badge_pt q[4]={a,b,{b.x+nx,b.y+ny},{a.x+nx,a.y+ny}};
        float spec=.5f+.5f*cosf(atan2f(dy,dx)+v->light);
        badge_emit(v,q,4,0,badge_gray(110+145*spec),badge_gray(90+150*spec));
    }
}
static void badge_render(void *ctx,badge_draw_fn draw,float phase){
    static const badge_pt h[]={
        {-.66f,-.69f},{-.44f,-.71f},{-.32f,-.25f},{-.26f,-.15f},{-.18f,-.12f},
        {.18f,-.12f},{.26f,-.15f},{.32f,-.25f},{.44f,-.71f},{.66f,-.69f},
        {.53f,.69f},{.34f,.71f},{.28f,.35f},{.21f,.24f},{.13f,.22f},
        {-.13f,.22f},{-.21f,.24f},{-.28f,.35f},{-.34f,.71f},{-.53f,.69f}
    };
    static const badge_pt al[]={{-.055f,-.83f},{-.017f,-.82f},{-.017f,-.17f},
        {-.085f,-.08f},{-.47f,.78f},{-.56f,.76f},{-.39f,.13f},{-.20f,-.42f}};
    static const badge_pt ar[]={{.017f,-.82f},{.055f,-.83f},{.20f,-.42f},{.39f,.13f},
        {.56f,.76f},{.47f,.78f},{.085f,-.08f},{.017f,-.17f}};
    static const badge_pt cross[]={{-.16f,-.13f},{.16f,-.13f},{.20f,-.015f},{-.20f,-.015f}};
    float c=cosf(phase),s=sinf(phase);
    bool acura=c<0;
    badge_view v={ctx,draw,fabsf(c),acura?-s:s,s};
    if(v.scale<.035f){
        /* Physical chrome edge as the emblem turns side-on. */
        badge_pt edge[4]={{-.035f,-.82f},{.035f,-.82f},{.035f,.82f},{-.035f,.82f}};
        v.scale=1;v.tilt=0;badge_emit(&v,edge,4,0,0xe5e8ed,0x454a52);return;
    }
    badge_ring(&v,acura);
    if(acura){
        badge_fill(&v,al,sizeof al/sizeof *al);badge_fill(&v,ar,sizeof ar/sizeof *ar);
        badge_fill(&v,cross,sizeof cross/sizeof *cross);
    }else badge_fill(&v,h,sizeof h/sizeof *h);
}
#endif
