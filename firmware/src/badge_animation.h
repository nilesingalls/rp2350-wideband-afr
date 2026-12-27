#ifndef DELSOL_BADGE_ANIMATION_H
#define DELSOL_BADGE_ANIMATION_H
#include "badge_frames.h"
#include "badge_decode.h"
#include "badge_timing.h"

/* LVGL 8. All calls must be made from the main/LVGL thread. */
typedef enum { BADGE_IDLE, BADGE_STARTUP, BADGE_PREVIEW, BADGE_SHUTDOWN, BADGE_OFF } badge_mode;
static badge_mode badge_state;
static lv_obj_t *badge_overlay,*badge_image;
static lv_img_dsc_t badge_sources[BADGE_FRAME_COUNT];
static unsigned badge_current_frame;
static lv_timer_t *badge_timer;
static uint32_t badge_started,badge_duration;
static float badge_phase;
static unsigned badge_start_seconds=BADGE_STARTUP_SECONDS;
static unsigned badge_shutdown_seconds=BADGE_SHUTDOWN_SECONDS;

/* Image decoder streams one scanline directly from flash; no full-size
 * framebuffer or heap allocation for a decoded badge frame is required. */
static int badge_source_index(const void *src){
    uintptr_t p=(uintptr_t)src,b=(uintptr_t)badge_sources;
    if(p<b||p-b>=sizeof badge_sources||(p-b)%sizeof badge_sources[0])return -1;
    return (int)((p-b)/sizeof badge_sources[0]);
}
static lv_res_t badge_decoder_info(lv_img_decoder_t *decoder,const void *src,lv_img_header_t *header){
    (void)decoder;
    if(badge_source_index(src)<0)return LV_RES_INV;
    *header=badge_sources[badge_source_index(src)].header;
    header->cf=LV_IMG_CF_TRUE_COLOR;
    return LV_RES_OK;
}
static lv_res_t badge_decoder_open(lv_img_decoder_t *decoder,lv_img_decoder_dsc_t *dsc){
    (void)decoder;
    if(badge_source_index(dsc->src)<0)return LV_RES_INV;
    dsc->header.cf=LV_IMG_CF_TRUE_COLOR;
    dsc->img_data=NULL;
    return LV_RES_OK;
}
static lv_res_t badge_decoder_line(lv_img_decoder_t *decoder,lv_img_decoder_dsc_t *dsc,
                                    lv_coord_t x,lv_coord_t y,lv_coord_t len,uint8_t *buf){
    (void)decoder;
    int i=badge_source_index(dsc->src);
    if(i<0||x<0||y<0||len<0||y>=BADGE_FRAME_H||x+len>BADGE_FRAME_W)return LV_RES_INV;
    uint8_t gray[BADGE_FRAME_W];
    if(!badge_decode_row(badge_pixels+badge_rows[i][y],badge_pixels+badge_rows[i][y+1],BADGE_FRAME_W,gray))return LV_RES_INV;
    for(int j=0;j<len;j++){
        uint8_t v=gray[x+j];lv_color_t color=lv_color_make(v,v,v);
        memcpy(buf+j*sizeof color,&color,sizeof color);
    }
    return LV_RES_OK;
}
static void badge_decoder_close(lv_img_decoder_t *decoder,lv_img_decoder_dsc_t *dsc){(void)decoder;(void)dsc;}
static void badge_init_decoder(void){
    for(unsigned i=0;i<BADGE_FRAME_COUNT;i++){
        badge_sources[i].header.cf=LV_IMG_CF_RAW;
        badge_sources[i].header.w=BADGE_FRAME_W;
        badge_sources[i].header.h=BADGE_FRAME_H;
        badge_sources[i].data_size=badge_rows[i][BADGE_FRAME_H]-badge_rows[i][0];
        badge_sources[i].data=badge_pixels+badge_rows[i][0];
    }
    lv_img_decoder_t *d=lv_img_decoder_create();
    lv_img_decoder_set_info_cb(d,badge_decoder_info);
    lv_img_decoder_set_open_cb(d,badge_decoder_open);
    lv_img_decoder_set_read_line_cb(d,badge_decoder_line);
    lv_img_decoder_set_close_cb(d,badge_decoder_close);
}
static void badge_show_frame(float phase){
    unsigned frame=badge_phase_frame(phase,BADGE_FRAME_COUNT);
    if(frame!=badge_current_frame){
        badge_current_frame=frame;
        lv_img_set_src(badge_image,&badge_sources[frame]);
    }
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
            badge_state=BADGE_OFF;lv_obj_add_flag(badge_image,LV_OBJ_FLAG_HIDDEN);lv_timer_pause(badge_timer);
        }else badge_hide();
        return;
    }
    badge_phase=badge_state==BADGE_STARTUP?badge_startup_phase(elapsed,badge_duration):badge_shutdown_phase(elapsed);
    badge_show_frame(badge_phase);
}
static void badge_init(lv_obj_t *scr){
    badge_overlay=lv_obj_create(scr);lv_obj_remove_style_all(badge_overlay);
    lv_obj_set_size(badge_overlay,480,480);lv_obj_set_pos(badge_overlay,0,0);
    lv_obj_set_style_bg_color(badge_overlay,lv_color_black(),0);
    lv_obj_set_style_bg_opa(badge_overlay,LV_OPA_COVER,0);
    lv_obj_add_flag(badge_overlay,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(badge_overlay,LV_OBJ_FLAG_SCROLLABLE);
    badge_init_decoder();
    badge_image=lv_img_create(badge_overlay);
    lv_obj_clear_flag(badge_image,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
    badge_current_frame=BADGE_FRAME_COUNT;
    badge_show_frame(0);
    lv_obj_center(badge_image);
    lv_obj_add_event_cb(badge_overlay,badge_preview_cancel,LV_EVENT_CLICKED,NULL);
    badge_timer=lv_timer_create(badge_step,50,NULL);lv_timer_pause(badge_timer);
}
static void badge_begin(badge_mode mode,unsigned seconds){
    badge_state=mode;badge_duration=seconds*1000u;badge_started=lv_tick_get();badge_phase=0;
    if(!seconds && mode!=BADGE_SHUTDOWN){badge_hide();return;}
    if(!seconds)badge_state=BADGE_OFF;
    lv_obj_move_foreground(badge_overlay);lv_obj_clear_flag(badge_overlay,LV_OBJ_FLAG_HIDDEN);
    badge_show_frame(0);
    if(badge_state==BADGE_OFF)lv_obj_add_flag(badge_image,LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(badge_image,LV_OBJ_FLAG_HIDDEN);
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
