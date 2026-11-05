/**
* @file    bar_page.c
* @brief   4-channel panel UI for LVGL, reproduced from test.svg
*
* All geometry below is expressed in millimetres exactly as measured in the
* SVG and converted to pixels through MM(). Increase UI_SCALE to scale the
* whole panel up (UI_SCALE = pixels per millimetre).
*/

#include "bar_page.h"
#include "demo_main.h"
#include "../../common.h"

//系统头文件放.c
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>   // arc4random 在 stdlib.h 中

/* ------------------------------------------------------------------------- */
/* scale + geometry (mm)                                                      */
/* ------------------------------------------------------------------------- */
#define UI_SCALE 4.0f
#define MM(v) ((lv_coord_t)((v) * UI_SCALE + 0.5f))
 
/* panel / cards */
#define PANEL_W      84.666664f
#define PANEL_H      63.500000f
#define PAD           0.793750f
#define CARD_W       19.579166f
#define CARD_PITCH   21.166664f
 
/* header pill */
#define HEADER_H      4.7624998f
#define HEADER_GAP    1.0583352f
 
/* body */
#define BODY_H       56.091667f
#define BODY_R        3.7041667f
 
/* progress bar (inset inside the header pill) */
#define TRACK_W      17.462500f
#define TRACK_H       2.6458333f
#define TRACK_INSET   1.058332f
 
/* status badge */
#define BADGE_D       7.937500f
#define BADGE_TOP    14.552083f   /* top edge, relative to body */
 
/* idle indicator bar (card 4) */
#define IDLE_BAR_W    4.762500f
#define IDLE_BAR_H    1.0583333f
 
/* channel number (top of the body) */
#define NUM_TOP       1.600000f   /* top edge, relative to body */
 
/* info text lines */
#define LINE1_TOP    29.300000f   /* top edge of the 1st line, rel. to body */
#define LINE_PITCH    5.291660f
 
/* gear button */
#define BTN_W        16.933332f
#define BTN_H         8.2020836f
#define BTN_R         2.3812499f
#define BTN_INSET     1.322832f
 
/* border stroke width (0.529167 mm in the SVG) */
#define STROKE_W      0.529167f
 
/* ------------------------------------------------------------------------- */
/* colours (hex values taken from test.svg)                                   */
/* ------------------------------------------------------------------------- */
#define C_BG          lv_color_hex(0x000000)  /* panel + card fill          */
#define C_BORDER_ON   lv_color_hex(0x999999)  /* active card border         */
#define C_BORDER_OFF  lv_color_hex(0x404040)  /* inactive card border       */
#define C_TRACK       lv_color_hex(0x0d0d0d)  /* progress track / idle bar  */
#define C_TEXT        lv_color_hex(0xffffff)  /* value text                 */
#define C_DIM         lv_color_hex(0x4d4d4d)  /* channel number / "--"      */
#define C_GEAR        lv_color_hex(0x999999)  /* gear icon                  */
 
/* ------------------------------------------------------------------------- */
/* fonts                                                                      */
/* ------------------------------------------------------------------------- */
#define FONT_NUMBER   &lv_font_montserrat_24
#define FONT_ICON     &lv_font_montserrat_20
#define FONT_TEXT     &lv_font_montserrat_14
 
void (*ui_settings_cb)(uint8_t channel) = NULL;
 
/* ------------------------------------------------------------------------- */
/* helpers                                                                    */
/* ------------------------------------------------------------------------- */
 
/** Plain, theme-free rounded box. */
static lv_obj_t *make_box(lv_obj_t *parent, lv_coord_t w, lv_coord_t h,
lv_coord_t radius, lv_color_t bg, lv_color_t border,
lv_coord_t border_w)
{
lv_obj_t *obj = lv_obj_create(parent);
lv_obj_remove_style_all(obj);
lv_obj_set_size(obj, w, h);
lv_obj_set_style_radius(obj, radius, 0);
lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
lv_obj_set_style_bg_color(obj, bg, 0);
lv_obj_set_style_border_color(obj, border, 0);
lv_obj_set_style_border_width(obj, border_w, 0);
lv_obj_set_style_pad_all(obj, 0, 0);
lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
return obj;
}
 
/** Centred single-line label, width equal to the card. */
static lv_obj_t *make_line(lv_obj_t *parent, const char *txt, const lv_font_t *font,
lv_color_t color, lv_coord_t y)
{
lv_obj_t *lbl = lv_label_create(parent);
lv_label_set_text(lbl, txt);
lv_obj_set_style_text_font(lbl, font, 0);
lv_obj_set_style_text_color(lbl, color, 0);
lv_obj_set_width(lbl, MM(CARD_W));
lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
lv_label_set_long_mode(lbl, LV_LABEL_LONG_CLIP);
lv_obj_set_pos(lbl, 0, y);
return lbl;
}
 
