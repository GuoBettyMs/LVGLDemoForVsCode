/**
 * @file ui_clock.h
* @brief 
 */

#ifndef UI_CLOCK_H
#define UI_CLOCK_H
 
#ifdef __cplusplus
extern "C" {
#endif
 
#include "lvgl.h"

void ui_init(void);
lv_obj_t * ui_clock_screen(lv_obj_t *scr);
lv_obj_t * ui_chat_screen(lv_obj_t *scr);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /*UI_CLOCK_H*/