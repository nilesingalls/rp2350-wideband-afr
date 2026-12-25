#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "bsp_i2c.h"
#include "bsp_display.h"
#include "../lv_port/lv_port_disp.h"
#include "../lv_port/lv_port_indev.h"
#include "hardware/clocks.h"
#include "hardware/structs/clocks.h"

extern bsp_display_interface_t *display_if;
static lv_obj_t *needle[3], *readout, *status, *menu, *bands[3];
static lv_point_t points[3][2], ticks[51][2], band_points[3][51];
static float shown=9, elapsed=0;
static bool paused=false, colored=true, long_pressed=false;
static lv_point_t polar(float v,float r){
    float a=(135+(v-9)*27)*0.01745329252f;
    return (lv_point_t){240+lroundf(r*cosf(a)),240+lroundf(r*sinf(a))};
}
static lv_obj_t *label(lv_obj_t *parent,const char *s,int x,int y,const lv_font_t *font){
    lv_obj_t *o=lv_label_create(parent);
    lv_label_set_text(o,s);lv_obj_set_style_text_color(o,lv_color_white(),0);
    lv_obj_set_style_text_font(o,font,0);lv_obj_update_layout(o);
    lv_obj_set_pos(o,x-lv_obj_get_width(o)/2,y-lv_obj_get_height(o)/2);return o;
}
static lv_obj_t *line(lv_point_t *p,int n,int width,uint32_t color){
    lv_obj_t *o=lv_line_create(lv_scr_act());lv_line_set_points(o,p,n);
    lv_obj_set_style_line_width(o,width,0);lv_obj_set_style_line_color(o,lv_color_hex(color),0);
    lv_obj_set_pos(o,0,0);return o;
}
static float demo(float t){
    t=fmodf(t,24);if(t<6)return 14.7f+.25f*sinf(t*4);
    if(t<9)return 14.7f-(t-6)*1.1f;
    if(t<15)return 11.4f+.2f*sinf(t*3);
    if(t<18)return 11.4f+(t-15)*2.4f;
    if(t<20)return 18.6f;return 18.6f-(t-20)*.975f;
}
static void brightness(lv_event_t *e){
    display_if->set_brightness((uint8_t)lv_slider_get_value(lv_event_get_target(e)));
}
static void colors(lv_event_t *e){
    colored=lv_obj_has_state(lv_event_get_target(e),LV_STATE_CHECKED);
    for(int i=0;i<3;i++){if(colored)lv_obj_clear_flag(bands[i],LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(bands[i],LV_OBJ_FLAG_HIDDEN);}
}
static void close_menu(lv_event_t *e){(void)e;lv_obj_add_flag(menu,LV_OBJ_FLAG_HIDDEN);}
static void touch(lv_event_t *e){
    lv_event_code_t code=lv_event_get_code(e);
    if(code==LV_EVENT_PRESSED)long_pressed=false;
    if(code==LV_EVENT_LONG_PRESSED){long_pressed=true;lv_obj_clear_flag(menu,LV_OBJ_FLAG_HIDDEN);lv_obj_move_foreground(menu);}
    if(code==LV_EVENT_CLICKED && !long_pressed && lv_obj_has_flag(menu,LV_OBJ_FLAG_HIDDEN)){
        paused=!paused;lv_label_set_text(status,paused?"PAUSED":"DEMO MODE");
    }
}
static void update(lv_timer_t *t){
    (void)t;if(paused)return;elapsed+=.04f;
    float target=elapsed<1?9+10*elapsed:elapsed<2?19-4.3f*(elapsed-1):demo(elapsed-2);
    shown+=(target-shown)*.25f;
    for(int i=0;i<3;i++)lv_obj_invalidate(needle[i]);
    for(int i=0;i<3;i++){
        points[i][0]=polar(shown,i==0?-12:i==1?55:115);
        points[i][1]=polar(shown,i==0?55:i==1?115:177);
        lv_line_set_points(needle[i],points[i],2);lv_obj_invalidate(needle[i]);
    }
    int v=(int)(shown*10+.5f);char b[16];snprintf(b,sizeof b,"%d.%d",v/10,v%10);
    lv_label_set_text(readout,b);lv_obj_align(readout,LV_ALIGN_CENTER,0,75);
}
static bool tick(struct repeating_timer *t){(void)t;lv_tick_inc(10);return true;}
int main(void){
    static struct repeating_timer timer;stdio_init_all();sleep_ms(100);
    set_sys_clock_khz(240000,true);
    clock_configure(clk_peri,0,CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,240000000,240000000);
    bsp_i2c_init();lv_init();lv_port_disp_init();lv_port_indev_init();
    add_repeating_timer_ms(10,tick,NULL,&timer);
    lv_obj_t *scr=lv_scr_act();lv_obj_set_style_bg_color(scr,lv_color_hex(0x101216),0);
    lv_obj_clear_flag(scr,LV_OBJ_FLAG_SCROLLABLE);
    const float starts[]={9,14.2f,15.2f}, ends[]={14.2f,15.2f,19};
    const uint32_t palette[]={0xe34a42,0x48bb78,0xe6ae42};
    for(int j=0;j<3;j++){for(int i=0;i<=50;i++)band_points[j][i]=polar(starts[j]+(ends[j]-starts[j])*i/50,222);bands[j]=line(band_points[j],51,4,palette[j]);}
    for(int i=0;i<=50;i++){
        float v=9+i*.2f;ticks[i][0]=polar(v,211);ticks[i][1]=polar(v,i%5==0?191:203);
        line(ticks[i],2,i%5==0?3:1,0xffffff);
        if(i%5==0){char b[8];snprintf(b,sizeof b,"%d",9+i/5);lv_point_t p=polar(v,169);label(scr,b,p.x,p.y,&lv_font_montserrat_20);}
    }
    label(scr,"WIDEBAND",240,145,&lv_font_montserrat_20);
    label(scr,"AIR / FUEL",240,169,&lv_font_montserrat_16);
    for(int i=0;i<3;i++){points[i][0]=polar(9,0);points[i][1]=polar(9,1);needle[i]=line(points[i],2,9-i*3,0xff3838);}
    lv_obj_t *hub=lv_obj_create(scr);lv_obj_set_size(hub,32,32);lv_obj_center(hub);
    lv_obj_set_style_radius(hub,LV_RADIUS_CIRCLE,0);lv_obj_set_style_bg_color(hub,lv_color_hex(0x303236),0);
    lv_obj_set_style_border_color(hub,lv_color_hex(0x777777),0);lv_obj_clear_flag(hub,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
    readout=label(scr,"9.0",240,315,&lv_font_montserrat_48);
    label(scr,"AFR",240,355,&lv_font_montserrat_16);
    status=label(scr,"DEMO MODE",240,400,&lv_font_montserrat_16);
    lv_obj_add_flag(scr,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(scr,touch,LV_EVENT_ALL,NULL);
    menu=lv_obj_create(scr);lv_obj_set_size(menu,300,260);lv_obj_center(menu);lv_obj_clear_flag(menu,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(menu,lv_color_hex(0x202226),0);
    label(menu,"SETTINGS",132,22,&lv_font_montserrat_20);
    label(menu,"Brightness",132,65,&lv_font_montserrat_16);
    lv_obj_t *slider=lv_slider_create(menu);lv_obj_set_width(slider,220);lv_obj_align(slider,LV_ALIGN_TOP_MID,0,85);
    lv_slider_set_range(slider,10,100);lv_slider_set_value(slider,80,LV_ANIM_OFF);lv_obj_add_event_cb(slider,brightness,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_t *cb=lv_checkbox_create(menu);lv_checkbox_set_text(cb,"Color bands");lv_obj_set_style_text_color(cb,lv_color_white(),0);lv_obj_add_state(cb,LV_STATE_CHECKED);lv_obj_align(cb,LV_ALIGN_TOP_MID,0,125);lv_obj_add_event_cb(cb,colors,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_t *btn=lv_btn_create(menu);lv_obj_align(btn,LV_ALIGN_BOTTOM_MID,0,-8);lv_obj_t *txt=lv_label_create(btn);lv_label_set_text(txt,"Close");lv_obj_center(txt);lv_obj_add_event_cb(btn,close_menu,LV_EVENT_CLICKED,NULL);
    lv_obj_add_flag(menu,LV_OBJ_FLAG_HIDDEN);
    lv_timer_create(update,40,NULL);while(true){lv_timer_handler();sleep_ms(10);}
}
