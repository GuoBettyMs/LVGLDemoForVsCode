/**
* @file    task_panel.h
* @brief   
*
*/



#ifndef TASK_PANEL_H
#define TASK_PANEL_H
 
#include "lvgl.h"

 
#ifdef __cplusplus
extern "C" {
#endif
 
#define MAX_SETTING_ROW_COUNT   9 //含标题 "Task","启动"键

typedef enum {
    SET_CHEMISTRY = 1,
    SET_TASK,    
    SET_CURRENT,       
    SET_CONDITION,    
    SET_CHG_CURRENT, 
    SET_DISCHG_CURRENT,
    SET_CYC,
    SET_START,
    SET_COUNT
} task_settingrow_type_t;   //任务设置行的每一项类型


typedef struct {
    lv_obj_t* row_cont;
    lv_obj_t* title_img;
    lv_obj_t* title_label;
    lv_obj_t* value_label;
    lv_obj_t* value_img;
    lv_obj_t* line;
} setting_row_widgets_t;    //任务设置页面的每一行的控件指针

extern task_settingrow_type_t current_selected_taskrow_idx;
extern setting_row_widgets_t setting_mainlist[MAX_SETTING_ROW_COUNT];
/**
* Build the whole screen.
* @param parent  object the UI is created in, pass lv_scr_act() for the
*                full screen, or any 320x240 container.
* @return        the root container (320 x 240).
*/
lv_obj_t *task_panel_create(lv_obj_t *parent);
 
 
#ifdef __cplusplus
}
#endif
 
#endif /* TASK_PANEL_H */