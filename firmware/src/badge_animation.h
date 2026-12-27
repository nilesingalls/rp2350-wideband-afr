#ifndef DELSOL_BADGE_ANIMATION_H
#define DELSOL_BADGE_ANIMATION_H
#include "badge_geometry.h"
#include "badge_timing.h"

/* LVGL 8. All calls must be made from the main/LVGL thread. */
typedef enum { BADGE_IDLE, BADGE_STARTUP, BADGE_PREVIEW, BADGE_SHUTDOWN, BADGE_OFF } badge_mode;
static badge_mode badge_state;
static lv_obj_t *badge_overlay;
static lv_timer_t *badge_timer;
static uint32_t badge_started,badge_duration;
static float badge_phase;
static unsigned badge_start_seconds=BADGE_STARTUP_SECONDS;
static unsigned badge_shutdown_seconds=BADGE_SHUTDOWN_SECONDS;

static void badge_draw_polygon(void *ctx,const badge_pt *points,unsigned count,uint32_t top,uint32_t bottom){
    lv_point_t p[4];
    for(unsigned i=0;i<count;i++){p[i].x=(lv_coord_t)lroundf(points[i].x);p[i].y=(lv_coord_t)lroundf(points[i].y);}
    lv_draw_rect_dsc_t d;lv_draw_rect_dsc_init(&d);d.bg_opa=LV_OPA_COVER;
    d.bg_color=lv_color_hex(top);d.bg_grad.dir=LV_GRAD_DIR_VER;
    d.bg_grad.stops[0].color=lv_color_hex(top);d.bg_grad.stops[0].frac=0;
    d.bg_grad.stops[1].color=lv_color_hex(bottom);d.bg_grad.stops[1].frac=255;
    d.bg_grad.stops_count=2;
    lv_draw_polygon(ctx,&d,p,count);
}
static void badge_draw_event(lv_event_t *e){
    if(badge_state!=BADGE_OFF)badge_render(lv_event_get_draw_ctx(e),badge_draw_polygon,badge_phase);
}
static bool badge_active(void){return badge_state!=BADGE_IDLE;}
static void badge_hide(void){
    badge_state=BADGE_IDLE;
    lv_obj_add_flag(badge_overlay,LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(badge_timer);
}
static void badge_preview_cancel(lv_event_t *e){
    (void)e;if(badge_state==BADGE_PREVIEW)badge_hide();
}
static void badge_step(lv_timer_t *t){
    (void)t;
    uint32_t elapsed=lv_tick_elaps(badge_started);
    if(elapsed>=badge_duration){
        if(badge_state==BADGE_SHUTDOWN){
            badge_state=BADGE_OFF;lv_obj_invalidate(badge_overlay);lv_timer_pause(badge_timer);
        }else badge_hide();
        return;
    }
    badge_phase=badge_state==BADGE_STARTUP?badge_startup_phase(elapsed,badge_duration):badge_shutdown_phase(elapsed);
    lv_obj_invalidate(badge_overlay);
}
static void badge_init(lv_obj_t *scr){
    badge_overlay=lv_obj_create(scr);lv_obj_remove_style_all(badge_overlay);
    lv_obj_set_size(badge_overlay,480,480);lv_obj_set_pos(badge_overlay,0,0);
    lv_obj_set_style_bg_color(badge_overlay,lv_color_black(),0);
    lv_obj_set_style_bg_opa(badge_overlay,LV_OPA_COVER,0);
    lv_obj_add_flag(badge_overlay,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(badge_overlay,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(badge_overlay,badge_draw_event,LV_EVENT_DRAW_MAIN_END,NULL);
    lv_obj_add_event_cb(badge_overlay,badge_preview_cancel,LV_EVENT_CLICKED,NULL);
    badge_timer=lv_timer_create(badge_step,50,NULL);lv_timer_pause(badge_timer);
}
static void badge_begin(badge_mode mode,unsigned seconds){
    badge_state=mode;badge_duration=seconds*1000u;badge_started=lv_tick_get();badge_phase=0;
    if(!seconds && mode!=BADGE_SHUTDOWN){badge_hide();return;}
    if(!seconds)badge_state=BADGE_OFF;
    lv_obj_move_foreground(badge_overlay);lv_obj_clear_flag(badge_overlay,LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(badge_overlay);
    if(seconds){lv_timer_reset(badge_timer);lv_timer_resume(badge_timer);}
    else lv_timer_pause(badge_timer);
}
static void badge_startup(void){badge_begin(BADGE_STARTUP,badge_start_seconds);}
static void badge_preview_shutdown(void){badge_begin(BADGE_PREVIEW,badge_shutdown_seconds);}
/* Hook for a future debounced, electrically protected ignition input.
 * Black after completion; a power manager may cut retained power at BADGE_OFF. */
static inline void badge_start_shutdown(void){badge_begin(BADGE_SHUTDOWN,badge_shutdown_seconds);}
static inline bool badge_shutdown_complete(void){return badge_state==BADGE_OFF;}
static inline void badge_cancel_shutdown(void){badge_hide();}

static void badge_value_changed(lv_event_t *e){
    lv_obj_t *slider=lv_event_get_target(e);
    bool startup=lv_slider_get_max_value(slider)==15;
    unsigned value=(unsigned)lv_slider_get_value(slider);
    if(startup)badge_start_seconds=value;else badge_shutdown_seconds=value;
    lv_label_set_text_fmt(lv_event_get_user_data(e),"%s: %u s",startup?"Startup":"Shutdown",value);
}
static void badge_timing_controls(lv_obj_t *parent,int y){
    for(unsigned i=0;i<2;i++){
        lv_obj_t *l=lv_label_create(parent);
        lv_obj_set_style_text_font(l,&lv_font_montserrat_16,0);
        lv_obj_set_style_text_color(l,lv_color_white(),0);
        lv_label_set_text_fmt(l,"%s: %u s",i?"Shutdown":"Startup",i?badge_shutdown_seconds:badge_start_seconds);
        lv_obj_align(l,LV_ALIGN_TOP_MID,0,y+60*i);
        lv_obj_t *slider=lv_slider_create(parent);lv_obj_set_width(slider,220);
        lv_obj_align(slider,LV_ALIGN_TOP_MID,0,y+24+60*i);
        lv_slider_set_range(slider,0,i?120:15);
        lv_slider_set_value(slider,i?badge_shutdown_seconds:badge_start_seconds,LV_ANIM_OFF);
        lv_obj_add_event_cb(slider,badge_value_changed,LV_EVENT_VALUE_CHANGED,l);
    }
}
#endif
