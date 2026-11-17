/**
 * @file page_main_v3.h
* @brief 
 */

#ifndef PAGE_MAIN_V3_H
#define PAGE_MAIN_V3_H
 
#ifdef __cplusplus
extern "C" {
#endif
 
#include "lvgl.h"
// #include "../../ui_desks/custom_types.h"
#include "../../common.h"
#include "../../ui_desks/n8evo/User_communication.h"
#include "../../assets/language/language.h"


#define COLOR_F9F9C2 lv_color_hex(0xf9f9c2)
#define COLOR_87DECC lv_color_hex(0x87decc)
#define COLOR_9999FF lv_color_hex(0x9999ff) 
#define COLOR_FF9999 lv_color_hex(0xff9999)
#define COLOR_4D1E00 lv_color_hex(0x4d1e00)
#define COLOR_FFC299 lv_color_hex(0xffc299)
#define COLOR_80E5FF lv_color_hex(0x80e5ff)
#define COLOR_000000 lv_color_hex(0x000000) //搭配 LV_OPA_TRANSP 为透明,否则为黑 
#define COLOR_CLEAR lv_color_hex(0x00000000)
#define COLOR_FFFFFF lv_color_hex(0xffffff)
#define COLOR_2AFF80 lv_color_hex(0x2aff80)
#define COLOR_F9F9F9 lv_color_hex(0xf9f9f9)
#define COLOR_999999 lv_color_hex(0x999999) 
#define COLOR_4D4D4D lv_color_hex(0x4d4d4d)
#define COLOR_CCCCCC lv_color_hex(0xcccccc)
#define COLOR_00FF00 lv_color_hex(0x00ff00)
#define COLOR_666666 lv_color_hex(0x666666)
#define COLOR_333333 lv_color_hex(0x333333)
#define COLOR_0D0D0D lv_color_hex(0x0d0d0d)
#define COLOR_00B7E5 lv_color_hex(0x00b7e5)
#define COLOR_9955FF lv_color_hex(0x9955ff)
#define COLOR_262626 lv_color_hex(0x262626)
#define COLOR_FF6600 lv_color_hex(0xff6600)
#define COLOR_37C8AB lv_color_hex(0x37c8ab)
#define COLOR_5555FF lv_color_hex(0x5555ff)
#define COLOR_FF5555 lv_color_hex(0xff5555)
#define COLOR_FF5599 lv_color_hex(0xff5599)
#define COLOR_808080 lv_color_hex(0x808080)
#define COLOR_585858 lv_color_hex(0x585858)
#define COLOR_FFE0CC lv_color_hex(0xffe0cc)
#define COLOR_E0CCFF lv_color_hex(0xe0ccff)
#define COLOR_FFCCCC lv_color_hex(0xffcccc)
#define COLOR_F2F2F2 lv_color_hex(0xf2f2f2)
#define COLOR_595959 lv_color_hex(0x595959)
#define COLOR_FFEA7F lv_color_hex(0xffea7f)
#define COLOR_D7F4EE lv_color_hex(0xd7f4ee)
#define COLOR_CCCCFF lv_color_hex(0xccccff)
#define COLOR_CCF5FF lv_color_hex(0xccf5ff)
#define COLOR_FFCCE0 lv_color_hex(0xffcce0)
#define COLOR_1A1A1A lv_color_hex(0x1a1a1a)
#define COLOR_404040 lv_color_hex(0x404040)
#define COLOR_331400 lv_color_hex(0x331400)
#define COLOR_00141A lv_color_hex(0x00141a)
#define COLOR_993D00 lv_color_hex(0x993d00)
#define COLOR_005266 lv_color_hex(0x005266)
#define COLOR_4D1F00 lv_color_hex(0x4d1f00)
#define COLOR_003D4D lv_color_hex(0x003d4d)
#define COLOR_9E6EE8 lv_color_hex(0x9e6ee8)
#define COLOR_00C195 lv_color_hex(0x00c195)
#define COLOR_3F85F5 lv_color_hex(0x3f85f5)
#define COLOR_FFFF00 lv_color_hex(0xffff00)
#define COLOR_7F7F7F lv_color_hex(0x7f7f7f)
#define COLOR_737373 lv_color_hex(0x737373)
#define COLOR_0066FF lv_color_hex(0x0066ff)
#define COLOR_F9F9F9 lv_color_hex(0xf9f9f9)
#define COLOR_999999 lv_color_hex(0x999999) 
#define COLOR_4D4D4D lv_color_hex(0x4d4d4d)
#define COLOR_D9D9D9 lv_color_hex(0xd9d9d9)
#define COLOR_4C4C4C lv_color_hex(0x4c4c4c)
#define COLOR_FF0000 lv_color_hex(0xff0000)

#define LINE_CHART_DISPLAY_POINT 192
#define MAX_BATT_TOTAL_COUNT 36                                                                     //电池总数
#define MAX_BATT_CNT_IN_COM 6                                                                       //一个电池仓内部最大电池数,从0开始
#define MAX_BATT_CNT_VER 4 

#define GET_BATT_INDEX(comp_idx, ui_batt_idx) (MAX_BATT_CNT_IN_COM * (comp_idx) + (ui_batt_idx))    // 定义电池索引计算的宏, 0-3：纵向, 4-5:横向

typedef enum {
    TAB_SOUND = 0,
    TAB_SCREEN,    
    TAB_PLAY,  
    TAB_MENU,
    TAB_COUNT
} menu_tab_type_t;                                                                                  //任务设置行的每一项类型


typedef struct {
    uint8_t slave_device_count;                                                                     //识别到内部电池的工作仓数量
}ui_data_t;
extern ui_data_t g_ui_data;

typedef struct {
    bool chg_setting;
    bool BatteryLoad;
    eTaskState_t TaskState;
    eBatteryType_t batt_type; // 电池类型，如 1:"Li-ion"
    eTaskType_t work_status;      // 0:充电中,1:分析...
    uint8_t value_percent;    // 电量百分比 (0-100)
    int8_t value_tempc;
    int16_t vol_mv;
    int16_t cur_ma;
    int16_t value_tempf;
    uint16_t setting_items[7]; // 索引 0~6 对应：chemistry, task, current, condition , charge_c, discharge_c, cycle_cnt
    uint16_t line_chart_init_data;
    uint16_t line_chart_max_data;
    uint16_t line_chart_min_data;
    int16_t line_chart_data_total_cnt;
    int32_t line_chart_data[LINE_CHART_DISPLAY_POINT]; //曲线数据
    uint32_t time_s;
    uint32_t value_mah;
    uint32_t value_Ohms;
    uint32_t value_mWh;
} batt_data_t;
extern batt_data_t g_batt_data[MAX_BATT_TOTAL_COUNT];

typedef struct {
    layout_type_t layouts[4];                                                                       // 电池仓内部布局
    int selected;                                                                                   // 当前选择的电池仓索引
    int current_batt_idx;                                                                           // 当前的电池索引
    uint16_t menu_tab_datas[TAB_COUNT-1];                                                           // 菜单导航栏的设置数据,0-音量(0关1开)，1-锁屏(0关1开)，2-启动(0关1开)
} batt_com_cfg_t;
extern batt_com_cfg_t com_panel_cfg;                                                                /* 声明：告诉所有 include 者"有这么个全局变量，定义在别处" */

extern int32_t menu_items_data[5]; 

static const int32_t task_value[][8] =   
{
    {STR_CHARGE, STR_DISCHARGE, STR_STROAGE, STR_CYCLE, STR_ANALYSE, STR_ACTIVATION, STR_DESTROY, -1},  
    {STR_CHARGE, STR_DESTROY, -1},    
    {STR_CHARGE, STR_DISCHARGE, STR_CYCLE, STR_ANALYSE, STR_ACTIVATION, STR_DESTROY, -1},
};



// 定义任务值到字符串ID的映射
static const struct {
    int32_t value;
    int32_t str_id;
} task_value_to_strid[] = {
    {0, STR_CHARGE},
    {1, STR_DISCHARGE},
    {2, STR_STROAGE},
    {3, STR_CYCLE},
    {4, STR_ANALYSE},
    {5, STR_ACTIVATION},
    {6, STR_DESTROY},  
};

extern bool is_create_by_list_btn;            
const int32_t* get_task_setting(eBatteryType_t batt_type);
lv_color_t get_batt_task_color(int32_t value);


extern   lv_style_t info_bar_row_ver_style;
extern   lv_style_t info_bar_row_hor_style;
extern   lv_style_t info_content_bg_style;
extern   lv_style_t info_title_name_cont_style;
extern   lv_style_t info_title_name_label_style;
extern   lv_style_t info_setting_btn_style;
extern  lv_style_t info_setting_img_style;
extern  lv_style_t info_content_cont_style;
extern  lv_style_t info_info_grid_style;
extern  lv_style_t info_label_style;
extern  lv_style_t info_chart_placeholder_style;
extern  lv_style_t info_chart_main_style;
extern  lv_style_t info_chart_indicator_style;
extern  lv_style_t info_chart_scrollbar_style;
extern lv_style_t info_chart_items_style;
extern lv_style_t info_title_icon_style;
extern lv_style_t info_ver_bar_row_style;
extern lv_style_t info_hor_bar_row_style;
extern lv_style_t info_ver_content_bg_style;
extern lv_style_t info_hor_content_bg_style;
extern lv_style_t info_bg_style;

extern lv_style_t app_title_row_base_style;
extern lv_style_t menu_card_style;
extern lv_style_t menu_title_row_style;
extern lv_style_t menu_title_icon_style;
extern lv_style_t menu_title_label_style;
extern lv_style_t menu_scroll_list_style;
extern lv_style_t menu_sub_list_style;
extern lv_style_t menu_row_cont_style;
extern lv_style_t menu_sub_btn_style;

/* task_panel 专属 */
extern lv_style_t task_root_style;
extern lv_style_t task_bar_bg_style;
extern lv_style_t task_bar_row_ver_style;
extern lv_style_t task_bar_row_hor_style;
extern lv_style_t task_bar_item_style;
extern lv_style_t task_title_row_style;
extern lv_style_t task_title_icon_style;
extern lv_style_t task_title_label_style;
extern lv_style_t task_row_icon_style;
extern lv_style_t task_row_title_label_style;
extern lv_style_t task_row_value_label_style;
extern lv_style_t task_row_arrow_style;
extern lv_style_t task_spacer_style;
extern lv_style_t style_roller_label_white;
extern lv_style_t style_roller_label_black;

extern lv_style_t style_transparent_cont;          // 透明容器
extern lv_style_t style_transform_pivot_center;    // transform 中心点

/* ---------- build_batt ---------- */
extern lv_style_t style_batt_body_struct;
extern lv_style_t style_batt_terminal_pressed_ver;
extern lv_style_t style_batt_terminal_pressed_hor;
extern lv_style_t style_batt_body_pressed_ver;
extern lv_style_t style_batt_body_pressed_hor;
extern lv_style_t style_batt_arc_main;
extern lv_style_t style_batt_arc_indicator_width;  // 颜色 C_BATT_STANBY 动态，不放入
extern lv_style_t style_workstatus_img;
extern lv_style_t style_batt_text_label;
extern lv_style_t style_setting_img;
extern lv_style_t style_setting_img_pressed;

/* ---------- update_batt_com_panel_layout ---------- */
extern lv_style_t style_batt_com_light;
extern lv_style_t style_small_batt_bg;
extern lv_style_t style_small_batt_bg_pad_ver;
extern lv_style_t style_small_batt_bg_pad_hor;

/* ---------- build_signal_indicator_bg ---------- */
extern lv_style_t style_signal_item;
extern lv_style_t style_signal_img;
extern lv_style_t style_signal_line_ver;
extern lv_style_t style_signal_line_hor;

/* ---------- build_toolbar / ui_charger_create ---------- */
extern lv_style_t style_menu_btn;
extern lv_style_t style_menu_btn_pressed;
extern lv_style_t style_menu_img;
extern lv_style_t style_batt_com_panel;
extern lv_style_t style_signal_indicator_bg;
extern lv_style_t style_bottom_panel;

lv_style_t* get_bg_style(void);                                                                     // 获取样式指针

void lv_delete_layout(lv_obj_t **layout);
void build_menu_tab_cb(void);
void build_info_panel_cb(void);
void build_setting_panel_cb(void);                                                                   /* 构建任务设置面板（由 ui_charger 的 setting 按钮触发） */
void build_batt_panel_cb(void);                                  
void page_main_create_v3(void);
 


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /*PAGE_MAIN_V3_H*/