static void settings_event_cb(lv_event_t *e)
{
uint8_t channel = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
printf(" settings_event_cb \n");
if (ui_settings_cb) {
ui_settings_cb(channel);
printf("channel=%d \n", channel);
}
}
 
/** Status badge: coloured circle with a symbol, or a faint bar when idle. */
static lv_obj_t *make_badge(lv_obj_t *parent, const ui_channel_cfg_t *cfg)
{
const char *symbol = NULL;
lv_color_t  bg     = C_BG;
lv_color_t  fg     = C_TRACK;
 
switch (cfg->badge) {
case UI_BADGE_CHARGE:
bg = lv_color_hex(cfg->accent);
fg = lv_color_hex(0x1a1a1a);
symbol = LV_SYMBOL_CHARGE;
break;
case UI_BADGE_OK:
bg = lv_color_hex(cfg->accent);
fg = lv_color_hex(0x000000);
symbol = LV_SYMBOL_OK;
break;
case UI_BADGE_ERROR:
bg = lv_color_hex(0xff0000);
fg = lv_color_hex(0x0d0d0d);
symbol = LV_SYMBOL_CLOSE;
break;
case UI_BADGE_IDLE:
default:
break;
}
 
lv_obj_t *badge = make_box(parent, MM(BADGE_D), MM(BADGE_D), LV_RADIUS_CIRCLE,
bg, bg, 0);
 
if (symbol) {
lv_obj_t *ico = lv_label_create(badge);
lv_label_set_text(ico, symbol);
lv_obj_set_style_text_font(ico, FONT_ICON, 0);
lv_obj_set_style_text_color(ico, fg, 0);
lv_obj_center(ico);
} else {
/* idle: only a faint horizontal bar is visible on the black body */
lv_obj_t *bar = make_box(badge, MM(IDLE_BAR_W), MM(IDLE_BAR_H),
MM(IDLE_BAR_H / 2), C_TRACK, C_TRACK, 0);
lv_obj_center(bar);
}
return badge;
}
 
/* ------------------------------------------------------------------------- */
/* public API                                                                 */
/* ------------------------------------------------------------------------- */
 
lv_obj_t *ui_channel_create(lv_obj_t *parent, const ui_channel_cfg_t *cfg,
ui_channel_t *out)
{
lv_color_t accent = lv_color_hex(cfg->accent);
lv_color_t border = cfg->active ? C_BORDER_ON : C_BORDER_OFF;
 
lv_obj_t *card = make_box(parent, MM(CARD_W),
MM(HEADER_H + HEADER_GAP + BODY_H), 0,
C_BG, C_BG, 0);
lv_obj_set_style_bg_opa(card, LV_OPA_TRANSP, 0);
 
/* ---- header pill ---------------------------------------------------- */
lv_obj_t *header = make_box(card, MM(CARD_W), MM(HEADER_H),
MM(HEADER_H) / 2, C_BG, border, MM(STROKE_W));
 
/* ---- progress bar --------------------------------------------------- */
lv_obj_t *bar = NULL;
if (cfg->active) {
bar = lv_bar_create(header);
lv_obj_set_size(bar, MM(TRACK_W), MM(TRACK_H));
lv_obj_set_pos(bar, MM(TRACK_INSET), MM(TRACK_INSET));
lv_obj_set_style_radius(bar, MM(TRACK_H) / 2, LV_PART_MAIN);
lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
lv_obj_set_style_bg_color(bar, C_TRACK, LV_PART_MAIN);
lv_obj_set_style_border_width(bar, 0, LV_PART_MAIN);
lv_obj_set_style_pad_all(bar, 0, LV_PART_MAIN);
lv_obj_set_style_radius(bar, MM(TRACK_H) / 2, LV_PART_INDICATOR);
lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
lv_obj_set_style_bg_color(bar, accent, LV_PART_INDICATOR);
lv_obj_set_style_bg_grad_color(bar, accent, LV_PART_INDICATOR);
lv_obj_set_style_bg_grad_dir(bar, LV_GRAD_DIR_NONE, LV_PART_INDICATOR);
lv_bar_set_range(bar, 0, 100);
lv_bar_set_value(bar, cfg->progress, LV_ANIM_OFF);
}
 
/* ---- body ----------------------------------------------------------- */
lv_obj_t *body = make_box(card, MM(CARD_W), MM(BODY_H), MM(BODY_R),
C_BG, border, MM(STROKE_W));
lv_obj_set_pos(body, 0, MM(HEADER_H + HEADER_GAP));
 
lv_obj_t *number = make_line(body, cfg->number, FONT_NUMBER, C_DIM,
MM(NUM_TOP));
lv_obj_t *badge  = make_badge(body, cfg);
lv_obj_align(badge, LV_ALIGN_TOP_MID, 0, MM(BADGE_TOP));
 
lv_obj_t *l1 = make_line(body, cfg->line1, FONT_TEXT,
cfg->active ? C_TEXT : C_DIM, MM(LINE1_TOP));
lv_obj_t *l2 = make_line(body, cfg->line2, FONT_TEXT,
cfg->active ? C_TEXT : C_DIM,
MM(LINE1_TOP + LINE_PITCH));
lv_obj_t *l3 = make_line(body, cfg->line3, FONT_TEXT,
cfg->active ? C_TEXT : C_DIM,
MM(LINE1_TOP + LINE_PITCH * 2));
 
/* ---- gear button ---------------------------------------------------- */
lv_obj_t *btn = NULL;
if (cfg->settings) {
btn = make_box(body, MM(BTN_W), MM(BTN_H), MM(BTN_R),
C_TRACK, C_TRACK, 0);
lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -MM(BTN_INSET));
lv_obj_add_event_cb(btn, settings_event_cb, LV_EVENT_CLICKED,
(void *)(uintptr_t)cfg->index);
 
lv_obj_t *gear = lv_label_create(btn);
lv_label_set_text(gear, LV_SYMBOL_SETTINGS);
lv_obj_set_style_text_font(gear, FONT_ICON, 0);
lv_obj_set_style_text_color(gear, C_GEAR, 0);
lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_STATE_PRESSED);
lv_obj_set_style_bg_color(btn, lv_color_hex(0x1f1f1f), LV_STATE_PRESSED);
lv_obj_center(gear);
}
 
