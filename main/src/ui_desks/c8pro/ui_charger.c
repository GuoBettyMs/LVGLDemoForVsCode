/*
* ui_charger.c - see ui_charger.h
* All coordinates below are pixels of the 320 x 240 target screen and were
* measured directly from the supplied SVG mock-up.
*/


#include "../../assets/font/font_defines.h"
#include "assets/img/image_defines.h"
#include "ui_charger.h"
#include "page_main_v3.h"
#include <stdio.h>
#include <ctype.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include "../n8evo/User_gpio.h"

/* ------------------------------------------------------------------ */
/* runtime handles                                                    */
/* ------------------------------------------------------------------ */


#define SCREEN_PAD              2
#define BATT_PANEL_H            186
#define BATT_PANEL_PAD          4
#define BOTTOM_PANEL_H          50
#define BOTTOM_PANEL_BORDER_W   2
#define BATT_TERMINAL_W         40
#define BATT_TERMINAL_H         10
#define BATT_BODY_W             76
#define BATT_BODY_H             168
#define BATT_BODY_BORDER_W      1
#define ARC_CONT_H              40
#define ARC_CONT_Y              10
#define ARC_W                   2
#define BATT_COM_BG_W           263
#define BATT_COM_BG_H           46
#define MENU_BTN_W              49

#define C_BOTTOM_PANEL          COLOR_CCCCCC
#define C_BATT_INIT             COLOR_404040
#define C_BATT_STANBY           COLOR_808080
 

typedef struct {
    lv_obj_t* cont;                     // 整体对象
    lv_obj_t* light;                    // 电池仓指示灯
    lv_obj_t* batts[LAYOUT_COUNT][4];   // 0-3: 纵向电池，0-1：横向电池
} batt_com_ctx_t;                       //电池仓

static const char* battery_value_default[] = {"Auto", "LiHv", "Lilon", "Life", "NiZn", "NiMH", "1.5V Li"};
static const lv_img_dsc_t* img_settings[LAYOUT_COUNT][4] = {
    {&img_setting_1, &img_setting_2, &img_setting_3, &img_setting_4},
    {&img_setting_a, &img_setting_b}
};

static lv_obj_t *s_root = NULL;
static lv_obj_t *batt_panel_bg = NULL;                      //大电池整体对象
static lv_obj_t *batt_com_panel = NULL;                     //电池仓整体对象
static lv_obj_t *small_batt_bg = NULL;                      //电池仓内小电池整体对象
static lv_obj_t *signal_indicator_bg = NULL;                //信号连接标识
static batt_com_ctx_t batt_coms[4] = {NULL};                //电池仓数组
static batt_ctx_t bar_conts[LAYOUT_COUNT][4] = {NULL};      // 全局二维数组：第一维是布局类型，第二维是电池索引 0-3: 纵向电池，0-1：横向电池


void update_batt_color_by_task(int ui_batt_idx);
void update_batt_arc_val(int ui_batt_idx);



/**
 * @brief 设置电池容器边框颜色
 * @param new_task_val 当前工作状态
 */
lv_color_t get_batt_border_color(int32_t new_task_val){
    switch (new_task_val) {
        case ttCharge: return COLOR_FFC299; // 充电中
        case ttDischarge: return COLOR_F9F9C2; // 放电
        case ttStorage: return COLOR_9999FF; // 存储
        case ttCycle: return COLOR_80E5FF;// 循环
        case ttAnalysis: return COLOR_FFC299; // 分析
        case ttActivate: return COLOR_87DECC; // 激活 
        case ttDestroy: return COLOR_FF9999; // 损坏
        default: return C_BOTTOM_PANEL; // 待机
    }
}


// /**
//  * @brief 设置电池头部背景色
//  * @param value 当前工作状态
//  */
// lv_color_t get_batt_terminal_color(int32_t value){
//     switch (value) {
//         case ttCharge: return COLOR_FFC299; // 充电中
//         // case ttDischarge: return COLOR_FF5599; // 放电
//         // case ttStorage: return COLOR_5555FF; // 存储
//         case ttCycle: return COLOR_80E5FF;// 循环
//         // case ttAnalysis: return COLOR_9955FF; // 分析
//         // case ttActivate: return COLOR_37C8AB; // 激活
//         // case ttDestroy: return COLOR_FF5555; // 损坏
//         default: return COLOR_CCCCCC; // 待机或未知状态
//     }
// }

/**
 * @brief 设置电池容器背景色
 * @param value 当前工作状态
 */
lv_color_t get_batt_bg_color(int32_t value){
    switch (value) {
        case ttCharge: return COLOR_4D1E00; // 充电中
        case ttDischarge: return COLOR_FFCCE0; // 放电 
        case ttStorage: return COLOR_CCCCFF; // 存储 
        case ttCycle: return COLOR_003D4D;// 循环 
        case ttAnalysis: return COLOR_E0CCFF; // 分析 
        case ttActivate: return COLOR_D7F4EE; // 激活  
        case ttDestroy: return COLOR_FFCCCC; // 损坏
        default: return COLOR_262626; // 待机或未知状态
    }
}


 const lv_image_dsc_t* get_barbatt_workstatus_img(int32_t value){
    switch (value) {
        case ttCharge: return &img_small_charge;
        case ttDischarge: return &img_small_discharge;
        case ttStorage: return &img_small_storage; 
        case ttCycle: return &img_small_cycle;
        case ttAnalysis: return &img_small_analyse; 
        case ttActivate: return &img_small_activate; 
        case ttDestroy: return &img_small_destroy;
        default: return &img_small_none; 
    }
}

/* ------------------------------------------------------------------------- */
/* helpers                                                                    */
/* ------------------------------------------------------------------------- */

