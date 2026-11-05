/**
* @file    bar_page.h
* @brief   4-channel panel UI (LVGL) reproduced from test.svg
*
* Layout of one channel card, top to bottom:
*   [ header pill : progress bar ]
*   [ body : number / status badge / 3 info lines / optional gear button ]
*
* Two visual states are used, exactly like the SVG:
*   active   -> light grey border (#999999) + progress bar visible
*   inactive -> dark grey border (#404040) + empty header, no gear button
*/
#ifndef BAR_PAGE_H
#define BAR_PAGE_H
 
#ifdef __cplusplus
extern "C" {
#endif
 
#include "lvgl.h"


 
/** Status badge drawn inside the card body. */
typedef enum {
UI_BADGE_CHARGE = 0, /* accent circle + lightning bolt (charging) */
UI_BADGE_OK,         /* accent circle + check mark      (done)     */
UI_BADGE_ERROR,      /* red circle + cross              (failed)   */
UI_BADGE_IDLE        /* faint horizontal bar            (idle)     */
} ui_badge_t;
 
/** Everything needed to build one channel card. */
typedef struct {
const char *number;   /* "1" .. "4"                       */
bool        active;   /* border colour + progress bar     */
int         progress; /* 0..100 (only used when active)   */
uint32_t    accent;   /* 0xFF6600 / 0x00B7E5 ...          */
ui_badge_t  badge;
const char *line1;    /* "1.5V Li"                        */
const char *line2;    /* "1.2V/1.0A"                      */
const char *line3;    /* "01:23:45"                       */
bool        settings; /* show the bottom gear button      */
uint8_t     index;    /* handed back through ui_settings_cb */
} ui_channel_cfg_t;
 
/** Widget handles of one card, so values can be refreshed later. */
typedef struct {
lv_obj_t *root;
lv_obj_t *header;
lv_obj_t *bar;
lv_obj_t *number;
lv_obj_t *badge;
lv_obj_t *line1;
lv_obj_t *line2;
lv_obj_t *line3;
lv_obj_t *settings_btn;
} ui_channel_t;
 
/** Set this from the application to receive gear-button presses. */
extern void (*ui_settings_cb)(uint8_t channel);
 
/** Build one channel card as a child of `parent`. `out` may be NULL. */
lv_obj_t *ui_channel_create(lv_obj_t *parent, const ui_channel_cfg_t *cfg,
ui_channel_t *out);
 
/** Build the whole 4-channel panel (identical to test.svg) on `parent`. */
// lv_obj_t *ui_panel_create(lv_obj_t *parent);
lv_obj_t *ui_panel_create(lv_obj_t *parent, const ui_channel_cfg_t *cfg);
 
#ifdef __cplusplus
}
#endif
#endif /* BAR_PAGE_H */