if (out) {
out->root         = card;
out->header       = header;
out->bar          = bar;
out->number       = number;
out->badge        = badge;
out->line1        = l1;
out->line2        = l2;
out->line3        = l3;
out->settings_btn = btn;
}
return card;
}
 
// lv_obj_t *ui_panel_create(lv_obj_t *parent)
// {
//     lv_obj_t *panel = make_box(parent, MM(PANEL_W), MM(PANEL_H), 0,
//     C_BG, C_BG, 0);
//     lv_obj_add_style(panel, get_bg_style_1(), LV_PART_MAIN);

//     /* content of test.svg: channels 1 & 2 running, 3 failed, 4 idle */
//     static const ui_channel_cfg_t demo[4] = {
//     { "1", true,  73, 0xff6600, UI_BADGE_CHARGE,
//     "1.5V Li", "1.2V/1.0A", "01:23:45", true,  0 },
//     { "2", true, 100, 0x00b7e5, UI_BADGE_OK,
//     "1.5V Li", "1.2V/1.0A", "01:23:45", true,  1 },
//     { "3", false,  0, 0xff0000, UI_BADGE_ERROR,
//     "- -",     "- -",       "- -",     false, 2 },
//     { "4", false,  0, 0x00b7e5, UI_BADGE_IDLE,
//     "- -",     "- -",       "- -",     false, 3 },
//     };
 
//     for (int i = 0; i < 4; i++) {
//         lv_obj_t *card = ui_channel_create(panel, &demo[i], NULL);
//         lv_obj_set_pos(card, MM(PAD + i * CARD_PITCH), MM(PAD));
//     }
//     return panel;
// }
 
lv_obj_t *ui_panel_create(lv_obj_t *parent, const ui_channel_cfg_t *cfg)
{
    lv_obj_t *panel = make_box(parent, MM(PANEL_W), MM(PANEL_H), 0,
    C_BG, C_BG, 0);
    lv_obj_add_style(panel, get_bg_style_1(), LV_PART_MAIN);

    // /* content of test.svg: channels 1 & 2 running, 3 failed, 4 idle */
    // static const ui_channel_cfg_t demo[4] = {
    // { "1", true,  73, 0xff6600, UI_BADGE_CHARGE,
    // "1.5V Li", "1.2V/1.0A", "01:23:45", true,  0 },
    // { "2", true, 100, 0x00b7e5, UI_BADGE_OK,
    // "1.5V Li", "1.2V/1.0A", "01:23:45", true,  1 },
    // { "3", false,  0, 0xff0000, UI_BADGE_ERROR,
    // "- -",     "- -",       "- -",     false, 2 },
    // { "4", false,  0, 0x00b7e5, UI_BADGE_IDLE,
    // "- -",     "- -",       "- -",     false, 3 },
    // };
 
    for (int i = 0; i < 4; i++) {
        lv_obj_t *card = ui_channel_create(panel, &cfg[i], NULL);
        lv_obj_set_pos(card, MM(PAD + i * CARD_PITCH), MM(PAD));
    }
    return panel;
}