#include <stdio.h>
#include <math.h>
#include <string.h>
#include "pico/stdlib.h"
#include "bsp_i2c.h"
#include "bsp_display.h"
#include "../lv_port/lv_port_disp.h"
#include "../lv_port/lv_port_indev.h"
#include "hardware/clocks.h"
#include "hardware/structs/clocks.h"
#include "badge_animation.h"

extern bsp_display_interface_t *display_if;
static lv_obj_t *needle, *readout, *status, *menu, *tick_obj[31], *number_obj[6];
static lv_point_t needle_poly[4];
static float dial_value(float psi){return fmaxf(0.0f,fminf(15.0f,psi));}
static float dial_angle(float psi){return (135.0f+18.0f*dial_value(psi))*0.01745329252f;}
static void draw_needle(lv_event_t *e){
    lv_draw_ctx_t *ctx=lv_event_get_draw_ctx(e);
    lv_area_t a; lv_obj_get_coords(lv_event_get_target(e),&a);
    lv_point_t p[4]; for(int i=0;i<4;i++){p[i].x=needle_poly[i].x+a.x1;p[i].y=needle_poly[i].y+a.y1;}
    lv_draw_rect_dsc_t d;lv_draw_rect_dsc_init(&d);d.bg_color=lv_color_hex(0xf44b32);d.bg_opa=LV_OPA_COVER;
    lv_draw_polygon(ctx,&d,p,4);
}
static void shape(float v){
    float a=dial_angle(v),c=cosf(a),s=sinf(a);
    const float x[]={-25,182,182,-25},y[]={-6,-1.5f,1.5f,6};
    for(int i=0;i<4;i++){needle_poly[i].x=240+lroundf(x[i]*c-y[i]*s);needle_poly[i].y=240+lroundf(x[i]*s+y[i]*c);}
}
static lv_point_t ticks[31][2];
static float shown=0, elapsed=0;
static bool paused=false, colored=true, long_pressed=false;
static lv_point_t polar(float v,float r){
    float a=dial_angle(v);
    return (lv_point_t){240+lroundf(r*cosf(a)),240+lroundf(r*sinf(a))};
}
static lv_obj_t *label(lv_obj_t *parent,const char *s,int x,int y,const lv_font_t *font){
    lv_obj_t *o=lv_label_create(parent);
    lv_label_set_text(o,s);lv_obj_set_style_text_color(o,lv_color_hex(0xefeee5),0);
    lv_obj_set_style_text_font(o,font,0);lv_obj_update_layout(o);
    lv_obj_set_pos(o,x-lv_obj_get_width(o)/2,y-lv_obj_get_height(o)/2);return o;
}
static lv_obj_t *line(lv_point_t *p,int n,int width,uint32_t color){
    lv_obj_t *o=lv_line_create(lv_scr_act());lv_line_set_points(o,p,n);
    lv_obj_set_style_line_width(o,width,0);lv_obj_set_style_line_color(o,lv_color_hex(color),0);
    lv_obj_set_pos(o,0,0);return o;
}
/* Simulate vacuum, boost ramps, and an above-scale reading. No sensor input. */
static float demo(float t){
    t=fmodf(t,24.0f);
    if(t<4) return -9.0f+0.3f*sinf(t*4);           /* idle */
    if(t<8) return -9.0f+3.75f*(t-4);              /* tip-in */
    if(t<12) return 6.0f+1.75f*(t-8);             /* boost ramp */
    if(t<15) return 13.0f+0.3f*sinf(t*4);
    if(t<17) return 13.0f+1.75f*(t-15);           /* beyond dial */
    if(t<19) return 16.5f;
    if(t<21) return 16.5f-12.75f*(t-19);          /* lift */
    return -9.0f+0.2f*sinf(t*3);
}
static void brightness(lv_event_t *e){
    display_if->set_brightness((uint8_t)lv_slider_get_value(lv_event_get_target(e)));
}
/* Display-range palette only: not calibrated safe boost limits. */
static lv_color_t highlight(float mark){
    static const float stops[]={0,6,9,12,15};
    static const int rgb[][3]={{65,220,105},{65,220,105},{245,180,45},{245,110,45},{245,55,48}};
    static const int white[]={239,238,229};
    float p=dial_value(shown);
    int i=0;while(i<3 && p>stops[i+1])i++;
    float t=fmaxf(0,fminf(1,(p-stops[i])/(stops[i+1]-stops[i])));
    float w=colored?fmaxf(0,1-fabsf(mark-p)/2.5f):0;
    int c[3];for(int j=0;j<3;j++)c[j]=lroundf(white[j]+w*(rgb[i][j]+t*(rgb[i+1][j]-rgb[i][j])-white[j]));
    return lv_color_make(c[0],c[1],c[2]);
}
static void refresh_colors(void){
    for(int i=0;i<31;i++){
        lv_color_t c=highlight(i*.5f);
        if(lv_obj_get_style_line_color(tick_obj[i],0).full!=c.full)lv_obj_set_style_line_color(tick_obj[i],c,0);
    }
    for(int i=0;i<6;i++){
        lv_color_t c=highlight(i*3.0f);
        if(lv_obj_get_style_text_color(number_obj[i],0).full!=c.full)lv_obj_set_style_text_color(number_obj[i],c,0);
    }
}
static void refresh_status(void){
    const char *message=shown>15.0f?(paused?"PAUSED / OVER 15":"DEMO / OVER 15"):
                        shown<0.0f?(paused?"PAUSED / VACUUM":"DEMO / VACUUM"):
                        paused?"PAUSED":"DEMO MODE";
    if(lv_label_get_text(status) && strcmp(lv_label_get_text(status),message)!=0){
        lv_label_set_text(status,message);lv_obj_align(status,LV_ALIGN_CENTER,0,160);
    }
}
static void colors(lv_event_t *e){
    colored=lv_obj_has_state(lv_event_get_target(e),LV_STATE_CHECKED);
    refresh_colors();
}
static void close_menu(lv_event_t *e){(void)e;lv_obj_add_flag(menu,LV_OBJ_FLAG_HIDDEN);}
static void preview_shutdown(lv_event_t *e){close_menu(e);badge_preview_shutdown();}
static void touch(lv_event_t *e){
    lv_event_code_t code=lv_event_get_code(e);
    if(code==LV_EVENT_PRESSED)long_pressed=false;
    if(code==LV_EVENT_LONG_PRESSED){long_pressed=true;lv_obj_clear_flag(menu,LV_OBJ_FLAG_HIDDEN);lv_obj_move_foreground(menu);}
    if(code==LV_EVENT_CLICKED && !long_pressed && lv_obj_has_flag(menu,LV_OBJ_FLAG_HIDDEN)){
        paused=!paused;refresh_status();
    }
}
static void update(lv_timer_t *t){
    (void)t;if(paused||badge_active())return;elapsed+=.04f;
    float target=elapsed<1?15.0f*elapsed:elapsed<1.4f?15.0f:elapsed<2.4f?15.0f*(2.4f-elapsed):demo(elapsed-2.4f);
    shown+=(target-shown)*.25f;
    refresh_colors();
    lv_obj_invalidate(needle);shape(shown);lv_obj_invalidate(needle);
    int v=(int)lroundf(fabsf(shown)*10.0f);char b[16];snprintf(b,sizeof b,"%s%d.%d",shown<0 && v!=0?"-":"",v/10,v%10);
    lv_label_set_text(readout,b);lv_obj_align(readout,LV_ALIGN_CENTER,0,80);
    refresh_status();
}
static bool tick(struct repeating_timer *t){(void)t;lv_tick_inc(10);return true;}
int main(void){
    static struct repeating_timer timer;stdio_init_all();sleep_ms(100);
    set_sys_clock_khz(240000,true);
    clock_configure(clk_peri,0,CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,240000000,240000000);
    bsp_i2c_init();lv_init();lv_port_disp_init();lv_port_indev_init();
    add_repeating_timer_ms(10,tick,NULL,&timer);
    lv_obj_t *scr=lv_scr_act();lv_obj_set_style_bg_color(scr,lv_color_hex(0x080909),0);
    lv_obj_clear_flag(scr,LV_OBJ_FLAG_SCROLLABLE);
    for(int i=0;i<=30;i++){
        float v=i*.5f;ticks[i][0]=polar(v,211);ticks[i][1]=polar(v,i%6==0?191:i%2==0?198:203);
        tick_obj[i]=line(ticks[i],2,i%6==0?3:i%2==0?2:1,0xefeee5);
        if(i%6==0){char b[8];snprintf(b,sizeof b,"%d",i/2);lv_point_t p=polar(v,169);number_obj[i/6]=label(scr,b,p.x,p.y,&lv_font_montserrat_20);}
    }
    refresh_colors();
    label(scr,"BOOST",240,155,&lv_font_montserrat_20);
    label(scr,"MANIFOLD PRESSURE",240,181,&lv_font_montserrat_16);
    needle=lv_obj_create(scr);lv_obj_remove_style_all(needle);lv_obj_set_size(needle,480,480);lv_obj_set_pos(needle,0,0);lv_obj_clear_flag(needle,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);shape(0);lv_obj_add_event_cb(needle,draw_needle,LV_EVENT_DRAW_MAIN,NULL);
    lv_obj_t *hub=lv_obj_create(scr);lv_obj_set_size(hub,32,32);lv_obj_center(hub);
    lv_obj_set_style_radius(hub,LV_RADIUS_CIRCLE,0);lv_obj_set_style_bg_color(hub,lv_color_hex(0x242424),0);
    lv_obj_set_style_border_color(hub,lv_color_hex(0x454545),0);lv_obj_clear_flag(hub,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *window=lv_obj_create(scr);lv_obj_set_size(window,156,62);lv_obj_align(window,LV_ALIGN_CENTER,0,80);lv_obj_set_style_radius(window,3,0);lv_obj_set_style_bg_color(window,lv_color_hex(0x111512),0);lv_obj_set_style_border_color(window,lv_color_hex(0x242924),0);lv_obj_clear_flag(window,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
    readout=label(scr,"0.0",240,320,&lv_font_montserrat_48);
    label(scr,"PSI",240,368,&lv_font_montserrat_16);
    status=label(scr,"DEMO MODE",240,400,&lv_font_montserrat_16);
    lv_obj_add_flag(scr,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(scr,touch,LV_EVENT_ALL,NULL);
    menu=lv_obj_create(scr);lv_obj_set_size(menu,320,370);lv_obj_center(menu);lv_obj_clear_flag(menu,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(menu,lv_color_hex(0x202226),0);
    label(menu,"SETTINGS",142,15,&lv_font_montserrat_20);
    label(menu,"Brightness",142,55,&lv_font_montserrat_16);
    lv_obj_t *slider=lv_slider_create(menu);lv_obj_set_width(slider,220);lv_obj_align(slider,LV_ALIGN_TOP_MID,0,78);
    lv_slider_set_range(slider,10,100);lv_slider_set_value(slider,80,LV_ANIM_OFF);lv_obj_add_event_cb(slider,brightness,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_t *cb=lv_checkbox_create(menu);lv_checkbox_set_text(cb,"Dynamic colors");lv_obj_add_state(cb,LV_STATE_CHECKED);lv_obj_set_style_text_color(cb,lv_color_white(),0);lv_obj_align(cb,LV_ALIGN_TOP_MID,0,112);lv_obj_add_event_cb(cb,colors,LV_EVENT_VALUE_CHANGED,NULL);
    badge_timing_controls(menu,155);
    lv_obj_t *preview=lv_btn_create(menu);lv_obj_align(preview,LV_ALIGN_BOTTOM_MID,-54,-8);
    lv_obj_t *ptxt=lv_label_create(preview);lv_label_set_text(ptxt,"Shutdown test");lv_obj_center(ptxt);lv_obj_add_event_cb(preview,preview_shutdown,LV_EVENT_CLICKED,NULL);
    lv_obj_t *btn=lv_btn_create(menu);lv_obj_align(btn,LV_ALIGN_BOTTOM_MID,86,-8);lv_obj_t *txt=lv_label_create(btn);lv_label_set_text(txt,"Close");lv_obj_center(txt);lv_obj_add_event_cb(btn,close_menu,LV_EVENT_CLICKED,NULL);
    lv_obj_add_flag(menu,LV_OBJ_FLAG_HIDDEN);
    badge_init(scr);badge_startup();
    lv_timer_create(update,40,NULL);while(true){lv_timer_handler();sleep_ms(10);}
}