// 时间换算
static inline void format_time(char* buf, uint32_t run_time) {
    const uint8_t hours = run_time / 3600;
    const uint8_t mins = (run_time / 60) % 60;
    const uint8_t secs = run_time % 60;
    // lv_snprintf(buf, 32, "%02d:%02d:%02d", hours, mins, secs);
    lv_snprintf(buf, 32, "%02d:%02d", mins, secs);
}

/* ------------------------------------------------------------------ */
/* toolbar                                                            */
/* ------------------------------------------------------------------ */

static void update_comp_item_bg_color(int current_idx)
{
    lv_obj_t *old_comp_item = lv_obj_get_child(batt_com_panel, com_panel_cfg.selected);
    lv_obj_t *current_comp_item = lv_obj_get_child(batt_com_panel, current_idx);

    lv_obj_set_style_bg_color(old_comp_item, COLOR_4C4C4C, 0);
    lv_obj_set_style_bg_color(current_comp_item, COLOR_F2F2F2, 0); //COLOR_999999

    // light
    // lv_obj_set_style_bg_color(lv_obj_get_child(old_comp_item, 0), COLOR_000000, 0);
    // lv_obj_set_style_bg_color(lv_obj_get_child(current_comp_item, 0), COLOR_FFFFFF, 0);
}

/**
 * @brief 更新第 com_i 个 电池仓内部的第 ui_batt_idx 个电池状态
 * @param com_i 电池仓索引
 * @param ui_batt_idx 进度条索引, 0-3: 纵向电池，0-1：横向电池
 */
void update_batts_color(int com_i, int ui_batt_idx)
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_i];
    int batt_idx = GET_BATT_INDEX(com_i, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    
    // printf("com_i=%d  ui_batt_idx=%d g_current_layout=%d batt_idx=%d\n", com_i, ui_batt_idx, g_current_layout, batt_idx);

    batt_data_t* data = &g_batt_data[batt_idx];
    int new_task_val = data->work_status;
    lv_obj_t *b = batt_coms[com_i].batts[g_current_layout][ui_batt_idx];
    if (b)
    {
        lv_obj_set_style_bg_color(b, data->BatteryLoad == 0 ? C_BATT_INIT : get_batt_border_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    }

}

void build_batt_in_toolbar(int com_i)
{
     layout_type_t g_current_layout = com_panel_cfg.layouts[com_i];

    lv_obj_set_grid_dsc_array(small_batt_bg, 
        get_batt_comp_col_dsc(g_current_layout == LAYOUT_VER ? 4 : 1), 
        get_batt_comp_col_dsc(g_current_layout == LAYOUT_VER ? 1 : 2));
    lv_obj_set_style_pad_column(small_batt_bg, g_current_layout == LAYOUT_VER ? 2 : 0, 0);
    lv_obj_set_style_pad_row(small_batt_bg, g_current_layout == LAYOUT_VER ? 0 : 2, 0);

    //清空子对象
    lv_obj_clean(small_batt_bg);

    int bar_cnt = g_current_layout == LAYOUT_VER ? 4 : 2;
    for (int ui_batt_i = 0; ui_batt_i < bar_cnt; ui_batt_i++) 
    {
        lv_obj_t *b = lv_obj_create(small_batt_bg);
        lv_obj_add_style(b, get_bg_style(), 0);
        lv_obj_set_style_bg_color(b, C_BATT_INIT, 0);
        lv_obj_set_grid_cell(b, 
                LV_GRID_ALIGN_STRETCH, g_current_layout == LAYOUT_VER ? ui_batt_i : 0, 1, 
                LV_GRID_ALIGN_STRETCH, g_current_layout == LAYOUT_VER ? 0 : ui_batt_i, 1);
        lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);

        batt_coms[com_i].batts[g_current_layout][ui_batt_i] = b;

        update_batts_color(com_i, ui_batt_i);

    }


}


static void switch_batt_layout_cb(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx == com_panel_cfg.selected) return;

    //更新电池仓边框色
    update_comp_item_bg_color(idx);

    com_panel_cfg.selected = idx;

    //更新电池布局
    build_batt_panel(com_panel_cfg.layouts[idx]);

}


static int32_t  get_comp_panel_total_w(uint8_t slave_device_count)
{
    //每个电池仓固定宽度 61
    return 61*slave_device_count + BATT_PANEL_PAD*(slave_device_count-1) + 60;
}


