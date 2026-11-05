/*
* ui_charger.h - LVGL screen for the 4-slot battery charger UI
*                (reproduced from the supplied 320 x 240 SVG mock-up).
*
* The mock-up is an A4 Inkscape document whose screen area measures
* 84.667 x 63.5 mm; at 96 dpi that is exactly 320 x 240 px, so every
* coordinate in ui_charger.c is taken 1:1 from the SVG (in pixels).
*
* Layout
*   ---------------------------------------------------------------
*   | [bar][bar][bar][bar]                          <- slot status bars
*   | [slot1][slot2][slot3][slot4]                  <- 4 charger bays
*   |         (ring + icon + 3 text rows + gear#)
*   | [wifi][lock] [  legend/battery panel  ][menu] <- bottom toolbar
*   ---------------------------------------------------------------
*
* Requires LVGL v8.2 / v8.3 or v9.x, a colour display of at least
* 320x240 and the built-in Montserrat fonts (montserrat_12/16/20, which
* also carry the LV_SYMBOL_* glyphs).
*/
 
#ifndef UI_CHARGER_H
#define UI_CHARGER_H
 
#include "lvgl.h"
// #include "../../ui_desks/custom_types.h"
#include "../../common.h"
 
#ifdef __cplusplus
extern "C" {
#endif
 


typedef struct {
    lv_obj_t* cont;                     // 电池整体对象
    lv_obj_t* batt_terminal;            // 电池头
    lv_obj_t* batt_body;                // 电池身体
    lv_obj_t* arc;                      // 进度条控件
    lv_obj_t* workstatus_img;           // 工作状态图像
    lv_obj_t* type_label;               // 类型标签
    lv_obj_t* volcur_label;             // 电压电流标签
    lv_obj_t* time_label;               // 时间标签
    lv_obj_t* setting_img;              // 任务设置图标
} batt_ctx_t;       

void update_batts_color(int com_i, int ui_batt_idx);
void build_batt_in_toolbar(int com_i);
void build_batt_panel(layout_type_t g_current_layout);
void build_signal_indicator_bg();
void update_batt_com_panel_layout();
void update_signal_indicator(int icon_i, bool is_checked);
void update_battery_ui(bool refresh);

/**
* Build the whole screen.
* @param parent  object the UI is created in, pass lv_scr_act() for the
*                full screen, or any 320x240 container.
* @return        the root container (320 x 240).
*/
lv_obj_t *ui_charger_create(lv_obj_t *parent);
 
 
#ifdef __cplusplus
}
#endif
 
#endif /* UI_CHARGER_H */