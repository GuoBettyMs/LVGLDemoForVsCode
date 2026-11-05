/**
 * @file    task_icons.h
 * @brief   A8 icon sprites used by task_panel.c
 */
#ifndef TASK_ICONS_H
#define TASK_ICONS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern const lv_image_dsc_t ic_back;   /* 23 x 23, tint white    */
extern const lv_image_dsc_t ic_batt;   /* 23 x 23, tint #595959  */
extern const lv_image_dsc_t ic_clip;   /* 23 x 23, tint #595959  */
extern const lv_image_dsc_t ic_gauge;  /* 23 x 23, tint #595959  */
extern const lv_image_dsc_t ic_tri;    /* 17 x 17, tint #000000  */

#ifdef __cplusplus
}
#endif
#endif /* TASK_ICONS_H */
