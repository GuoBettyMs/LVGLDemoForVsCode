/**
* @file    info_panel.h
* @brief   
*
*/



#ifndef INFO_PANEL_H
#define INFO_PANEL_H
 
#include "lvgl.h"

 
#ifdef __cplusplus
extern "C" {
#endif
 
#include "../../common.h"

typedef enum {
    INFO_TASK,
    INFO_TYPE_CHANNEL,
    INFO_PER_MAH,    
    INFO_VOL_CUR,       
    INFO_OHMS_TEMP,    
    INFO_MW_TIME, 
    INFO_ROW_COUNT
} info_row_type_t;   

typedef struct {
    lv_obj_t *info_icon;          // 图标
    lv_obj_t *info_label_name;    // 标签名称
    lv_obj_t *info_label_value;   // 标签值
} info_row_t;// 每一行的控件集合

extern info_row_t g_info_rows[LAYOUT_COUNT][INFO_ROW_COUNT];
extern lv_obj_t* g_info_chart;
extern lv_timer_t *info_chart_timer;


void manage_chart_timer(int battI);
void destroy_info_chart();
void update_battery_info_ui();
/**
* Build the whole screen.
* @param parent  object the UI is created in, pass lv_scr_act() for the
*                full screen, or any 320x240 container.
* @return        the root container (320 x 240).
*/
lv_obj_t *info_panel_create(lv_obj_t *parent);
 
 
#ifdef __cplusplus
}
#endif
 
#endif /* INFO_PANEL_H */