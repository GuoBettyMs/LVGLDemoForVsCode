/**
 * @file demo_main.h
* @brief 
 */

#ifndef DEMO_MAIN_H
#define DEMO_MAIN_H
 
#ifdef __cplusplus
extern "C" {
#endif
 
#include "lvgl.h"
// #include "custom_types.h"
#include "../../common.h"
#include "main/src/ui_desks/n8evo/User_communication.h"

#define LINE_CHART_DISPLAY_POINT 192
#define MAX_BATT_TOTAL_COUNT 36         //电池总数
#define MAX_BATT_CNT_IN_COM 6           //一个电池仓内部最大电池数,从0开始
#define MAX_BATT_CNT_VER 4 

#define GET_BATT_INDEX(comp_idx, ui_batt_idx) (MAX_BATT_CNT_IN_COM * (comp_idx) + (ui_batt_idx)) // 定义电池索引计算的宏, 0-3：纵向, 4-5:横向

// typedef struct {
//     uint8_t slave_device_count; //识别到内部电池的工作仓数量
// }ui_data_t;
// extern ui_data_t g_ui_data;

// typedef struct {
//     bool chg_setting;
//     bool BatteryLoad;
//     eTaskState_t TaskState;
//     eBatteryType_t batt_type; // 电池类型，如 1:"Li-ion"
//     eTaskType_t work_status;      // 0:充电中,1:分析...
//     uint8_t value_percent;    // 电量百分比 (0-100)
//     int8_t value_tempc;
//     int16_t vol_mv;
//     int16_t cur_ma;
//     int16_t value_tempf;
//     uint16_t setting_items[7]; // 索引 0~6 对应：chemistry, task, current, condition , charge_c, discharge_c, cycle_cnt
//     uint16_t line_chart_init_data;
//     uint16_t line_chart_max_data;
//     uint16_t line_chart_min_data;
//     int16_t line_chart_data_total_cnt;
//     int32_t line_chart_data[LINE_CHART_DISPLAY_POINT]; //曲线数据
//     uint32_t time_s;
//     uint32_t value_mah;
//     uint32_t value_Ohms;
//     uint32_t value_mWh;
// } batt_data_t;
// extern batt_data_t g_batt_data[MAX_BATT_TOTAL_COUNT];

typedef struct {
    layout_type_t layouts[4];           // 选择的电池仓的布局
    int selected;                       // 选择的电池仓索引
    int current_batt_idx;               // 当前的电池索引
} batt_com_cfg_t_1;
extern batt_com_cfg_t_1 com_panel_cfg_1;    /* 声明：告诉所有 include 者"有这么个全局变量，定义在别处" */

typedef struct {
    uint8_t slave_device_count;                                                                     //识别到内部电池的工作仓数量
}ui_data_t_1;
extern ui_data_t_1 g_ui_data_1;


lv_style_t* get_bg_style_1(void); // 获取样式指针
void trae_demo_create(void);


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /*DEMO_MAIN_H*/