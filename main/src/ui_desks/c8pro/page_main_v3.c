/**
* @file    page_main_v3.c
* @brief   
*
*/

#include "ChartProcess.h"
#include "../n8evo/User_gpio.h"
#include "menu_panel.h"
#include "info_panel.h"
#include "task_panel.h"
#include "ui_charger.h"
#include "page_main_v3.h"
#include "../../assets/font/font_defines.h"
#include "assets/img/image_defines.h"
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include <stdio.h>



typedef struct {
    const lv_image_dsc_t* main_img;         // 图像指针
    const lv_image_dsc_t* selected_img;     // 图像指针
    int32_t main_text;                      // 主项文本ID
    int32_t selected_text;                  // 主项文本ID
} menu_tab_display_t;  

static const menu_tab_display_t menu_tab_btns[TAB_COUNT] = 
{
    {&img_no_sound, &img_sound, STR_SOUND, STR_SOUND},
    {&img_home_lock, &img_home_unlock, STR_LOCK, STR_UNLOCK},
    {&img_pause, &img_start, STR_PAUSE, STR_START},
    {&img_menu_setting, &img_menu_setting, STR_SYS_SETING, STR_SYS_SETING}
};

batt_com_cfg_t com_panel_cfg = {
    .layouts = {LAYOUT_VER, LAYOUT_HOR, LAYOUT_VER, LAYOUT_VER},
    .selected = 0,
    .current_batt_idx = 0,
    .menu_tab_datas = {0, 0, 0}                 
};
ui_data_t g_ui_data = {
    .slave_device_count = 2
};

int32_t menu_items_data[5] = {0,0,0,0,0};       //0-音量(0低1中2高);1-背光(0关1低2中3高);2-容量限制(0关1开);3-激活充电(0关1开);4-语言(0英1简体2繁体3日语4德语5法6西班牙7俄)
bool is_create_by_list_btn = false;             //task panel 的 itemlist 是否使用 list_btn 创建

static lv_obj_t *menu_tab_mask;
static lv_obj_t *menu_tab_bg;
static lv_obj_t *menu_tab_icon[TAB_COUNT];
static lv_obj_t *menu_tab_label[TAB_COUNT];
static lv_obj_t *menu_panel;
static lv_obj_t *info_panel;
static lv_obj_t *batt_panel;
static lv_obj_t *task_panel;
static lv_style_t bg_style;
batt_data_t g_batt_data[MAX_BATT_TOTAL_COUNT];

/* ------------------------------------------------------------------ */
/* helpers                                                          */
/* ------------------------------------------------------------------ */


/**
 * @brief 设置进度条颜色
 * @param value 当前工作状态
 */
lv_color_t get_batt_task_color(int32_t value){
    switch (value) {
        case ttCharge: return COLOR_FF6600; // 充电中
        case ttDischarge: return COLOR_FF5599; // 放电
        case ttStorage: return COLOR_5555FF; // 存储
        case ttCycle: return COLOR_00B7E5;// 循环
        case ttAnalysis: return COLOR_9955FF; // 分析
        case ttActivate: return COLOR_37C8AB; // 激活
        case ttDestroy: return COLOR_FF5555; // 损坏
        default: return COLOR_808080; // 待机或未知状态
    }
}

/**
 * @brief 获取任务条件
 * @param eBatteryType_t 电池类型
 */
const int32_t* get_task_setting(eBatteryType_t batt_type)
{
    switch (batt_type)
    {
    case btAuto:
        return task_value[1];
    case btNiMHCd:
        return task_value[2];
    default:
        return task_value[0];
    }
}


void lv_delete_layout(lv_obj_t **layout)
{
    if(*layout != NULL)
    {
        lv_obj_delete(*layout);
        *layout = NULL;
    }
}

/* ------------------------------------------------------------------ */
/* style objects                                                      */
/* ------------------------------------------------------------------ */

lv_style_t info_bg_style;
lv_style_t info_ver_content_bg_style;
lv_style_t info_hor_content_bg_style;
lv_style_t info_ver_bar_row_style;
lv_style_t info_hor_bar_row_style;
lv_style_t info_title_icon_style;
 lv_style_t info_bar_row_ver_style;
 lv_style_t info_bar_row_hor_style;

 lv_style_t info_content_bg_style;
 lv_style_t info_title_name_cont_style;

 lv_style_t info_setting_btn_style;

 lv_style_t info_setting_img_style;
 lv_style_t info_content_cont_style;
 lv_style_t info_info_grid_style;
 lv_style_t info_label_style;
 lv_style_t info_chart_placeholder_style;

 lv_style_t info_chart_main_style;
 lv_style_t info_chart_indicator_style;
 lv_style_t info_chart_scrollbar_style;
 lv_style_t info_chart_items_style;

