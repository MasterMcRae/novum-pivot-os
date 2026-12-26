#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Screen content builder: fills the content area of the shell. */
typedef void (*np_screen_fn)(lv_obj_t *content);

void ui_init(void);
void ui_home(void);
void np_nav_push(const char *title, np_screen_fn fn);
void np_nav_pop(void);
int  np_nav_depth(void);
void launcher_show_page(int page);

/* Re-run the current screen after a palette change. */
void ui_rebuild(void);
/* Re-run the screen on top of the stack (or the launcher). */
void ui_refresh(void);
/* Number of failed assertions, 0 == everything green. */
int  np_selftest(void);

/* app builders */
void app_notes(lv_obj_t *c);
void app_calc(lv_obj_t *c);
void app_todo(lv_obj_t *c);
void app_calendar(lv_obj_t *c);
void app_settings(lv_obj_t *c);
void app_weather(lv_obj_t *c);
void app_clock(lv_obj_t *c);
void app_timer(lv_obj_t *c);
void app_files(lv_obj_t *c);
void app_music(lv_obj_t *c);
void app_store(lv_obj_t *c);
void app_ai(lv_obj_t *c);
void app_about(lv_obj_t *c);
void app_stopwatch(lv_obj_t *c);
void app_conv(lv_obj_t *c);
void app_pomo(lv_obj_t *c);
void app_snake(lv_obj_t *c);
void app_reader(lv_obj_t *c);
void app_sketch(lv_obj_t *c);
void app_store_detail(lv_obj_t *c);
void app_store_detail_for(const char *id);
void app_script_open(const char *id);
void app_script_close_current(void);
void apps_release_labels(void);    /* drop app-held label pointers before a screen is destroyed */
void np_pm_format(char *out, size_t n, int sec);
void np_sw_format(char *out, size_t n, uint32_t ms);

#ifdef __cplusplus
}
#endif
