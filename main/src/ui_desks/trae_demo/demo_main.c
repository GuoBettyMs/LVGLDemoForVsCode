/**
* @file    demo_main.c
* @brief   
*
*/

#include "ui_charger.h"
#include "task_icons.h"
#include "task_panel.h"
#include "bar_page.h"
#include "demo_main.h"
// #include "../../common.h"
#include <stdio.h>

static lv_style_t bg_style; 

batt_com_cfg_t_1 com_panel_cfg_1 = {
    .layouts = {LAYOUT_VER, LAYOUT_HOR, LAYOUT_VER, LAYOUT_VER},
    .selected = 0,
    .current_batt_idx = 0
};
ui_data_t_1 g_ui_data_1 = {
    .slave_device_count = 4
};


void bg_style_init(void){
    static bool is_inited = false;
    if(is_inited) return;

    lv_style_init(&bg_style);
    lv_style_set_bg_color(&bg_style, COLOR_000000);
    lv_style_set_border_opa(&bg_style, LV_OPA_TRANSP);
    lv_style_set_border_width(&bg_style,0);
    lv_style_set_radius(&bg_style, 0);
    lv_style_set_pad_all(&bg_style, 0);
    lv_style_set_margin_all(&bg_style, 0);

    is_inited = true;
}

lv_style_t* get_bg_style_1(void)
{
    return &bg_style; // 返回样式地址给外部
}


/* ------------------------------------------------------------------------ */
/* Bar panel data                                                            */
/* ------------------------------------------------------------------------ */



static lv_obj_t *bar_panel;

    /* content of test.svg: channels 1 & 2 running, 3 failed, 4 idle */
static const ui_channel_cfg_t bar_panel_cfg[4] = {
    { "1", true,  73, 0xff6600, UI_BADGE_CHARGE,
    "1.5V Li", "1.2V/1.0A", "01:23:45", true,  0 },
    { "2", true, 100, 0x00b7e5, UI_BADGE_OK,
    "1.5V Li", "1.2V/1.0A", "01:23:45", true,  1 },
    { "3", false,  0, 0xff0000, UI_BADGE_ERROR,
    "- -",     "- -",       "- -",     false, 2 },
    { "4", false,  0, 0x00b7e5, UI_BADGE_IDLE,
    "- -",     "- -",       "- -",     false, 3 },
};

/* ------------------------------------------------------------------------ */
/* Task panel data                                                            */
/* ------------------------------------------------------------------------ */

static lv_obj_t *task_panel;
static void task_back_cb(void);

static const char *const opt_chemistry[] = {
    "Auto", "LiHv", "Li-ion", "LiFe", "NiZn",  "NiMh", "NiCd", "1.5V Li-ion"
};
static const char *const opt_task[] = {
    "Charge", "Discharge", "Cycle", "Refresh", "Storage", "Break-in"
};
static const char *const opt_current[] = {
    "0.1A", "0.2A", "0.5A", "1.0A", "1.2A", "1.5A", "2.0A", "2.5A"
};
static const char *const opt_condition[] = {
    "0.80V", "0.90V", "1.00V", "1.10V", "1.20V", "1.30V"
};
static const task_panel_cfg_t task_panel_cfg = {
    .title = "Task",
    .rows = {
        { "Chemistry", &ic_batt,  opt_chemistry, 8, 0 },
        { "Task",      &ic_clip,  opt_task,      6, 0 },
        { "Current",   &ic_gauge, opt_current,   8, 4 },
        { "Condition", &ic_gauge, opt_condition, 6, 1 },
        { "ChargeC", &ic_batt,  opt_current, 8, 1 },
        { "DischargeC",      &ic_clip,  opt_current,      6, 0 },
        { "Cycle",   &ic_gauge, opt_condition,   6, 4 },
        { "Start",     &ic_gauge, opt_condition, 0, 0 },
    },
    .on_back = task_back_cb,
};




static void task_back_cb(void){

    // if (task_panel)
    // {
    //     lv_obj_del(task_panel);
    //     task_panel = NULL;
    // }

    // bar_panel = ui_panel_create(lv_scr_act(), &bar_panel_cfg);
    // printf("task page back, task_panel=%p, bar_panel=%d\n", task_panel, bar_panel);

}

void trae_demo_create(void){

    bg_style_init();

    lv_obj_add_style(lv_scr_act(), get_bg_style_1(), LV_PART_MAIN);
    lv_obj_set_style_bg_color(lv_scr_act(), COLOR_000000, LV_PART_MAIN);

    // task_panel = task_panel_create(lv_scr_act(), &task_panel_cfg);

    bar_panel = ui_charger_create_1(NULL);

    
}
#ifdef LVGL_LIVE_PREVIEW
/* LVGL Live Preview 唯一识别的入口 
*扩展会自己生成一个包装 main.c（就是报错里那个 build/main.c），它负责：
初始化 LVGL
初始化 SDL 窗口
设置屏幕分辨率
调用 lvgl_live_preview_init()
启动主循环
*/
void lvgl_live_preview_init(void) {
    /* 直接在预览入口中调用你的 UI 创建函数 */
    trae_demo_create(); 
}
#endif