static void info_style_init(void)
{
    
    lv_coord_t w = lv_display_get_horizontal_resolution(NULL);
    lv_coord_t h = lv_display_get_vertical_resolution(NULL);

    lv_style_init(&info_bg_style);
    lv_style_set_size(&info_bg_style, w, h);
    lv_style_set_bg_color(&info_bg_style, COLOR_CLEAR);
    lv_style_set_bg_opa(&info_bg_style, LV_OPA_TRANSP);
    lv_style_set_border_opa(&info_bg_style, LV_OPA_TRANSP); //边框透明
    lv_style_set_border_width(&info_bg_style,0);
    lv_style_set_radius(&info_bg_style, 0);
    lv_style_set_pad_all(&info_bg_style, 2);
    lv_style_set_margin_all(&info_bg_style, 0);
    lv_style_set_align(&info_bg_style, LV_ALIGN_CENTER);
    
    lv_style_init(&info_title_icon_style);
    lv_style_set_image_recolor(&info_title_icon_style, COLOR_808080);
    lv_style_set_image_recolor_opa(&info_title_icon_style,LV_OPA_COVER);
    lv_style_set_pad_top(&info_title_icon_style,12);
    lv_style_set_pad_bottom(&info_title_icon_style,12);
    lv_style_set_pad_left(&info_title_icon_style,15);
    lv_style_set_pad_right(&info_title_icon_style,15);

    /* bar_row：VER */
    lv_style_init(&info_bar_row_ver_style);
    lv_style_set_size(&info_bar_row_ver_style, 316, 2);
    lv_style_set_align(&info_bar_row_ver_style, LV_ALIGN_TOP_MID);
    lv_style_set_bg_color(&info_bar_row_ver_style, COLOR_CLEAR);
    lv_style_set_bg_opa(&info_bar_row_ver_style, LV_OPA_TRANSP);
    lv_style_set_pad_column(&info_bar_row_ver_style, 40);
    lv_style_set_pad_row(&info_bar_row_ver_style, 0);
    lv_style_set_pad_left(&info_bar_row_ver_style, 18);
    lv_style_set_pad_right(&info_bar_row_ver_style, 18);
    lv_style_set_pad_top(&info_bar_row_ver_style, 0);
    lv_style_set_pad_bottom(&info_bar_row_ver_style, 0);

    /* bar_row：HOR */
    lv_style_init(&info_bar_row_hor_style);
    lv_style_set_size(&info_bar_row_hor_style, 2, 236);
    lv_style_set_align(&info_bar_row_hor_style, LV_ALIGN_RIGHT_MID);
    lv_style_set_bg_color(&info_bar_row_hor_style, COLOR_CLEAR);
    lv_style_set_bg_opa(&info_bar_row_hor_style, LV_OPA_TRANSP);
    lv_style_set_pad_column(&info_bar_row_hor_style, 0);
    lv_style_set_pad_row(&info_bar_row_hor_style, 32);
    lv_style_set_pad_left(&info_bar_row_hor_style, 0);
    lv_style_set_pad_right(&info_bar_row_hor_style, 0);
    lv_style_set_pad_top(&info_bar_row_hor_style, 14);
    lv_style_set_pad_bottom(&info_bar_row_hor_style, 68);


/* content_bg：公共视觉属性，size/align 由 create 按 layout 设 */
lv_style_init(&info_content_bg_style);
lv_style_set_bg_color(&info_content_bg_style, COLOR_FFFFFF);
lv_style_set_bg_opa(&info_content_bg_style, LV_OPA_COVER);
lv_style_set_radius(&info_content_bg_style, 10);
lv_style_set_clip_corner(&info_content_bg_style, true);
lv_style_set_pad_row(&info_content_bg_style, 0);

    /* 标题中间 name+value 容器 */
    lv_style_init(&info_title_name_cont_style);
    lv_style_set_size(&info_title_name_cont_style, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_style_set_bg_opa(&info_title_name_cont_style, LV_OPA_TRANSP);
    lv_style_set_border_opa(&info_title_name_cont_style, LV_OPA_TRANSP);
    lv_style_set_border_width(&info_title_name_cont_style, 0);
    lv_style_set_pad_all(&info_title_name_cont_style, 0);
    lv_style_set_pad_column(&info_title_name_cont_style, 2);
    lv_style_set_flex_flow(&info_title_name_cont_style, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(&info_title_name_cont_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_cross_place(&info_title_name_cont_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&info_title_name_cont_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_align(&info_title_name_cont_style, LV_ALIGN_CENTER);


    /* 标题右侧设置按钮 */
    lv_style_init(&info_setting_btn_style);
    lv_style_set_size(&info_setting_btn_style, 25, 24);
    lv_style_set_align(&info_setting_btn_style, LV_ALIGN_RIGHT_MID);
    lv_style_set_translate_x(&info_setting_btn_style, -7);
    lv_style_set_radius(&info_setting_btn_style, 6);
    lv_style_set_bg_color(&info_setting_btn_style, COLOR_FFFFFF);
    lv_style_set_bg_opa(&info_setting_btn_style, LV_OPA_COVER);
    lv_style_set_border_color(&info_setting_btn_style, COLOR_7F7F7F);
    lv_style_set_border_opa(&info_setting_btn_style, LV_OPA_COVER);
    lv_style_set_border_width(&info_setting_btn_style, 1);

    lv_style_init(&info_setting_img_style);
    lv_style_set_image_recolor(&info_setting_img_style, COLOR_262626);
    lv_style_set_image_recolor_opa(&info_setting_img_style,LV_OPA_COVER);
    lv_style_set_align(&info_setting_img_style, LV_ALIGN_CENTER);

    /* 内容区外层 cont：白底 + 上边框 + 内边距 */
    lv_style_init(&info_content_cont_style);
    lv_style_set_bg_color(&info_content_cont_style, COLOR_FFFFFF);
    lv_style_set_bg_opa(&info_content_cont_style, LV_OPA_COVER);
    lv_style_set_pad_left(&info_content_cont_style, 15);
    lv_style_set_pad_right(&info_content_cont_style, 15);
    lv_style_set_pad_bottom(&info_content_cont_style, 10);
    lv_style_set_pad_top(&info_content_cont_style, 0);
    lv_style_set_border_color(&info_content_cont_style, COLOR_CCCCCC);
    lv_style_set_border_opa(&info_content_cont_style, LV_OPA_COVER);
    lv_style_set_border_width(&info_content_cont_style, 1);
    lv_style_set_border_side(&info_content_cont_style, LV_BORDER_SIDE_TOP);
    lv_style_set_margin_all(&info_content_cont_style, 0);
    lv_style_set_align(&info_content_cont_style, LV_ALIGN_TOP_MID);
    lv_style_set_translate_y(&info_content_cont_style, 37);

    /* 3 列 grid 文本区 */
    lv_style_init(&info_info_grid_style);
    lv_style_set_size(&info_info_grid_style, lv_pct(100), 172);
        lv_style_set_pad_all(&info_info_grid_style, 0);
    lv_style_set_margin_all(&info_info_grid_style, 0);
    lv_style_set_bg_opa(&info_info_grid_style, LV_OPA_TRANSP);
    lv_style_set_border_opa(&info_info_grid_style, LV_OPA_TRANSP);
    lv_style_set_border_width(&info_info_grid_style, 0);
    lv_style_set_align(&info_info_grid_style, LV_ALIGN_TOP_LEFT);
    lv_style_set_translate_y(&info_info_grid_style, 5);

    /* info 行文字：统一字体 */
    lv_style_init(&info_label_style);
    lv_style_set_text_font(&info_label_style, &font_isdtyahei_18_2);

    /* 图表占位容器 */
    lv_style_init(&info_chart_placeholder_style);
    lv_style_set_size(&info_chart_placeholder_style, lv_pct(100), 50);
    lv_style_set_bg_color(&info_chart_placeholder_style, COLOR_F2F2F2);
    lv_style_set_bg_opa(&info_chart_placeholder_style, LV_OPA_COVER);
    lv_style_set_border_color(&info_chart_placeholder_style, COLOR_CCCCCC);
    lv_style_set_border_opa(&info_chart_placeholder_style, LV_OPA_COVER);
    lv_style_set_border_width(&info_chart_placeholder_style, 1);
    lv_style_set_radius(&info_chart_placeholder_style, 0);

    /* chart 本体：MAIN 部分（尺寸/对齐/背景/线/边框/pad） */
    lv_style_init(&info_chart_main_style);
    lv_style_set_size(&info_chart_main_style, 192, 28);
    lv_style_set_align(&info_chart_main_style, LV_ALIGN_CENTER);
    lv_style_set_bg_opa(&info_chart_main_style, LV_OPA_TRANSP);
    lv_style_set_line_width(&info_chart_main_style, 0);
    lv_style_set_border_width(&info_chart_main_style, 0);
    lv_style_set_pad_all(&info_chart_main_style, 0);

    /* chart INDICATOR：线宽 0 + 尺寸 0 */
    lv_style_init(&info_chart_indicator_style);
    lv_style_set_line_width(&info_chart_indicator_style, 0);
    lv_style_set_size(&info_chart_indicator_style, 0, 0);

    /* chart SCROLLBAR：线宽 0 */
    lv_style_init(&info_chart_scrollbar_style);
    lv_style_set_line_width(&info_chart_scrollbar_style, 0);

    /* chart ITEMS：线端圆角 */
    lv_style_init(&info_chart_items_style);
    lv_style_set_line_rounded(&info_chart_items_style, true);
}


 lv_style_t app_title_row_base_style;
/* menu_panel 专属 */
 lv_style_t menu_card_style;
 lv_style_t menu_title_row_style;
 lv_style_t menu_title_icon_style;
 lv_style_t menu_title_label_style;
 lv_style_t menu_scroll_list_style;
 lv_style_t menu_sub_list_style;
 lv_style_t menu_row_cont_style;
 lv_style_t menu_sub_btn_style;

static void menu_style_init(void)
{

    /* ===== 与 info_panel 共用：标题行底色 ===== */
    lv_style_init(&app_title_row_base_style);
    lv_style_set_size(&app_title_row_base_style, lv_pct(100), 37);
    lv_style_set_bg_color(&app_title_row_base_style, COLOR_F2F2F2);
    lv_style_set_bg_opa(&app_title_row_base_style, LV_OPA_COVER);

    /* ===== menu card：size/margin/align ===== */
    lv_style_init(&menu_card_style);
    lv_style_set_size(&menu_card_style, lv_pct(100), lv_pct(100));
    lv_style_set_margin_all(&menu_card_style, 2);
    lv_style_set_align(&menu_card_style, LV_ALIGN_CENTER);

    /* ===== menu 标题行：底部 1px 分隔线 + flex ===== */
    lv_style_init(&menu_title_row_style);
    lv_style_set_border_color(&menu_title_row_style, COLOR_999999);
    lv_style_set_border_opa(&menu_title_row_style, LV_OPA_COVER);
    lv_style_set_border_width(&menu_title_row_style, 1);
    lv_style_set_border_side(&menu_title_row_style, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_flex_flow(&menu_title_row_style, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(&menu_title_row_style, LV_FLEX_ALIGN_START);
    lv_style_set_flex_cross_place(&menu_title_row_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&menu_title_row_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_left(&menu_title_row_style, 7);
    lv_style_set_pad_right(&menu_title_row_style, 35);
    lv_style_set_align(&menu_title_row_style, LV_ALIGN_TOP_MID);

    /* ===== menu 标题图标：仅 translate ===== */
    lv_style_init(&menu_title_icon_style);
    lv_style_set_translate_x(&menu_title_icon_style, -7);

    /* ===== menu 标题文本 ===== */
    lv_style_init(&menu_title_label_style);
    lv_style_set_flex_grow(&menu_title_label_style, 1);
    lv_style_set_text_font(&menu_title_label_style, &font_isdt_c8pro_18_2);
    lv_style_set_text_align(&menu_title_label_style, LV_TEXT_ALIGN_CENTER);

    /* ===== menu 滚动列表 ===== */
    lv_style_init(&menu_scroll_list_style);
    lv_style_set_size(&menu_scroll_list_style, lv_pct(100), 0);  // 高由 create 设
    lv_style_set_bg_opa(&menu_scroll_list_style, LV_OPA_TRANSP);
    lv_style_set_clip_corner(&menu_scroll_list_style, true);
    lv_style_set_pad_bottom(&menu_scroll_list_style, 4);
    lv_style_set_pad_row(&menu_scroll_list_style, 0);
    lv_style_set_flex_flow(&menu_scroll_list_style, LV_FLEX_FLOW_COLUMN);
    lv_style_set_flex_main_place(&menu_scroll_list_style, LV_FLEX_ALIGN_START);
    lv_style_set_flex_cross_place(&menu_scroll_list_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&menu_scroll_list_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_align(&menu_scroll_list_style, LV_ALIGN_TOP_MID);

    /* ===== menu 子列表 ===== */
    lv_style_init(&menu_sub_list_style);
    lv_style_set_size(&menu_sub_list_style, 123, lv_pct(100));
    lv_style_set_align(&menu_sub_list_style, LV_ALIGN_TOP_RIGHT);
    lv_style_set_bg_color(&menu_sub_list_style, COLOR_D9D9D9);
    lv_style_set_bg_opa(&menu_sub_list_style, LV_OPA_COVER);
    lv_style_set_border_width(&menu_sub_list_style, 4);
    lv_style_set_border_color(&menu_sub_list_style, COLOR_D9D9D9);
    lv_style_set_border_opa(&menu_sub_list_style, LV_OPA_COVER);
    lv_style_set_radius(&menu_sub_list_style, 10);
    lv_style_set_pad_row(&menu_sub_list_style, 0);
    lv_style_set_flex_flow(&menu_sub_list_style, LV_FLEX_FLOW_COLUMN);
    lv_style_set_flex_main_place(&menu_sub_list_style, LV_FLEX_ALIGN_START);
    lv_style_set_flex_cross_place(&menu_sub_list_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&menu_sub_list_style, LV_FLEX_ALIGN_CENTER);

    /* ===== menu 行容器 ===== */
    lv_style_init(&menu_row_cont_style);
    lv_style_set_size(&menu_row_cont_style, lv_pct(100), 41);
    lv_style_set_bg_opa(&menu_row_cont_style, LV_OPA_TRANSP);
    lv_style_set_flex_flow(&menu_row_cont_style, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(&menu_row_cont_style, LV_FLEX_ALIGN_START);
    lv_style_set_flex_cross_place(&menu_row_cont_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&menu_row_cont_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_left(&menu_row_cont_style, 0);
    lv_style_set_pad_right(&menu_row_cont_style, 10);
    lv_style_set_pad_column(&menu_row_cont_style, 0);

    /* ===== menu 子项按钮 ===== */
    lv_style_init(&menu_sub_btn_style);
    lv_style_set_size(&menu_sub_btn_style, lv_pct(100), 40);
    lv_style_set_radius(&menu_sub_btn_style, 10);
    lv_style_set_flex_flow(&menu_sub_btn_style, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(&menu_sub_btn_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_cross_place(&menu_sub_btn_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&menu_sub_btn_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_text_font(&menu_sub_btn_style, &font_isdt_c8pro_18_2);
    lv_style_set_text_align(&menu_sub_btn_style, LV_TEXT_ALIGN_CENTER);
}

/* task_panel 专属 */
 lv_style_t task_root_style;
 lv_style_t task_bar_bg_style;
 lv_style_t task_bar_row_ver_style;
 lv_style_t task_bar_row_hor_style;
 lv_style_t task_bar_item_style;
 lv_style_t task_title_row_style;
 lv_style_t task_title_icon_style;
 lv_style_t task_title_label_style;
 lv_style_t task_row_icon_style;
 lv_style_t task_row_title_label_style;
 lv_style_t task_row_value_label_style;
 lv_style_t task_row_arrow_style;
 lv_style_t task_spacer_style;

 /* ---------- roller 后缀文本标签样式 ---------- */
 lv_style_t style_roller_label_white;
 lv_style_t style_roller_label_black;

static void task_style_init(void)
{
    /* 根面板：透明 + pad 2 + 禁滚动；pivot 留 create */
    lv_style_init(&task_root_style);
    lv_style_set_size(&task_root_style, lv_pct(100), lv_pct(100));
    lv_style_set_bg_color(&task_root_style, COLOR_CLEAR);
    lv_style_set_bg_opa(&task_root_style, LV_OPA_TRANSP);
    lv_style_set_pad_all(&task_root_style, 2);
    lv_style_set_align(&task_root_style, LV_ALIGN_CENTER);

    // /* 黑色遮底：只放颜色，size/align 依赖 layout 留 create */ 
    // lv_style_init(&task_bar_bg_style);
    // lv_style_set_bg_color(&task_bar_bg_style, COLOR_000000);
    // lv_style_set_bg_opa(&task_bar_bg_style, LV_OPA_COVER);

    /* bar_row VER */
    lv_style_init(&task_bar_row_ver_style);
    lv_style_set_size(&task_bar_row_ver_style, 320 - 2 * 2, 2);
    lv_style_set_align(&task_bar_row_ver_style, LV_ALIGN_TOP_MID);
    lv_style_set_bg_opa(&task_bar_row_ver_style, LV_OPA_TRANSP);
    lv_style_set_pad_column(&task_bar_row_ver_style, 40);
    lv_style_set_pad_row(&task_bar_row_ver_style, 0);
    lv_style_set_pad_left(&task_bar_row_ver_style, 18);
    lv_style_set_pad_right(&task_bar_row_ver_style, 18);
    lv_style_set_pad_top(&task_bar_row_ver_style, 0);
    lv_style_set_pad_bottom(&task_bar_row_ver_style, 0);

    /* bar_row HOR */
    lv_style_init(&task_bar_row_hor_style);
    lv_style_set_size(&task_bar_row_hor_style, 2, 236);
    lv_style_set_align(&task_bar_row_hor_style, LV_ALIGN_RIGHT_MID);
    lv_style_set_bg_opa(&task_bar_row_hor_style, LV_OPA_TRANSP);
    lv_style_set_pad_column(&task_bar_row_hor_style, 0);
    lv_style_set_pad_row(&task_bar_row_hor_style, 32);
    lv_style_set_pad_left(&task_bar_row_hor_style, 0);
    lv_style_set_pad_right(&task_bar_row_hor_style, 0);
    lv_style_set_pad_top(&task_bar_row_hor_style, 14);
    lv_style_set_pad_bottom(&task_bar_row_hor_style, 68);

    /* bar_row 内格子：只放公共，bg_color 动态 */
    lv_style_init(&task_bar_item_style);
    lv_style_set_bg_opa(&task_bar_item_style, LV_OPA_COVER);

    /* 标题行：公共底色之外补 flex/pad/align */
    lv_style_init(&task_title_row_style);
    lv_style_set_flex_flow(&task_title_row_style, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(&task_title_row_style, LV_FLEX_ALIGN_START);
    lv_style_set_flex_cross_place(&task_title_row_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&task_title_row_style, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_left(&task_title_row_style, 7);
    lv_style_set_pad_right(&task_title_row_style, 35);
    lv_style_set_align(&task_title_row_style, LV_ALIGN_TOP_MID);

    /* 标题图标：recolor + translate；pad 用公共 app_title_icon_base_style */
    lv_style_init(&task_title_icon_style);
    lv_style_set_image_recolor(&task_title_icon_style, COLOR_808080);
    lv_style_set_image_recolor_opa(&task_title_icon_style, LV_OPA_COVER);
    lv_style_set_translate_x(&task_title_icon_style, -7);

    /* 标题文本：颜色/字体/居中/pad；flex_grow 留 create 更灵活 */
    lv_style_init(&task_title_label_style);
    lv_style_set_text_color(&task_title_label_style, COLOR_333333);
    lv_style_set_text_font(&task_title_label_style, &font_isdt_c8pro_18_2);
    lv_style_set_text_align(&task_title_label_style, LV_TEXT_ALIGN_CENTER);
    lv_style_set_pad_right(&task_title_label_style, 23);
    lv_style_set_flex_grow(&task_title_label_style, 1);

    /* 行图标：recolor + margin */
    lv_style_init(&task_row_icon_style);
    lv_style_set_image_recolor(&task_row_icon_style, COLOR_4D4D4D);
    lv_style_set_image_recolor_opa(&task_row_icon_style, LV_OPA_COVER);
    lv_style_set_margin_right(&task_row_icon_style, 15);

    /* 行标题文本 */
    lv_style_init(&task_row_title_label_style);
    lv_style_set_text_color(&task_row_title_label_style, COLOR_4D4D4D);
    lv_style_set_text_font(&task_row_title_label_style, &font_isdt_c8pro_18_2);
    lv_style_set_flex_grow(&task_row_title_label_style, 1);

    /* 行值文本 */
    lv_style_init(&task_row_value_label_style);
    lv_style_set_text_color(&task_row_value_label_style, COLOR_000000);
    lv_style_set_text_font(&task_row_value_label_style, &font_isdt_c8pro_18_2);
    lv_style_set_margin_right(&task_row_value_label_style, 9);

    /* 右箭头 */
    // lv_style_init(&task_row_arrow_style);
    // lv_style_set_image_recolor(&task_row_arrow_style, COLOR_000000);
    // lv_style_set_image_recolor_opa(&task_row_arrow_style, LV_OPA_COVER);

    /* spacer：只放颜色，高度/flag 留 create */
    lv_style_init(&task_spacer_style);
    lv_style_set_bg_color(&task_spacer_style, COLOR_D9D9D9);
    lv_style_set_bg_opa(&task_spacer_style, LV_OPA_COVER);

    lv_style_init(&style_roller_label_white);
    lv_style_set_text_font(&style_roller_label_white, &font_isdt_c8pro_18_2);
    lv_style_set_text_align(&style_roller_label_white, LV_TEXT_ALIGN_CENTER);
    lv_style_set_text_color(&style_roller_label_white, COLOR_FFFFFF);
    lv_style_set_border_width(&style_roller_label_white, 0);

    lv_style_init(&style_roller_label_black);
    lv_style_set_text_font(&style_roller_label_black, &font_isdt_c8pro_18_2);
    lv_style_set_text_align(&style_roller_label_black, LV_TEXT_ALIGN_CENTER);
    lv_style_set_text_color(&style_roller_label_black, COLOR_000000);
    lv_style_set_border_width(&style_roller_label_black, 0);

}

static lv_style_t menu_tab_mask_style;
static lv_style_t menu_tab_bg_style;
static lv_style_t menu_tab_item_style;
static lv_style_t menu_tab_item_pressed_style;

static void menu_tab_static_styles_init(void)
{
    // /* menu_tab_mask：透明遮罩 */
    // lv_style_init(&menu_tab_mask_style);
    // lv_style_set_bg_opa(&menu_tab_mask_style, LV_OPA_TRANSP);

    /* menu_tab_bg：白色圆角背景，内边距 2，行间距 0 */
    lv_style_init(&menu_tab_bg_style);
    lv_style_set_radius(&menu_tab_bg_style, 10);
    lv_style_set_bg_color(&menu_tab_bg_style, lv_color_hex(0xFFFFFF));
    lv_style_set_pad_all(&menu_tab_bg_style, 2);
    lv_style_set_pad_row(&menu_tab_bg_style, 0);

    /* item：圆角 10、边框宽 2、边框不透明 */
    lv_style_init(&menu_tab_item_style);
    lv_style_set_radius(&menu_tab_item_style, 10);
    lv_style_set_border_width(&menu_tab_item_style, 2);
    lv_style_set_border_opa(&menu_tab_item_style, LV_OPA_COVER);

    lv_style_set_bg_color(&menu_tab_item_style, lv_color_hex(0xFFFFFF));
    lv_style_set_border_color(&menu_tab_item_style, lv_color_hex(0xFFFFFF));

    /* item 按下态：非当前 TAB_SCREEN 项使用 */
    lv_style_init(&menu_tab_item_pressed_style);
    lv_style_set_border_color(&menu_tab_item_pressed_style, lv_color_hex(0x000000));
    lv_style_set_bg_color(&menu_tab_item_pressed_style, lv_color_hex(0xCCCCCC));
}

/* ---------- 通用 ---------- */
 lv_style_t style_transparent_cont;          // 透明容器
 lv_style_t style_transform_pivot_center;    // transform 中心点

/* ---------- build_batt ---------- */
 lv_style_t style_batt_body_struct;
 lv_style_t style_batt_terminal_pressed_ver;
 lv_style_t style_batt_terminal_pressed_hor;
 lv_style_t style_batt_body_pressed_ver;
 lv_style_t style_batt_body_pressed_hor;
 lv_style_t style_batt_arc_main;
 lv_style_t style_batt_arc_indicator_width;  // 颜色 C_BATT_STANBY 动态，不放入
 lv_style_t style_workstatus_img;
 lv_style_t style_batt_text_label;
 lv_style_t style_setting_img;
 lv_style_t style_setting_img_pressed;

/* ---------- update_batt_com_panel_layout ---------- */
 lv_style_t style_batt_com_light;
 lv_style_t style_small_batt_bg;
 lv_style_t style_small_batt_bg_pad_ver;
 lv_style_t style_small_batt_bg_pad_hor;

/* ---------- build_signal_indicator_bg ---------- */
 lv_style_t style_signal_item;
 lv_style_t style_signal_img;
 lv_style_t style_signal_line_ver;
 lv_style_t style_signal_line_hor;

/* ---------- build_toolbar / ui_charger_create ---------- */
 lv_style_t style_menu_btn;
 lv_style_t style_menu_btn_pressed;
 lv_style_t style_menu_img;
 lv_style_t style_batt_com_panel;
 lv_style_t style_signal_indicator_bg;
 lv_style_t style_bottom_panel;

static void extracted_styles_init(void)
{
    /* 透明容器：bg CLEAR + 全透明 */
    lv_style_init(&style_transparent_cont);
    lv_style_set_bg_color(&style_transparent_cont, COLOR_CLEAR);
    lv_style_set_bg_opa(&style_transparent_cont, LV_OPA_TRANSP);

    /* transform 中心点：batt_terminal / batt_body / setting_img 共用 */
    lv_style_init(&style_transform_pivot_center);
    lv_style_set_transform_pivot_x(&style_transform_pivot_center, lv_pct(50));
    lv_style_set_transform_pivot_y(&style_transform_pivot_center, lv_pct(50));

    /* batt_body 结构样式：背景 262626、边框宽/不透明；边框颜色动态，不放入 */
    lv_style_init(&style_batt_body_struct);
    lv_style_set_bg_color(&style_batt_body_struct, lv_color_hex(0x262626));
    lv_style_set_border_width(&style_batt_body_struct, 1);
    lv_style_set_border_opa(&style_batt_body_struct, LV_OPA_COVER);

    /* batt_terminal 按下放大：竖向 / 横向 */
    lv_style_init(&style_batt_terminal_pressed_ver);
    lv_style_set_transform_scale_x(&style_batt_terminal_pressed_ver, 269);
    lv_style_set_transform_scale_y(&style_batt_terminal_pressed_ver, 307);

    lv_style_init(&style_batt_terminal_pressed_hor);
    lv_style_set_transform_scale_x(&style_batt_terminal_pressed_hor, 282);
    lv_style_set_transform_scale_y(&style_batt_terminal_pressed_hor, 264);

    /* batt_body 按下放大：竖向 / 横向 */
    lv_style_init(&style_batt_body_pressed_ver);
    lv_style_set_transform_scale_x(&style_batt_body_pressed_ver, 263);
    lv_style_set_transform_scale_y(&style_batt_body_pressed_ver, 259);

    lv_style_init(&style_batt_body_pressed_hor);
    lv_style_set_transform_scale_x(&style_batt_body_pressed_hor, 258);
    lv_style_set_transform_scale_y(&style_batt_body_pressed_hor, 262);

    /* arc MAIN：背景弧宽/颜色/不透明 */
    lv_style_init(&style_batt_arc_main);
    lv_style_set_arc_width(&style_batt_arc_main, 2);
    lv_style_set_arc_color(&style_batt_arc_main, lv_color_hex(0x0D0D0D));
    lv_style_set_arc_opa(&style_batt_arc_main, LV_OPA_COVER);

    /* arc INDICATOR：只提取宽度；颜色 C_BATT_STANBY 由状态更新动态控制 */
    lv_style_init(&style_batt_arc_indicator_width);
    lv_style_set_arc_width(&style_batt_arc_indicator_width, 2);

    /* workstatus 图片着色 */ 
    // lv_style_init(&style_workstatus_img);
    // lv_style_set_image_recolor(&style_workstatus_img, lv_color_hex(0x000000));
    // lv_style_set_image_recolor_opa(&style_workstatus_img, LV_OPA_COVER);

    /* batt 文本标签：白字 + 字体 */
    lv_style_init(&style_batt_text_label);
    lv_style_set_text_color(&style_batt_text_label, lv_color_hex(0xFFFFFF));
    lv_style_set_text_font(&style_batt_text_label, &font_fsex300_16_2);

    /* setting 图片默认着色 */
    lv_style_init(&style_setting_img);
    lv_style_set_image_recolor(&style_setting_img, lv_color_hex(0x0D0D0D));
    lv_style_set_image_recolor_opa(&style_setting_img, LV_OPA_COVER);

    /* setting 图片按下放大 */
    lv_style_init(&style_setting_img_pressed);
    lv_style_set_transform_scale_x(&style_setting_img_pressed, 300);
    lv_style_set_transform_scale_y(&style_setting_img_pressed, 307);

    /* batt_coms[].light：黑底、圆角 5 */
    lv_style_init(&style_batt_com_light);
    lv_style_set_bg_color(&style_batt_com_light, lv_color_hex(0x000000));
    lv_style_set_radius(&style_batt_com_light, 5);

    /* small_batt_bg：黑底、内边距 2 */
    lv_style_init(&style_small_batt_bg);
    lv_style_set_bg_color(&style_small_batt_bg, lv_color_hex(0x000000));
    lv_style_set_pad_all(&style_small_batt_bg, 2);

    /* small_batt_bg 行列间距：竖向 / 横向 */
    lv_style_init(&style_small_batt_bg_pad_ver);
    lv_style_set_pad_column(&style_small_batt_bg_pad_ver, 2);
    lv_style_set_pad_row(&style_small_batt_bg_pad_ver, 0);

    lv_style_init(&style_small_batt_bg_pad_hor);
    lv_style_set_pad_column(&style_small_batt_bg_pad_hor, 0);
    lv_style_set_pad_row(&style_small_batt_bg_pad_hor, 2);

    /* 信号指示 item：1A1A1A + 圆角 5 */
    lv_style_init(&style_signal_item);
    lv_style_set_bg_color(&style_signal_item, lv_color_hex(0x1A1A1A));
    lv_style_set_radius(&style_signal_item, 5);

    /* 信号图标着色 */
    lv_style_init(&style_signal_img);
    lv_style_set_image_recolor_opa(&style_signal_img, LV_OPA_COVER);
    lv_style_set_image_recolor(&style_signal_img, lv_color_hex(0x4D4D4D));

    /* 信号横线：颜色 4D4D4D；圆角随 slave_device_count 分两套 */
    lv_style_init(&style_signal_line_ver);
    lv_style_set_bg_color(&style_signal_line_ver, lv_color_hex(0x4D4D4D));
    lv_style_set_radius(&style_signal_line_ver, 2);

    lv_style_init(&style_signal_line_hor);
    lv_style_set_bg_color(&style_signal_line_hor, lv_color_hex(0x4D4D4D));
    lv_style_set_radius(&style_signal_line_hor, 1);

    // /* menu_btn：默认 F2F2F2，按下 C_BOTTOM_PANEL */
    // lv_style_init(&style_menu_btn);
    // lv_style_set_bg_color(&style_menu_btn, lv_color_hex(0xF2F2F2));

    lv_style_init(&style_menu_btn_pressed);
    lv_style_set_bg_color(&style_menu_btn_pressed, COLOR_CCCCCC);

    /* menu_img 着色 */
    lv_style_init(&style_menu_img);
    lv_style_set_image_recolor_opa(&style_menu_img, LV_OPA_COVER);
    lv_style_set_image_recolor(&style_menu_img, lv_color_hex(0x000000));

    /* batt_com_panel：黑底、pad_all 3、pad_column BATT_PANEL_PAD */
    lv_style_init(&style_batt_com_panel);
    lv_style_set_bg_color(&style_batt_com_panel, lv_color_hex(0x000000));
    lv_style_set_pad_all(&style_batt_com_panel, 3);
    lv_style_set_pad_column(&style_batt_com_panel, 4);

    /* signal_indicator_bg：透明 + 左右 pad */
    lv_style_init(&style_signal_indicator_bg);
    lv_style_set_bg_color(&style_signal_indicator_bg, COLOR_CLEAR);
    lv_style_set_bg_opa(&style_signal_indicator_bg, LV_OPA_TRANSP);
    lv_style_set_pad_left(&style_signal_indicator_bg, 2);
    lv_style_set_pad_right(&style_signal_indicator_bg, 3);

    /* bottom_panel：F2F2F2 */
    lv_style_init(&style_bottom_panel);
    lv_style_set_bg_color(&style_bottom_panel, lv_color_hex(0xF2F2F2));
}

lv_style_t* get_bg_style(void)
{
    return &bg_style; // 返回样式地址给外部
}
static void init_style(){
    lv_style_init(&bg_style);
    lv_style_set_bg_color(&bg_style, lv_color_hex(0x000000));
    lv_style_set_border_opa(&bg_style, LV_OPA_TRANSP); //边框透明
    lv_style_set_border_width(&bg_style,0);
    lv_style_set_radius(&bg_style, 0);//圆角为0
    lv_style_set_pad_all(&bg_style, 0);//内边距为0
    lv_style_set_margin_all(&bg_style, 0);

    info_style_init();
    menu_style_init();
    task_style_init();
    menu_tab_static_styles_init();
    extracted_styles_init();
}


/* ------------------------------------------------------------------ */
/* data                                                          */
/* ------------------------------------------------------------------ */


static void reset_line_chart_data(int battI)
{
    if (battI < 0 || battI >= MAX_BATT_TOTAL_COUNT) return;
    for(int i =0;i<sizeof(g_batt_data[battI].line_chart_data)/sizeof(g_batt_data[battI].line_chart_data[0]);i++)
    {
        g_batt_data[battI].line_chart_data[i] = INT32_MIN;
    }
}


static void init_data()
{
    batt_data_t data0 = {
        .TaskState = tsActivateChging,
        .BatteryLoad = 1,
        .work_status = ttCharge,
        .batt_type = btLiHv,
        .value_percent = 59,
        .value_mah = 999,       
        .value_Ohms = 56,
        .value_tempc = 45,
        .value_tempf = 100,
        .value_mWh = 999,
        .vol_mv = 4200,
        .cur_ma = 1010,
        .time_s = 3665, 
    };
    g_batt_data[0] = data0;

    // batt_data_t data1 = {
    //     .TaskState = tsActivateChging,
    //     .BatteryLoad = 1,
    //     .work_status = ttCycle,
    //     .batt_type = btLiHv,
    //     .value_percent = 50,
    //     .value_mah = 999,       
    //     .value_Ohms = 56,
    //     .value_tempc = 45,
    //     .value_tempf = 100,
    //     .value_mWh = 999,
    //     .vol_mv = 4200,
    //     .cur_ma = 1010,
    //     .time_s = 3665, 
    // };
    // g_batt_data[1] = data1;

    batt_data_t data2 = {
        .TaskState = tsStandby,
        .BatteryLoad = 1,
        .work_status = 3,
        .batt_type = 2,
        .value_percent = 110,
        .value_mah = 999,       
        .value_Ohms = 56,
        .value_tempc = 45,
        .value_tempf = 100,
        .value_mWh = 999,
        .vol_mv = 4200,
        .cur_ma = 1010,
        .time_s = 3665, 
    };
    g_batt_data[2] = data2;

    
    // batt_data_t data3 = {
    //     .TaskState = 1,
    //     .BatteryLoad = 1,
    //     .work_status = 3,
    //     .batt_type = 5,
    //     .value_percent = 100,
    //     .value_mah = 999,       
    //     .value_Ohms = 56,
    //     .value_tempc = 45,
    //     .value_tempf = 100,
    //     .value_mWh = 999,
    //     .vol_mv = 4200,
    //     .cur_ma = 1010,
    //     .time_s = 3665, 
    // };
    // g_batt_data[3] = data3;

    batt_data_t data10 = {
        .TaskState = tsActivateChging,
        .BatteryLoad = 1,
        .work_status = ttCycle,
        .batt_type = btLiFe,
        .value_percent = 110,
        .value_mah = 999,       
        .value_Ohms = 56,
        .value_tempc = 45,
        .value_tempf = 100,
        .value_mWh = 999,
        .vol_mv = 4200,
        .cur_ma = 1010,
        .time_s = 3665, 
    };
    g_batt_data[10] = data10;

    // batt_data_t data11 = {
    //     .TaskState = 1,
    //     .BatteryLoad = 1,
    //     .work_status = 3,
    //     .batt_type = 4,
    //     .value_percent = 110,
    //     .value_mah = 999,       
    //     .value_Ohms = 56,
    //     .value_tempc = 45,
    //     .value_tempf = 100,
    //     .value_mWh = 999,
    //     .vol_mv = 4200,
    //     .cur_ma = 1010,
    //     .time_s = 3665, 
    // };
    // g_batt_data[11] = data11;

}


/* ------------------------------------------------------------------ */
/* menu  tab                                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief 更改图像与文本
 * @param tab_idx 菜单栏索引
 */
static void update_tab_img_text(int tab_idx)
{
    if (tab_idx > TAB_COUNT - 1) return;
    const lv_image_dsc_t* new_img = com_panel_cfg.menu_tab_datas[tab_idx] == 0 ? menu_tab_btns[tab_idx].main_img : menu_tab_btns[tab_idx].selected_img;
    int32_t new_text = com_panel_cfg.menu_tab_datas[tab_idx] == 0 ? menu_tab_btns[tab_idx].main_text : menu_tab_btns[tab_idx].selected_text;
    if (menu_tab_icon[tab_idx])   lv_image_set_src(menu_tab_icon[tab_idx],new_img);
    if (menu_tab_label[tab_idx])  lv_label_set_text(menu_tab_label[tab_idx], GetLanguageString(new_text));

    // if ( GetCurrentLanguage() == LANGUAGE_GER || GetCurrentLanguage() == LANGUAGE_FRE){
    //     if ((tab_idx == TAB_SCREEN && com_panel_cfg.menu_tab_datas[TAB_SCREEN] == 0) 
    //     || (tab_idx == TAB_PLAY && com_panel_cfg.menu_tab_datas[TAB_PLAY] == 1) || tab_idx == TAB_MENU)
    //     {
    //         lv_obj_set_style_translate_y(menu_tab_label[tab_idx], -10, 0);
    //     }else{
    //         lv_obj_set_style_translate_y(menu_tab_label[tab_idx], 0, 0);
    //     }
    // }

    // if ( GetCurrentLanguage() == LANGUAGE_SPA){
    //     if ((tab_idx == TAB_SCREEN && com_panel_cfg.menu_tab_datas[TAB_SCREEN] == 0) || tab_idx == TAB_MENU)
    //     {
    //         lv_obj_set_style_translate_y(menu_tab_label[tab_idx], -10, 0);
    //     }else{
    //         lv_obj_set_style_translate_y(menu_tab_label[tab_idx], 0, 0);
    //     }
    // }

    // if ( GetCurrentLanguage() == LANGUAGE_RUS){
    //     if ((tab_idx == TAB_PLAY && com_panel_cfg.menu_tab_datas[TAB_PLAY] == 1) || tab_idx == TAB_SCREEN)
    //     {
    //         lv_obj_set_style_translate_y(menu_tab_label[tab_idx], -10, 0);
    //     }else{
    //         lv_obj_set_style_translate_y(menu_tab_label[tab_idx], 0, 0);
    //     }
    // }    

}

/**
 * @brief 更改图像与文本的背景色
 * @param item     整体对象
 * @param menu_idx 菜单栏索引
 */
static void update_tab_color(lv_obj_t *item, int menu_idx)
{
    if (com_panel_cfg.menu_tab_datas[TAB_SCREEN] == 1) 
    {
        if (menu_idx != TAB_SCREEN)
            lv_obj_remove_flag(item, LV_OBJ_FLAG_CLICKABLE);

        lv_color_t  special =  menu_idx != TAB_SCREEN ? COLOR_999999 : COLOR_FFFFFF;
        lv_obj_set_style_image_recolor(menu_tab_icon[menu_idx], special, 0);
        lv_obj_set_style_text_color(menu_tab_label[menu_idx], special, 0);

        // if (menu_idx == TAB_MENU)
        //     lv_obj_set_style_border_color(lv_obj_get_child(menu_tab_bg, TAB_MENU), COLOR_999999, 0);
        
        if (menu_idx == TAB_SCREEN)
            lv_obj_set_style_bg_color(item, COLOR_FF0000, 0);

    }else{
        if (menu_idx != TAB_SCREEN)
            lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);

        lv_obj_set_style_image_recolor(menu_tab_icon[menu_idx], COLOR_000000, 0);
        lv_obj_set_style_text_color(menu_tab_label[menu_idx], COLOR_000000, 0);

        // if (menu_idx == TAB_MENU)
        //     lv_obj_set_style_border_color(lv_obj_get_child(menu_tab_bg, TAB_MENU), COLOR_000000, 0);

        if (menu_idx == TAB_SCREEN)
            lv_obj_set_style_bg_color(item, COLOR_FFFFFF, 0);

    }   
}


static void menu_tab_click_cb(lv_event_t *e)
{
    lv_obj_t* current_obj = lv_event_get_target(e);
    int tab_idx = (int)(intptr_t)lv_obj_get_user_data(current_obj);
    lv_event_code_t code = lv_event_get_code(e);
    // printf("-》》》 tab_idx=%d %d %d\n", tab_idx, menu_tab_datas[TAB_SCREEN], code);
    
    if (code == LV_EVENT_LONG_PRESSED && tab_idx == TAB_SCREEN)
    {
        //保存数据
        com_panel_cfg.menu_tab_datas[tab_idx] = com_panel_cfg.menu_tab_datas[tab_idx] == 0 ? 1 : 0;
        
        update_tab_img_text(tab_idx);
        for (int menu_idx=0; menu_idx<TAB_COUNT; menu_idx++)
        {
            lv_obj_t* item = lv_obj_get_child(menu_tab_bg, menu_idx);
            update_tab_color(item, menu_idx);
        }
    }
    else if (code == LV_EVENT_CLICKED && tab_idx != TAB_SCREEN && tab_idx != TAB_MENU )
    {
        //保存数据
        com_panel_cfg.menu_tab_datas[tab_idx] = com_panel_cfg.menu_tab_datas[tab_idx] == 0 ? 1 : 0;

        update_tab_img_text(tab_idx);
        
    }else if (code == LV_EVENT_RELEASED && tab_idx == TAB_MENU )
    {
        // printf("switch menu panel \n");
        
        if (menu_tab_mask)
        {
            lv_obj_del(menu_tab_mask);
            menu_tab_mask = NULL;

            menu_tab_bg = NULL;
            for (int i = 0; i < TAB_COUNT; i++) {
                menu_tab_icon[i]  = NULL;
                menu_tab_label[i] = NULL;
            }
        }

        if (batt_panel)
        {
            lv_obj_del(batt_panel);
            batt_panel = NULL;
        }

        menu_items_data[4] = GetCurrentLanguage();
        menu_panel = menu_panel_create(NULL);
        
    }

}


static void close_menu_tab_cb(lv_event_t *e)
{
    printf("close tab\n");
    lv_obj_del(menu_tab_mask);
    menu_tab_mask = NULL;
}



/* ------------------------------------------------------------------ */
/* build panel                                                          */
/* ------------------------------------------------------------------ */


void build_menu_tab_cb(void)
{
    menu_tab_mask = lv_obj_create(lv_scr_act());
    lv_obj_set_size(menu_tab_mask, lv_pct(100), lv_pct(100));
    lv_obj_add_style(menu_tab_mask, get_bg_style(), 0);
    lv_obj_set_style_bg_color(menu_tab_mask, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(menu_tab_mask, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(menu_tab_mask, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(menu_tab_mask, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(menu_tab_mask, close_menu_tab_cb, LV_EVENT_CLICKED, NULL);

    menu_tab_bg = lv_obj_create(menu_tab_mask);
    lv_obj_set_size(menu_tab_bg, 200, lv_pct(100)); //178
    lv_obj_add_style(menu_tab_bg, get_bg_style(), 0);
    lv_obj_set_style_radius(menu_tab_bg, 10, 0);
    lv_obj_set_style_bg_color(menu_tab_bg, COLOR_FFFFFF, 0); 
    lv_obj_align(menu_tab_bg, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_pad_all(menu_tab_bg, 2, 0);
    lv_obj_set_style_pad_row(menu_tab_bg, 0, 0);
    lv_obj_set_grid_dsc_array(menu_tab_bg, get_batt_comp_col_dsc(1), get_batt_comp_col_dsc(4));


    for (int menu_idx=0; menu_idx<TAB_COUNT; menu_idx++)
    {
        lv_obj_t *item = lv_obj_create(menu_tab_bg);
        lv_obj_set_height(item, lv_pct(100));
        lv_obj_add_style(item, get_bg_style(), 0);
        lv_obj_set_style_bg_color(item, COLOR_FFFFFF, 0);
        lv_obj_set_style_radius(item, 10, 0);
        lv_obj_set_style_border_width(item, 2, 0);
        lv_obj_set_style_border_color(item, COLOR_FFFFFF, 0);
        lv_obj_set_style_border_opa(item, LV_OPA_COVER, 0);
        lv_obj_set_grid_cell(item, 
                LV_GRID_ALIGN_STRETCH, 0, 1, 
                LV_GRID_ALIGN_STRETCH, menu_idx, 1);
        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_user_data(item, (void*)(intptr_t)menu_idx);
        lv_obj_add_event_cb(item, menu_tab_click_cb, LV_EVENT_ALL, NULL);
        if (menu_idx != TAB_SCREEN)
        {
            lv_obj_set_style_border_color(item, COLOR_000000, LV_STATE_PRESSED);
            lv_obj_set_style_bg_color(item, COLOR_CCCCCC, LV_STATE_PRESSED);
        }


        // if (menu_idx == TAB_MENU)
        // {
        //     lv_obj_set_style_border_color(item, COLOR_000000, 0);
            // lv_obj_set_style_bg_color(item, COLOR_CCCCCC, LV_STATE_PRESSED);
            // lv_obj_set_style_transform_pivot_x(item, lv_pct(50), 0);   // 注意：状态传 0，即默认
            // lv_obj_set_style_transform_pivot_y(item, lv_pct(50), 0);
            // lv_obj_set_style_transform_scale_x(item, 262, LV_STATE_PRESSED);    //(178/174)*256
            // lv_obj_set_style_transform_scale_y(item, 274, LV_STATE_PRESSED);    //(62/58)*256
        
        // }

        menu_tab_icon[menu_idx] = lv_image_create(menu_tab_mask);  
        lv_image_set_src(menu_tab_icon[menu_idx], menu_tab_btns[menu_idx].main_img);
        lv_obj_set_style_image_recolor_opa(menu_tab_icon[menu_idx], LV_OPA_COVER, 0);
        lv_obj_set_style_image_recolor(menu_tab_icon[menu_idx], COLOR_000000, 0);
        lv_obj_align_to(menu_tab_icon[menu_idx], item, LV_ALIGN_LEFT_MID, 5, 0);//10
        lv_obj_remove_flag(menu_tab_icon[menu_idx], LV_OBJ_FLAG_CLICKABLE);
        
        menu_tab_label[menu_idx] = lv_label_create(menu_tab_mask);
        lv_label_set_text(menu_tab_label[menu_idx], GetLanguageString(menu_tab_btns[menu_idx].main_text));
        lv_obj_set_style_text_font(menu_tab_label[menu_idx], &font_isdt_c8pro_18_2, 0);
        lv_obj_set_style_text_color(menu_tab_label[menu_idx], COLOR_000000, 0);
        lv_obj_align_to(menu_tab_label[menu_idx], item, LV_ALIGN_LEFT_MID, 45, 0);//57
        lv_obj_remove_flag(menu_tab_label[menu_idx], LV_OBJ_FLAG_CLICKABLE);
        // lv_obj_set_width(menu_tab_label[menu_idx], 111);          // 父级宽度178-左边距57-右边距10
        // lv_label_set_long_mode(menu_tab_label[menu_idx], LV_LABEL_LONG_WRAP);
        // lv_obj_set_height(menu_tab_label[menu_idx], LV_SIZE_CONTENT); // 高度自适应

        //根据数据更新
        update_tab_img_text(menu_idx);
        update_tab_color(item, menu_idx);
 

    }

}

void build_info_panel_cb(void){

    printf("build_info_panel_cb \n");

    if (batt_panel)
    {
        lv_obj_del(batt_panel);
        batt_panel = NULL;
    }


    info_panel = info_panel_create(NULL);

}

void build_setting_panel_cb(){

    printf("create task panel \n");

    if (batt_panel)
    {
        lv_obj_del(batt_panel);
        batt_panel = NULL;
    }

    if (info_panel)
    {
        lv_obj_del(info_panel);
        info_panel = NULL;
    }


    task_panel = task_panel_create(NULL);

}

void build_batt_panel_cb(void){

    // printf("current_batt_idx=%d\n", com_panel_cfg.current_batt_idx);

    if (task_panel)
    {
        lv_obj_del(task_panel);
        task_panel = NULL;
    }
    if (info_panel)
    {
        lv_obj_del(info_panel);
        info_panel = NULL;
    }
    if (menu_panel)
    {
        lv_obj_del(menu_panel);
        menu_panel = NULL;
    }

    batt_panel = ui_charger_create(NULL);

}




void page_main_create_v3(void){

    init_style();
    lv_obj_add_style(lv_scr_act(), &bg_style, LV_PART_MAIN);
    lv_obj_remove_flag(lv_scr_act(), LV_OBJ_FLAG_SCROLLABLE);
    
    // printf("Screen W:%ld, H:%ld\n", lv_obj_get_width(lv_scr_act()), lv_obj_get_height(lv_scr_act()));


    
    // init_data();
    batt_panel = ui_charger_create(NULL);

    // //更新指定电池仓布局
    // com_panel_cfg.layouts[1] = LAYOUT_VER;
    // build_batt_panel(com_panel_cfg.layouts[1]);
    // build_batt_in_toolbar(1);

    // //更新电池仓数量
    // g_ui_data.slave_device_count = 3;
    // build_signal_indicator_bg();
    // update_batt_com_panel_layout();

    // // 更新底部 wifi、phone 信号图标
    // update_signal_indicator(1, true);


    // UI_Updata_Timer = lv_timer_create(UI_Data_Updata,500,NULL);

}


static void UI_Data_Updata(lv_timer_t * timer)
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int ui_batt_idx = com_panel_cfg.current_batt_idx - (com_panel_cfg.selected * MAX_BATT_CNT_IN_COM) - (g_current_layout == LAYOUT_VER ? 0 : 4);
    int current_selected_bar_idx = g_current_layout == LAYOUT_VER ? ui_batt_idx : ui_batt_idx+4;

    //遍历获取电池数据
    for(uint8_t i=0;i<get_slave_device_count();i++)
    {
        for(uint8_t j=0;j<MAX_BATT_CNT_IN_COM;j++)
        {
            ChannelData_t * ChannelData = get_channel_data(i,j);
            // layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];//batt_coms[com_panel_cfg.selected].batt_cont_layout;
            if(ChannelData == NULL) break;
            int battI = GET_BATT_INDEX(i,j);
            if(g_batt_data[battI].TaskState != ChannelData->TaskState)
            {   
                g_batt_data[battI].TaskState = ChannelData->TaskState;
            }
            
            if(g_batt_data[battI].BatteryLoad != ChannelData->bBatteryLoad)
            {
                g_batt_data[battI].BatteryLoad = ChannelData->bBatteryLoad;
                g_batt_data[battI].value_percent = ChannelData->TaskPercent;
                if(ChannelData->bBatteryLoad)
                { 
                    g_batt_data[battI].chg_setting = 1;
                    g_batt_data[battI].work_status = g_batt_data[battI].setting_items[1];
                    if((g_current_layout == LAYOUT_VER && j >= 4) || (g_current_layout == LAYOUT_HOR && j < 4))
                    {
                        // batt_coms[i].batt_cont_layout = j >=4 ? LAYOUT_HOR : LAYOUT_VER;
                        // update_batt_com_layout(i);
                        com_panel_cfg.layouts[i] = j >=4 ? LAYOUT_HOR : LAYOUT_VER;
                        build_batt_panel(com_panel_cfg.layouts[i]);
                        build_batt_in_toolbar(i);
                    }
                }
                else
                {
                    com_panel_cfg.current_batt_idx = battI;
                    update_battery_info_ui();
                    update_battery_ui(1);
                    destroy_info_chart();
                    // update_battery_info_ui(battI);
                    // update_battery_ui(battI,1);
                    // destroy_info_chart(battI);
                    g_batt_data[battI].chg_setting = 0;
                    if(GetChannelSampleCnt(battI) != 0)
                    {
                        reset_line_chart_data(battI);
                        ChannelChartDataProcess(battI,ChannelData->OutputVoltage,1);
                    }    

                    g_batt_data[battI].TaskState = tsStandby;     


                    if(com_panel_cfg.selected == i && current_selected_bar_idx == j)
                    {
                        for(uint8_t k=0;k<MAX_BATT_CNT_IN_COM;k++)
                        {
                            int battI_show = com_panel_cfg.current_batt_idx;//GET_BATT_INDEX(i,k);
                            if(g_batt_data[battI_show].BatteryLoad)
                            {
                                if(info_panel)
                                {
                                    current_selected_bar_idx = k;
                                    update_battery_info_ui();
                                    manage_chart_timer(battI_show);
                                }
                                break;
                            }  
                        }
                    }   
                }
                // update_stanby_batt_workstatus(i,j);
                //  update_stanby_bar_value(i,j); 
                update_batts_color(i, g_current_layout == LAYOUT_VER ? j : j+4);
               
            }
            if(ChannelData->bBatteryLoad && ChannelData->TaskState >= tsStandby && g_batt_data[battI].BatteryLoad)
            {
                g_batt_data[battI].work_status = ChannelData->TaskContent.Task;
                g_batt_data[battI].value_percent = ChannelData->TaskPercent;
                g_batt_data[battI].vol_mv = ChannelData->OutputVoltage;
                if(ChannelData->TaskState <= tsTrickleChging)
                    g_batt_data[battI].cur_ma = ChannelData->OutputCurrent;
                else if(ChannelData->TaskState <= tsConstVolDischging)
                    g_batt_data[battI].cur_ma = -ChannelData->OutputCurrent;
                g_batt_data[battI].time_s = ChannelData->TaskConsumingTime / 1000;
                g_batt_data[battI].value_mah = ChannelData->TaskCapacity;
                g_batt_data[battI].value_Ohms = ChannelData->Impedance100uOhm / 10;
                g_batt_data[battI].value_tempc = ChannelData->BatteryTemperature;
                g_batt_data[battI].value_tempf = ChannelData->BatteryTemperature * 9 / 5 + 32;
                g_batt_data[battI].value_mWh = ChannelData->TaskEnergy;

                g_batt_data[battI].batt_type = ChannelData->BatteryType;
                if(ChannelData->TaskState > tsStandby && ChannelData->TaskState != tsTrickleChging && ChannelData->TaskState != tsDischargDone)
                    ChannelChartDataProcess(battI,ChannelData->OutputVoltage,0);

                if(com_panel_cfg.selected == i)
                {
                    if(current_selected_bar_idx == j)
                    {
                        if(info_panel && g_info_chart && !info_chart_timer)
                        {
                            manage_chart_timer(battI);
                        }
                        update_battery_info_ui();                      
                    }
                    // update_battery_ui(battI,0);
                    update_battery_ui(0);
                }
                // update_stanby_bar_value(i, j);       
            } 
        }    
    }

    //遍历弹出充电设置
    for(uint8_t i=0;i<g_ui_data.slave_device_count;i++)
    {
        for(uint8_t j=0;j<MAX_BATT_CNT_IN_COM;j++)
        {
            int battI = GET_BATT_INDEX(i,j);
            if(g_batt_data[battI].BatteryLoad && g_batt_data[battI].chg_setting)
            {
                lv_delete_layout(&batt_panel);
                // lv_delete_layout(&stanby_page_layout);
                // lv_delete_layout(&bar_layout);
                if(info_panel)
                {
                    destroy_info_chart();
                    lv_delete_layout(&info_panel);
                }
                
                if(!task_panel)
                {
                    com_panel_cfg.selected = i;
                    current_selected_bar_idx = j;
                    current_selected_taskrow_idx = 0;
                    // setting_page_create(current_selected_bar_idx);
                    build_setting_panel_cb();
                    g_batt_data[battI].chg_setting = 0;
                }
                else
                {
                    if(com_panel_cfg.selected != i || current_selected_bar_idx != j)
                    {
                        if(!g_batt_data[GET_BATT_INDEX(com_panel_cfg.selected,current_selected_bar_idx)].BatteryLoad)
                        {
                            lv_delete_layout(&task_panel);
                            com_panel_cfg.selected = i;
                            current_selected_bar_idx = j;
                            current_selected_taskrow_idx = 0;
                            // setting_page_create(current_selected_bar_idx);
                            build_setting_panel_cb();
                            g_batt_data[battI].chg_setting = 0;
                        }                       
                    }
                    else
                    {
                        g_batt_data[battI].chg_setting = 0;
                    }
                }
                break;
            }
        }
    }

    if(get_key_state())
    {
        if (!info_panel && batt_panel)
        {
            if (!batt_panel)
            {
                com_panel_cfg.selected = 0;
                build_batt_panel_cb();
            }
        }
        else if (info_panel)
        {
            lv_obj_send_event(g_info_rows[g_current_layout][0].info_icon,LV_EVENT_CLICKED,NULL);
        }
        else if (task_panel)
        {
            lv_obj_send_event(setting_mainlist[0].title_img,LV_EVENT_CLICKED,NULL);
        }
    }

    // if(btn_group_activate)
    // {
    //     btn_group_activate_remaining_time += UI_Updata_Timer->period;
    //     if(btn_group_activate_remaining_time > 3000)
    //     {
    //         btn_group_activate_remaining_time = 0;
    //         btn_group_activate = 0;
    //         lv_group_focus_next(btn_group);
    //         lv_group_focus_prev(btn_group);
    //     }
    // }
}