void update_batt_com_panel_layout()
{
    lv_obj_set_size(lv_obj_get_parent(batt_com_panel), get_comp_panel_total_w(g_ui_data.slave_device_count), BOTTOM_PANEL_H);

    lv_obj_set_size(batt_com_panel, get_comp_panel_total_w(g_ui_data.slave_device_count)-MENU_BTN_W-BATT_PANEL_PAD, BATT_COM_BG_H);
    lv_obj_set_grid_dsc_array(batt_com_panel, get_batt_comp_col_dsc(g_ui_data.slave_device_count), get_batt_comp_col_dsc(1));

    lv_obj_clean(batt_com_panel);

    for(int com_i=0; com_i<g_ui_data.slave_device_count; com_i++)
    {
        batt_coms[com_i].cont = lv_obj_create(batt_com_panel);
        lv_obj_set_height(batt_coms[com_i].cont, lv_pct(100));
        lv_obj_add_style(batt_coms[com_i].cont, get_bg_style(), 0);
        // lv_obj_set_style_bg_color(item.cont, com_panel_cfg.selected == com_i ? COLOR_999999 : COLOR_4C4C4C, 0);
        lv_obj_set_style_bg_color(batt_coms[com_i].cont, com_panel_cfg.selected == com_i ? COLOR_F2F2F2 : COLOR_4C4C4C, 0);
        lv_obj_set_grid_cell(batt_coms[com_i].cont, 
                LV_GRID_ALIGN_STRETCH, com_i, 1, 
                LV_GRID_ALIGN_STRETCH, 0, 1);
        lv_obj_add_flag(batt_coms[com_i].cont, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(batt_coms[com_i].cont, switch_batt_layout_cb, LV_EVENT_CLICKED, (void*)(intptr_t)com_i);


        batt_coms[com_i].light = lv_obj_create(batt_coms[com_i].cont);
        lv_obj_set_size(batt_coms[com_i].light, 2, 10);
        lv_obj_add_style(batt_coms[com_i].light, get_bg_style(), 0);
        // lv_obj_set_style_bg_color(item.light,  com_panel_cfg.selected == com_i ? COLOR_FFFFFF : COLOR_000000, 0);
        lv_obj_set_style_bg_color(batt_coms[com_i].light, COLOR_000000, 0);
        lv_obj_set_style_radius(batt_coms[com_i].light, 5, 0);
        lv_obj_align(batt_coms[com_i].light, LV_ALIGN_LEFT_MID, 3, 0);
        lv_obj_remove_flag(batt_coms[com_i].light, LV_OBJ_FLAG_CLICKABLE);


        small_batt_bg = lv_obj_create(batt_coms[com_i].cont);
        lv_obj_set_size(small_batt_bg, 50, 32);
        lv_obj_add_style(small_batt_bg, get_bg_style(), 0);
        lv_obj_set_style_bg_color(small_batt_bg, COLOR_000000, 0);
        lv_obj_align(small_batt_bg, LV_ALIGN_RIGHT_MID, -3, 0);
        lv_obj_set_style_pad_all(small_batt_bg, 2, 0);
        lv_obj_remove_flag(small_batt_bg, LV_OBJ_FLAG_CLICKABLE);


        build_batt_in_toolbar(com_i);
    
    }
}


static void menu_btn_click_cb(lv_event_t *e)
{
    build_menu_tab_cb();
}

static void build_toolbar(lv_obj_t *parent )
{
    lv_obj_t *menu_btn = lv_btn_create(parent);
    lv_obj_set_size(menu_btn, MENU_BTN_W, BATT_COM_BG_H);
    lv_obj_add_style(menu_btn, get_bg_style(), 0);
    lv_obj_set_style_bg_color(menu_btn, COLOR_F2F2F2, 0); 
    lv_obj_set_style_bg_color(menu_btn, C_BOTTOM_PANEL, LV_STATE_PRESSED);
    lv_obj_align(menu_btn, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_event_cb(menu_btn, menu_btn_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *menu_img = lv_image_create(menu_btn);
    lv_image_set_src(menu_img, &img_system_menu);
    lv_obj_set_style_image_recolor_opa(menu_img, LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(menu_img, COLOR_000000, 0);
    lv_obj_center(menu_img);
    

    batt_com_panel = lv_obj_create(parent);
    lv_obj_add_style(batt_com_panel, get_bg_style(), 0);
    lv_obj_set_style_bg_color(batt_com_panel, COLOR_000000, 0);
    lv_obj_align(batt_com_panel, LV_ALIGN_LEFT_MID, 2, 0);
    lv_obj_set_style_pad_all(batt_com_panel, 3, 0);
    lv_obj_set_style_pad_column(batt_com_panel, BATT_PANEL_PAD, 0);

    update_batt_com_panel_layout();

}


/* ------------------------------------------------------------------ */
/* bay                                                                */
/* ------------------------------------------------------------------ */



/**
 * @brief 更新进度条状态图像
 * @param g_current_layout 页面布局
 * @param ui_batt_idx 电池索引，0-3: 纵向电池，0-1：横向电池
 */
void update_bar_batt_img(int ui_batt_idx)
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && ui_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && ui_batt_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_data_t* data = &g_batt_data[batt_idx];
    int newvalue = data->TaskState == tsStandby ? -1 : data->work_status;

    batt_ctx_t b = bar_conts[g_current_layout][ui_batt_idx]; 
    if (b.workstatus_img) 
    {
        lv_obj_set_style_image_recolor(b.workstatus_img, data->BatteryLoad == 0 ? COLOR_000000: COLOR_FFFFFF, 0);
        lv_image_set_src(b.workstatus_img, data->BatteryLoad == 0 ? &img_small_none : get_barbatt_workstatus_img(newvalue));
        // if (data->value_percent >= 100)
        //     lv_image_set_src(b.workstatus_img, &img_bar_done);
        // else    
        //     lv_image_set_src(b.workstatus_img, data->BatteryLoad == 0 ? &img_bar_none : get_barbatt_workstatus_img(newvalue));
    }
}


/**
 * @brief 更新工作状态颜色
 * @param g_current_layout 页面布局
 * @param ui_batt_idx 电池索引，0-3: 纵向电池，0-1：横向电池
 */
void update_batt_color_by_task(int ui_batt_idx)
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && ui_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && ui_batt_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_ctx_t item = bar_conts[g_current_layout][ui_batt_idx];
    batt_data_t* data = &g_batt_data[batt_idx];
    int new_task_val = data->work_status;

    // printf("batt_idx=%d, ui_batt_idx=%d, data->BatteryLoad=%d, data->TaskState=%d, new_task_val=%d\n", 
    //     batt_idx, ui_batt_idx, data->BatteryLoad, data->TaskState, new_task_val);

    
    if (data->BatteryLoad == 1)
    {
        lv_obj_clear_flag(item.arc, LV_OBJ_FLAG_HIDDEN);
    }else{
        lv_obj_add_flag(item.arc, LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_set_style_border_color(item.batt_body, data->BatteryLoad == 0 ? C_BATT_INIT : get_batt_border_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    lv_obj_set_style_bg_color(item.batt_terminal, data->BatteryLoad == 0 ? C_BATT_INIT : get_batt_border_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    lv_obj_set_style_bg_color(item.batt_body, data->BatteryLoad == 0 ? COLOR_262626 : get_batt_bg_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    lv_obj_set_style_arc_color(item.arc, data->BatteryLoad == 0 ? C_BATT_STANBY : get_batt_task_color(data->TaskState == tsStandby ? -1 : new_task_val), LV_PART_INDICATOR); 


    // layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    // if ((g_current_layout == LAYOUT_VER && ui_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && ui_batt_idx > 2)) return;
    // int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    // if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    // batt_ctx_t item = bar_conts[g_current_layout][ui_batt_idx];
    // batt_data_t* data = &g_batt_data[batt_idx];
    // int new_task_val = data->work_status;

    // // printf("batt_idx=%d, ui_batt_idx=%d, data->BatteryLoad=%d, data->TaskState=%d, new_task_val=%d\n", 
    // //     batt_idx, ui_batt_idx, data->BatteryLoad, data->TaskState, new_task_val);

    
    // if (data->BatteryLoad == 1)
    // {
    //     lv_obj_clear_flag(item.arc, LV_OBJ_FLAG_HIDDEN);
    // }else{
    //     lv_obj_add_flag(item.arc, LV_OBJ_FLAG_HIDDEN);
    // }

    // lv_obj_set_style_border_color(item.batt_body, data->BatteryLoad == 0 ? C_BATT_INIT : get_batt_border_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    // lv_obj_set_style_bg_color(item.batt_terminal, data->BatteryLoad == 0 ? C_BATT_INIT : get_batt_terminal_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    // //setting_bg 按下有背景色
    // lv_obj_set_style_bg_color(lv_obj_get_parent(item.setting_img), data->BatteryLoad == 0 ? COLOR_262626 : get_batt_bg_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    // lv_obj_set_style_image_recolor(item.setting_img, data->BatteryLoad == 0 ? COLOR_0D0D0D : get_batt_terminal_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    // lv_obj_set_style_bg_color(item.batt_body, data->BatteryLoad == 0 ? COLOR_262626 : get_batt_bg_color(data->TaskState == tsStandby ? -1 : new_task_val), 0);
    // lv_obj_set_style_arc_color(item.arc, data->BatteryLoad == 0 ? C_BATT_STANBY : get_batt_task_color(data->TaskState == tsStandby ? -1 : new_task_val), LV_PART_INDICATOR); 

}


/**
 * @brief 更新类型文本
 * @param ui_batt_idx 电池索引，0-3: 纵向电池，0-1：横向电池
 */
void update_bar_batt_type_text(int ui_batt_idx) 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && ui_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && ui_batt_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    batt_data_t* data = &g_batt_data[batt_idx];

    batt_ctx_t b = bar_conts[g_current_layout][ui_batt_idx]; 
    if (b.type_label) {
        //电池有装载有工作但识别不了类型、或者电池有装载没有工作，文本显示为“--”
        lv_label_set_text(b.type_label, data->BatteryLoad == 1 && data->batt_type < 255 ? battery_value_default[data->batt_type] : "--"); 
        // const void* src = get_batttype_img(data->batt_type);
        // lv_image_set_src(b.type_label, data->BatteryLoad == 1 && data->batt_type < 255 ? src : &img_text_none);
    }

}


/**
 * @brief 更新电压电流文本
 * @param ui_batt_idx 电池索引，0-3: 纵向电池，0-1：横向电池
 */
void update_bar_batt_volcur_text(int ui_batt_idx) 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && ui_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && ui_batt_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    batt_data_t* data = &g_batt_data[batt_idx];

    int32_t vol_mv = data->vol_mv;
    int32_t cur_ma = data->cur_ma;

    batt_ctx_t b = bar_conts[g_current_layout][ui_batt_idx]; 

    if (b.volcur_label) {
        char buf[32];
        //部分嵌入式环境 lv_snprintf 默认不启用浮点格式化支持,可改为 snprintf
        vol_mv += 50;
        vol_mv /= 100;
        if(cur_ma >= 0)
        {
            cur_ma += 50;
            cur_ma /= 100;
            // snprintf(buf, sizeof(buf), "%ld.%01ldV/%ld.%01ldA", vol_mv/10, vol_mv%10, cur_ma/10, cur_ma%10);
            snprintf(buf, sizeof(buf), "%ld.%01ldA", cur_ma/10, cur_ma%10);
        }
        else
        {
            cur_ma -= 50;
            cur_ma /= 100;
            cur_ma = -cur_ma;
            // snprintf(buf, sizeof(buf), "%ld.%01ldV/-%ld.%01ldA", vol_mv/10, vol_mv%10, cur_ma/10, cur_ma%10);
            snprintf(buf, sizeof(buf), "-%ld.%01ldA", cur_ma/10, cur_ma%10);
        }
        
        lv_label_set_text(b.volcur_label, data->BatteryLoad == 0 || data->TaskState == tsStandby ? "--" : buf);
        // set_volcur_image_text(b.volcur_label, data->BatteryLoad == 0 || data->TaskState == tsStandby ? "-" : buf);
    }

}


/**
 * @brief 更新进度条时间文本
 * @param bar_idx 进度条索引, 0-3: 纵向电池，4-5：横向电池
 * @param is_info_page true:信息页面,false:进度条页面
 */
void update_bar_batt_time_text(int ui_batt_idx) 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && ui_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && ui_batt_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    batt_data_t* data = &g_batt_data[batt_idx];


    batt_ctx_t b = bar_conts[g_current_layout][ui_batt_idx]; 
    if (b.time_label) {
        char buf[32];
        format_time(buf, data->time_s);
        lv_label_set_text(b.time_label, data->BatteryLoad == 0 || data->TaskState == tsStandby ? "--" : buf);
        // set_volcur_image_text(b.time_label, data->BatteryLoad == 0 || data->TaskState == tsStandby ? "-" : buf);
    }
    
}


/**
 * @brief 更新进度条值
 * @param ui_batt_idx 进度条索引，0-3: 纵向电池，0-1：横向电池
 */
void update_batt_arc_val(int ui_batt_idx)
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && ui_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && ui_batt_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_data_t* data = &g_batt_data[batt_idx];
    int32_t newvalue = data->value_percent;
    
    batt_ctx_t b = bar_conts[g_current_layout][ui_batt_idx];
    if (b.arc)
    {
        lv_arc_set_value(b.arc, newvalue);
    }
   
}


void update_battery_ui(bool refresh) {
    if (com_panel_cfg.current_batt_idx < 0 || com_panel_cfg.current_batt_idx >= MAX_BATT_TOTAL_COUNT || (s_root && !refresh)) return;
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int ui_batt_i = com_panel_cfg.current_batt_idx - (com_panel_cfg.selected * MAX_BATT_CNT_IN_COM) - (g_current_layout == LAYOUT_VER ? 0 : 4);

    printf("g_current_layout=%d, current_batt_idx=%d\n", g_current_layout, com_panel_cfg.current_batt_idx);

    //更新电池、进度条、文本
    update_batt_arc_val(ui_batt_i);
    update_batt_color_by_task(ui_batt_i);
    update_bar_batt_img(ui_batt_i);
    update_bar_batt_type_text(ui_batt_i);
    update_bar_batt_volcur_text(ui_batt_i);
    update_bar_batt_time_text(ui_batt_i);

}

/* ------------------------------------------------------------------ */
/* batt                                                   */
/* ------------------------------------------------------------------ */


void batt_click_event_cb(lv_event_t *e)
{
    lv_obj_t* cont = lv_event_get_target(e);
    int selected_ui_idx = (int)(intptr_t)lv_obj_get_user_data(cont);

    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && selected_ui_idx > 4) || (g_current_layout == LAYOUT_HOR && selected_ui_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? selected_ui_idx : selected_ui_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return; 

    // printf("selected_ui_idx=%d batt_idx=%d\n", selected_ui_idx, batt_idx);
    com_panel_cfg.current_batt_idx = batt_idx;

    build_info_panel_cb();

}

static void setting_btn_click_cb(lv_event_t *e)
{
    lv_obj_t* cont = lv_event_get_target(e);
    int selected_ui_idx = (int)(intptr_t)lv_obj_get_user_data(cont);
    lv_event_code_t code = lv_event_get_code(e);

    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    if ((g_current_layout == LAYOUT_VER && selected_ui_idx > 4) || (g_current_layout == LAYOUT_HOR && selected_ui_idx > 2)) return;
    int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? selected_ui_idx : selected_ui_idx+4);
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return; 

    if (code == LV_EVENT_PRESSED)
    {
        // printf("presssed \n");
        batt_data_t* data = &g_batt_data[batt_idx];
        int new_task_val = data->work_status;
        lv_color_t c = get_batt_border_color(data->BatteryLoad == 0 || data->TaskState == tsStandby ? -1 : new_task_val);

        lv_obj_set_style_image_recolor(cont, c, LV_STATE_PRESSED);  // 按住期间生效

    }else if (code == LV_EVENT_RELEASED)
    {
        // printf("has released \n");
        // 松手后再切面板
        com_panel_cfg.current_batt_idx = batt_idx;
        build_setting_panel_cb();
    }


    // lv_obj_t* cont = lv_event_get_target(e);
    // int selected_batt_idx = (int)(intptr_t)lv_obj_get_user_data(cont);

    // layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    // if ((g_current_layout == LAYOUT_VER && selected_batt_idx > 4) || (g_current_layout == LAYOUT_HOR && selected_batt_idx > 2)) return;
    // int batt_idx = GET_BATT_INDEX(com_panel_cfg.selected, g_current_layout == LAYOUT_VER ? selected_batt_idx : selected_batt_idx+4);
    // if (batt_idx >= MAX_BATT_TOTAL_COUNT) return; 

    // printf("selected_batt_idx=%d batt_idx=%d\n", selected_batt_idx, batt_idx);

    // com_panel_cfg.current_batt_idx = batt_idx;
    // build_setting_panel_cb();
}

/**
 * @brief 更新某个大电池内容
 * @param parent            父级
 * @param ui_batt_i         大电池索引, 纵向：0-3；横向：0-1
 * @param g_current_layout  布局
 */
static void build_batt(lv_obj_t *parent, int ui_batt_i, layout_type_t g_current_layout)
{
    batt_ctx_t item;
    item.cont = lv_obj_create(parent);
    lv_obj_add_style(item.cont, get_bg_style(), 0);
    lv_obj_set_style_pad_all(item.cont, SCREEN_PAD, 0);
    lv_obj_set_style_bg_color(item.cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(item.cont, LV_OPA_TRANSP, 0);
    lv_obj_set_grid_cell(item.cont, 
            LV_GRID_ALIGN_STRETCH, g_current_layout == LAYOUT_VER ? ui_batt_i : 0, 1, 
            LV_GRID_ALIGN_STRETCH, g_current_layout == LAYOUT_VER ? 0 : ui_batt_i, 1);

    item.batt_terminal = lv_obj_create(item.cont);
    lv_obj_add_style(item.batt_terminal, get_bg_style(), 0);
    lv_obj_set_size(item.batt_terminal, 
         g_current_layout == LAYOUT_VER ? 40 : 20, 
         g_current_layout == LAYOUT_VER ? 10 : 61);
    lv_obj_set_style_bg_color(item.batt_terminal, C_BATT_INIT, 0);
    lv_obj_align(item.batt_terminal, 
         g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_RIGHT_MID,
          0, 0);
    // scale 只在 PRESSED 状态下放大，256 = 100%
    lv_obj_set_style_transform_pivot_x(item.batt_terminal, lv_pct(50), 0);   // 注意：状态传 0，即默认
    lv_obj_set_style_transform_pivot_y(item.batt_terminal, lv_pct(50), 0);
    lv_obj_set_style_transform_scale_x(item.batt_terminal, g_current_layout == LAYOUT_VER ? 269 : 282, LV_STATE_PRESSED);    // 78 / (lv_pct(100)-pad_top-pad_bottom=76) *256
    lv_obj_set_style_transform_scale_y(item.batt_terminal, g_current_layout == LAYOUT_VER ? 307 : 264, LV_STATE_PRESSED);    // 216 / 214 *256
        

    item.batt_body = lv_obj_create(item.cont);
    lv_obj_add_style(item.batt_body, get_bg_style(), 0);
    lv_obj_set_size(item.batt_body, 
        g_current_layout == LAYOUT_VER ? 76 : 286, 
        g_current_layout == LAYOUT_VER ? 168 : 89);
    lv_obj_set_style_bg_color(item.batt_body, COLOR_262626, 0);
    lv_obj_align(item.batt_body, g_current_layout == LAYOUT_VER ? LV_ALIGN_BOTTOM_MID : LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_set_style_border_width(item.batt_body, BATT_BODY_BORDER_W, 0);
    lv_obj_set_style_border_color(item.batt_body, C_BATT_INIT, 0);
    lv_obj_set_style_border_opa(item.batt_body, LV_OPA_COVER, 0);
        // scale 只在 PRESSED 状态下放大，256 = 100%
    lv_obj_set_style_transform_pivot_x(item.batt_body, lv_pct(50), 0);   // 注意：状态传 0，即默认
    lv_obj_set_style_transform_pivot_y(item.batt_body, lv_pct(50), 0);
    lv_obj_set_style_transform_scale_x(item.batt_body, g_current_layout == LAYOUT_VER ? 263 : 258, LV_STATE_PRESSED);    // (74+1*2) / 74 *256
    lv_obj_set_style_transform_scale_y(item.batt_body, g_current_layout == LAYOUT_VER ? 259 : 262, LV_STATE_PRESSED);    // (166+1*2) / 166 *256
        

    //环形进度条
    lv_obj_t *batt_arc_cont  = lv_obj_create(item.batt_body);
    lv_obj_set_size(batt_arc_cont, 70, 50);
    lv_obj_add_style(batt_arc_cont, get_bg_style(), 0);
    lv_obj_set_style_bg_color(batt_arc_cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(batt_arc_cont, LV_OPA_TRANSP, 0);
    lv_obj_align(batt_arc_cont, 
        g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_RIGHT_MID, 
        g_current_layout == LAYOUT_VER ? 0 : -10, 
        g_current_layout == LAYOUT_VER ? 5 : 0);
    lv_obj_remove_flag(batt_arc_cont, LV_OBJ_FLAG_CLICKABLE);

    item.arc = lv_arc_create(batt_arc_cont);
    lv_obj_remove_style(item.arc, NULL, LV_PART_KNOB);
    lv_obj_add_style(item.arc, get_bg_style(), 0);
    lv_obj_set_size(item.arc, ARC_CONT_H, ARC_CONT_H);
    lv_obj_center(item.arc);
    lv_obj_add_flag(item.arc, LV_OBJ_FLAG_HIDDEN);
    // 1. 设置背景弧（底层的灰色圆环）
    lv_arc_set_bg_angles(item.arc, 0, 360); // 0到360度，画一个完整的圆环
    lv_obj_set_style_arc_width(item.arc, ARC_W, LV_PART_MAIN); // 确保背景弧线有宽度
    lv_obj_set_style_arc_color(item.arc, COLOR_0D0D0D, LV_PART_MAIN); // 设置背景颜色（深灰色）
    lv_obj_set_style_arc_opa(item.arc, LV_OPA_COVER, LV_PART_MAIN); //背景设为不透明
    lv_obj_set_style_arc_width(item.arc, ARC_W, LV_PART_INDICATOR);// 2. 设置前景弧（进度指示器）
    lv_obj_set_style_arc_color(item.arc, C_BATT_STANBY, LV_PART_INDICATOR); // 进度条设为红色
    lv_obj_remove_flag(item.arc, LV_OBJ_FLAG_CLICKABLE);
    // 默认情况下，LVGL 的 Arc 进度是从 0度（3点钟）开始顺时针绘制的。
    lv_arc_set_rotation(item.arc, 270); // 将整个坐标系逆时针旋转 270度（即把起点从3点钟挪到12点钟）
    lv_arc_set_value(item.arc, 50);  
    

    item.workstatus_img = lv_image_create(batt_arc_cont);
    lv_image_set_src(item.workstatus_img, &img_small_none);
    lv_obj_set_style_image_recolor(item.workstatus_img, COLOR_000000, 0);
    lv_obj_set_style_image_recolor_opa(item.workstatus_img, LV_OPA_COVER, 0);
    lv_obj_center(item.workstatus_img);
    lv_obj_remove_flag(item.workstatus_img, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t* text_bg = lv_obj_create(item.batt_body);
    lv_obj_set_size(text_bg, 70, 50);
    lv_obj_add_style(text_bg, get_bg_style(), 0);
    lv_obj_set_style_bg_color(text_bg, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(text_bg, LV_OPA_TRANSP, 0);
    lv_obj_align(text_bg, 
        g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_CENTER, 
        g_current_layout == LAYOUT_VER ? 0 : -7, 
        g_current_layout == LAYOUT_VER ? 66 : 0);
    lv_obj_set_style_pad_row(text_bg, 0, 0);
    lv_obj_set_grid_dsc_array(text_bg, get_batt_comp_col_dsc(1), get_batt_comp_col_dsc(3));
    lv_obj_remove_flag(text_bg, LV_OBJ_FLAG_CLICKABLE); //text_bg 以及它的任何子对象都不会响应点击事件,直接响应父级事件

    
    item.type_label = lv_label_create(text_bg);  
    item.volcur_label = lv_label_create(text_bg);
    item.time_label = lv_label_create(text_bg);
    
    lv_label_set_text(item.type_label, "1.5V Li");
    lv_obj_set_style_text_color(item.type_label, COLOR_FFFFFF, 0);
    lv_obj_set_style_text_font(item.type_label, &font_fsex300_16_2, 0); //font_FUSION_PIXEL_PROPORTIONAL_12_2

    lv_label_set_text(item.volcur_label, "67V/89A");
    lv_obj_set_style_text_color(item.volcur_label, COLOR_FFFFFF, 0);
    lv_obj_set_style_text_font(item.volcur_label, &font_fsex300_16_2, 0);

    lv_label_set_text(item.time_label, "01:23");
    lv_obj_set_style_text_color(item.time_label, COLOR_FFFFFF, 0);
    lv_obj_set_style_text_font(item.time_label, &font_fsex300_16_2, 0);

    // 设置它们在 Grid 中的位置（行索引 0,1,2）
    lv_obj_set_grid_cell(item.type_label, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 0, 1);
    lv_obj_set_grid_cell(item.volcur_label, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 1, 1);
    lv_obj_set_grid_cell(item.time_label, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 2, 1);

    lv_obj_t* setting_bg = lv_obj_create(item.batt_body);
    lv_obj_set_size(setting_bg, 
        74, 
        g_current_layout == LAYOUT_VER ? 48 : 87); 
    lv_obj_add_style(setting_bg, get_bg_style(), 0);
    lv_obj_set_style_bg_color(setting_bg, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(setting_bg, LV_OPA_TRANSP, 0);
    // lv_obj_set_style_bg_color(setting_bg, COLOR_262626, LV_PART_MAIN);
    // lv_obj_set_style_bg_color(setting_bg, COLOR_0066FF, LV_STATE_PRESSED);
    lv_obj_align(setting_bg, 
        g_current_layout == LAYOUT_VER ? LV_ALIGN_BOTTOM_MID : LV_ALIGN_LEFT_MID, 
        g_current_layout == LAYOUT_VER ? 0 : 0,
        g_current_layout == LAYOUT_VER ? 0 : 0);

    item.setting_img = lv_image_create(setting_bg);
    lv_image_set_src(item.setting_img, img_settings[g_current_layout][ui_batt_i]);
    lv_obj_set_style_image_recolor_opa(item.setting_img, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_image_recolor_opa(item.setting_img, LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(item.setting_img, COLOR_0D0D0D, 0); //C_BOTTOM_PANEL
    lv_obj_center(item.setting_img);
    lv_obj_set_style_transform_pivot_x(item.setting_img, lv_pct(50), 0);   // 注意：状态传 0，即默认
    lv_obj_set_style_transform_pivot_y(item.setting_img, lv_pct(50), 0);
    lv_obj_set_style_transform_scale_x(item.setting_img, 300, LV_STATE_PRESSED);    //(34/29)*256
    lv_obj_set_style_transform_scale_y(item.setting_img, 307, LV_STATE_PRESSED);    //(36/30)*256
        

    lv_obj_set_user_data(item.batt_terminal, (void*)(intptr_t)ui_batt_i);
    lv_obj_add_event_cb(item.batt_terminal, batt_click_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_user_data(item.batt_body, (void*)(intptr_t)ui_batt_i);
    lv_obj_add_event_cb(item.batt_body, batt_click_event_cb, LV_EVENT_CLICKED, NULL);

    // lv_obj_add_flag(setting_bg, LV_OBJ_FLAG_CLICKABLE);
    // lv_obj_set_user_data(setting_bg, (void*)(intptr_t)(ui_batt_i));
    // lv_obj_add_event_cb(setting_bg, setting_btn_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(item.setting_img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_user_data(item.setting_img, (void*)(intptr_t)(ui_batt_i));
    lv_obj_add_event_cb(item.setting_img, setting_btn_click_cb, LV_EVENT_ALL, NULL);

    //保存到数据结构体
    bar_conts[g_current_layout][ui_batt_i] = item;
}

/**
 * @brief 更新大电池整体布局
 * @param g_current_layout 布局
 */
void build_batt_panel( layout_type_t g_current_layout)
{
    lv_obj_set_grid_dsc_array(batt_panel_bg, 
        get_batt_comp_col_dsc(g_current_layout == LAYOUT_VER ? 4 : 1), 
        get_batt_comp_col_dsc(g_current_layout == LAYOUT_VER ? 1 : 2));
    lv_obj_set_style_pad_column(batt_panel_bg, 0, 0);
    lv_obj_set_style_pad_row(batt_panel_bg, 0, 0);

    //清空子对象
    lv_obj_clean(batt_panel_bg);

    int bar_cnt = g_current_layout == LAYOUT_VER ? MAX_BATT_CNT_VER : MAX_BATT_CNT_IN_COM-MAX_BATT_CNT_VER;
    for (int ui_batt_i = 0; ui_batt_i < bar_cnt; ui_batt_i++) {
        build_batt(batt_panel_bg, ui_batt_i, g_current_layout);

        //更新电池、进度条、文本
        update_batt_arc_val(ui_batt_i);
        update_batt_color_by_task(ui_batt_i);
        update_bar_batt_img(ui_batt_i);
        update_bar_batt_type_text(ui_batt_i);
        update_bar_batt_volcur_text(ui_batt_i);
        update_bar_batt_time_text(ui_batt_i);
    }

}


/* ------------------------------------------------------------------ */
/* signal indicator                                                   */
/* ------------------------------------------------------------------ */


/**
 * @brief 更新底部 wifi、phone 信号图标
 * @param icon_i 0-wifi，1-phone
 * @param is_checked 使能状态
 */
void update_signal_indicator(int icon_i, bool is_checked)
{
    if (lv_obj_has_flag(signal_indicator_bg, LV_OBJ_FLAG_HIDDEN)) return;
    lv_obj_t *icon_bg = lv_obj_get_child(signal_indicator_bg, icon_i);
    lv_obj_t* icon = lv_obj_get_child(icon_bg, 0);
    if (icon)
    {
        lv_obj_set_style_image_recolor(icon, is_checked ? COLOR_FFFF00 : COLOR_4D4D4D, 0);
    }

    
    lv_obj_t* icon_line = lv_obj_get_child(icon_bg, 1);
    if (icon_line)
    {
        lv_obj_set_style_bg_color(icon_line, is_checked ? COLOR_FFFF00 : COLOR_4D4D4D, 0);
    }

}


void build_signal_indicator_bg()
{
    lv_obj_set_size(signal_indicator_bg, g_ui_data.slave_device_count > 2 ? 67 : 132, BOTTOM_PANEL_H);
    lv_obj_set_flex_flow(signal_indicator_bg, g_ui_data.slave_device_count > 2 ? LV_FLEX_FLOW_COLUMN : LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(signal_indicator_bg, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,  LV_FLEX_ALIGN_CENTER);
    if (g_ui_data.slave_device_count == 4)
    {
        lv_obj_add_flag(signal_indicator_bg, LV_OBJ_FLAG_HIDDEN);
    }else{
        lv_obj_remove_flag(signal_indicator_bg, LV_OBJ_FLAG_HIDDEN);
    }
    
    lv_obj_clean(signal_indicator_bg);

    for(int signal_idx=0; signal_idx<2; signal_idx++)
    {
        lv_obj_t *item = lv_obj_create(signal_indicator_bg);
        lv_obj_set_size(item, 62, g_ui_data.slave_device_count > 2 ? 23 : 38);
        lv_obj_add_style(item, get_bg_style(), 0);
        lv_obj_set_style_bg_color(item, COLOR_1A1A1A, 0);
        lv_obj_set_style_radius(item, 5, 0);

        lv_obj_t *item_img = lv_image_create(item);
        lv_image_set_src(item_img, signal_idx == 0 ? &img_wifi : &img_mobile_con);
        lv_obj_set_style_image_recolor_opa(item_img, LV_OPA_COVER, 0);
        lv_obj_set_style_image_recolor(item_img, COLOR_4D4D4D, 0);
        lv_obj_align(item_img, 
            g_ui_data.slave_device_count > 2 ? LV_ALIGN_LEFT_MID : LV_ALIGN_TOP_MID, 
            g_ui_data.slave_device_count > 2 ? 11 : 0, 
            g_ui_data.slave_device_count > 2 ? signal_idx == 0 ? 0 : 1 : 7);

        lv_obj_t *img_line = lv_obj_create(item);
        lv_obj_set_size(img_line, 
            g_ui_data.slave_device_count > 2 ? 4 : 20,
            g_ui_data.slave_device_count > 2 ? 4 : 2);
        lv_obj_add_style(img_line, get_bg_style(), 0);
        lv_obj_set_style_bg_color(img_line, COLOR_4D4D4D, 0);
        lv_obj_set_style_radius(img_line, 
            g_ui_data.slave_device_count > 2 ? 2 : 1,
            0);
        lv_obj_align(img_line, 
            g_ui_data.slave_device_count > 2 ? LV_ALIGN_RIGHT_MID : LV_ALIGN_BOTTOM_MID,
            g_ui_data.slave_device_count > 2 ? -10 : 0, 
            g_ui_data.slave_device_count > 2 ? signal_idx == 0 ? 0 : 1 : -6);

    }
}

/* ------------------------------------------------------------------ */
/* public API                                                         */
/* ------------------------------------------------------------------ */


/**
 * @brief 根据布局(纵向或者横向)显示不同数量的电池
 * @param batt_com_idx 电池仓索引 
 * @param layout 电池容器布局
 */
lv_obj_t *ui_charger_create(lv_obj_t *parent)
{
    if (!parent) parent = lv_scr_act();
    
    s_root = lv_obj_create(parent);
    lv_obj_set_size(s_root, lv_pct(100), lv_pct(100));
    lv_obj_add_style(s_root, get_bg_style(), 0);
    lv_obj_set_style_bg_color(s_root, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(s_root, 0, 0);

    batt_panel_bg = lv_obj_create(s_root);
    lv_obj_set_size(batt_panel_bg, lv_pct(100), BATT_PANEL_H); //BATT_PANEL_H: 2+10+4+168+2
    lv_obj_add_style(batt_panel_bg, get_bg_style(), 0);
    lv_obj_set_style_bg_color(batt_panel_bg, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(batt_panel_bg, LV_OPA_TRANSP, 0);
    lv_obj_align(batt_panel_bg, LV_ALIGN_TOP_MID, 0, 0);


    signal_indicator_bg = lv_obj_create(s_root);
    lv_obj_add_style(signal_indicator_bg, get_bg_style(), 0);
    lv_obj_set_style_bg_color(signal_indicator_bg, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(signal_indicator_bg, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_left(signal_indicator_bg, 2, 0);
    lv_obj_set_style_pad_right(signal_indicator_bg, 3, 0);
    lv_obj_align(signal_indicator_bg, LV_ALIGN_BOTTOM_LEFT, 0, -2);

    lv_obj_t *bottom_panel = lv_obj_create(s_root);
    lv_obj_set_size(bottom_panel, get_comp_panel_total_w(g_ui_data.slave_device_count), BOTTOM_PANEL_H);
    lv_obj_add_style(bottom_panel, get_bg_style(), 0);
    lv_obj_set_style_bg_color(bottom_panel, COLOR_F2F2F2, 0);
    lv_obj_align(bottom_panel, LV_ALIGN_BOTTOM_RIGHT, -2, -2);

    build_batt_panel(com_panel_cfg.layouts[com_panel_cfg.selected]);
    build_signal_indicator_bg();
    build_toolbar(bottom_panel);

    return s_root;
}
