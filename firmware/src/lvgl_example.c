#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "bsp_i2c.h"
#include "../lv_port/lv_port_disp.h"
#include "../lv_port/lv_port_indev.h"
#include "hardware/clocks.h"
#include "hardware/structs/clocks.h"
static lv_obj_t *needle,*readout,*status;
static lv_point_t points[2];
static float shown=9, elapsed=0;
static bool paused=false;
static lv_point_t polar(float v,float r){float a=(135+(v-9)*27)*0.01745329252f; return (lv_point_t){240+lroundf(r*cosf(a)),240+lroundf(r*sinf(a))};}
static lv_obj_t *label(const char *s,int x,int y,const lv_font_t *font){lv_obj_t *o=lv_label_create(lv_scr_act());lv_label_set_text(o,s);lv_obj_set_style_text_color(o,lv_color_white(),0);lv_obj_set_style_text_font(o,font,0);lv_obj_update_layout(o);lv_obj_set_pos(o,x-lv_obj_get_width(o)/2,y-lv_obj_get_height(o)/2);return o;}
static lv_obj_t *line(lv_point_t *p,int width, uint32_t color){lv_obj_t *o=lv_line_create(lv_scr_act());lv_line_set_points(o,p,2);lv_obj_set_style_line_width(o,width,0);lv_obj_set_style_line_color(o,lv_color_hex(color),0);lv_obj_set_pos(o,0,0);return o;}
static float demo(float t){t=fmodf(t,24);if(t<6)return 14.7f+.25f*sinf(t*4);if(t<9)return 14.7f-(t-6)*1.1f;if(t<15)return 11.4f+.2f*sinf(t*3);if(t<18)return 11.4f+(t-15)*2.4f;if(t<20)return 18.6f;return 18.6f-(t-20)*.975f;}
static void toggle(lv_event_t *e){(void)e;paused=!paused;lv_label_set_text(status,paused?"PAUSED - TAP":"DEMO - TAP");lv_obj_align(status,LV_ALIGN_BOTTOM_MID,0,-52);}
static void update(lv_timer_t *t){(void)t;if(paused)return;elapsed+=.04f;float target=elapsed<1?9+10*elapsed:elapsed<2?19-4.3f*(elapsed-1):demo(elapsed-2);shown+=(target-shown)*.25f;points[0]=(lv_point_t){240,240};points[1]=polar(shown,174);lv_line_set_points(needle,points,2);lv_obj_invalidate(needle);char b[16];snprintf(b,sizeof b,"%d.%d",(int)(shown*10+.5f)/10,(int)(shown*10+.5f)%10);lv_label_set_text(readout,b);lv_obj_align(readout,LV_ALIGN_CENTER,0,65);}
static bool tick(struct repeating_timer *t){(void)t;lv_tick_inc(10);return true;}
int main(void){static struct repeating_timer timer;stdio_init_all();sleep_ms(100);set_sys_clock_khz(240000,true);clock_configure(clk_peri,0,CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,240000000,240000000);bsp_i2c_init();lv_init();lv_port_disp_init();lv_port_indev_init();add_repeating_timer_ms(10,tick,NULL,&timer);lv_obj_t *scr=lv_scr_act();lv_obj_set_style_bg_color(scr,lv_color_hex(0x101216),0);lv_obj_clear_flag(scr,LV_OBJ_FLAG_SCROLLABLE);static lv_point_t ticks[51][2];for(int i=0;i<=50;i++){float v=9+i*.2f;ticks[i][0]=polar(v,215);ticks[i][1]=polar(v,i%5==0?194:207);line(ticks[i],i%5==0?3:1,0xffffff);if(i%5==0){char b[8];snprintf(b,sizeof b,"%d",9+i/5);lv_point_t p=polar(v,174);label(b,p.x,p.y,&lv_font_montserrat_20);}}label("WIDEBAND AFR",240,150,&lv_font_montserrat_20);points[0]=(lv_point_t){240,240};points[1]=polar(9,174);needle=line(points,5,0xff3838);readout=label("9.0",240,305,&lv_font_montserrat_20);status=label("DEMO - TAP",240,400,&lv_font_montserrat_16);lv_obj_align(status,LV_ALIGN_BOTTOM_MID,0,-52);lv_obj_add_flag(scr,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(scr,toggle,LV_EVENT_CLICKED,NULL);lv_timer_create(update,40,NULL);while(true){lv_timer_handler();sleep_ms(10);}}
