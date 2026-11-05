/**
* @file    info_panel.c
* @brief   
*
*/

#include "ChartProcess.h"
#include "../n8evo/User_gpio.h"
#include "info_panel.h"
#include "page_main_v3.h"
#include "../../assets/font/font_defines.h"
#include "assets/img/image_defines.h"
#include <stdio.h>

#include <ctype.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"


#define LINE_H                  2 
#define SCREEN_PAD              2
#define RADIUS                  10
#define TITLE_ROW_H             37
#define VER_ITEM_LIST_W         320-SCREEN_PAD*2
#define VER_ITEM_LIST_H         240-SCREEN_PAD*3-LINE_H
#define HOR_ITEM_LIST_W         320-SCREEN_PAD*3-LINE_H
#define HOR_ITEM_LIST_H         240-SCREEN_PAD*2


// 定义一个结构体，包含图表对象和电池索引
typedef struct {
    lv_obj_t *chart;
    int battI;
} chart_timer_data_t;

// 定义任务值到字符串ID的映射
static const struct {
    int32_t value;
    int32_t str_id;
} state_value_to_strid[] = {
    {0, STR_CHARGEING},
    {1, STR_DISCHARGING},
    {2, STR_STATE_STORAGE},
    {3, STR_STATE_CYCLE},
    {4, STR_STATE_ANALYSE},
    {5, STR_STATE_ACTIVATE},
    {6, STR_STATE_DESTROY},  
};

/*变量*/
static const int32_t battery_value_default[] = {STR_AUTO, STR_LIHV, STR_LILON, STR_LIFE, STR_NIZN, STR_NIMH, STR_1_5_LILON, 0};
static const lv_image_dsc_t* info_imgs[INFO_ROW_COUNT] = {&img_arrow_back, &img_info_type, &img_info_per, &img_info_chart, &img_info_mOhm, &img_info_mwh};
static int32_t chart_y_max = 100;
static int32_t chart_y_min = 0;
static int32_t line_w = 2;

static const int32_t state_value[][8] =   
{
    {STR_CHARGEING, STR_DISCHARGING, STR_STATE_STORAGE, STR_STATE_CYCLE, STR_STATE_ANALYSE, STR_STATE_ACTIVATE, STR_STATE_DESTROY, -1},  
    {STR_CHARGEING, STR_STATE_DESTROY, -1},    
    {STR_CHARGEING, STR_DISCHARGING, STR_STATE_CYCLE, STR_STATE_ANALYSE, STR_STATE_ACTIVATE, STR_STATE_DESTROY, -1},
};


/*控件*/
static lv_obj_t *s_root = NULL;
lv_obj_t* g_info_chart = NULL;
static lv_chart_series_t* line_chart_ser = NULL;
lv_timer_t *info_chart_timer = NULL;
info_row_t g_info_rows[LAYOUT_COUNT][INFO_ROW_COUNT] = {NULL}; // 全局二维数组：第一维是布局类型，第二维是行索引

/* ------------------------------------------------------------------ */
/* chart                                                         */
/* ------------------------------------------------------------------ */

void destroy_info_chart() {
    // 直接判断指针，不再依赖容易出错的标志位
    if (info_chart_timer != NULL) {
        printf(">>> battI(%d) lv_timer_del\n", com_panel_cfg.current_batt_idx);
        chart_timer_data_t *data = (chart_timer_data_t *)lv_timer_get_user_data(info_chart_timer);
        // 释放定时器绑定的 user_data 内存（防止内存泄漏）
        if (data != NULL) {
            lv_free(data);
            data = NULL;
        }
        
        lv_timer_del(info_chart_timer);
        info_chart_timer = NULL;
        if (g_info_chart)
            lv_obj_add_flag(g_info_chart, LV_OBJ_FLAG_HIDDEN);
    }
}


static void update_chart_color(lv_obj_t* chart, lv_color_t new_color){

    if(line_chart_ser != NULL) lv_chart_remove_series(chart,line_chart_ser);
    line_chart_ser = lv_chart_add_series(chart, new_color, LV_CHART_AXIS_PRIMARY_Y);

    // 通过 API 获取坐标并局部刷新（仅更新图表区域）
    lv_area_t coords;
    lv_obj_get_coords(chart, &coords);
    lv_obj_invalidate_area(chart, &coords);
}  

/**
* Timer callback function
*/
static void chart_timer_cb(lv_timer_t* timer) {

    // 从 timer->user_data 中取出你的结构体指针
    // chart_timer_data_t *data = (chart_timer_data_t *)timer->user_data;
    chart_timer_data_t *data = (chart_timer_data_t *)lv_timer_get_user_data(timer);
    if (data == NULL){
        lv_timer_del(info_chart_timer); // 防御性清理
        return;
    } 

    //正常使用 chart 和 battI
    lv_obj_t *chart = data->chart;
    int current_battI = data->battI;

    uint32_t index = GetChannelSampleCnt(current_battI);

    if (index >= LINE_CHART_DISPLAY_POINT)	index = LINE_CHART_DISPLAY_POINT;
    eTaskState_t state = g_batt_data[current_battI].TaskState;

    if(state != tsTrickleChging && state != tsDischargDone)
    {
        int16_t sign = 1;
        if (state >= tsCurrentClimbDischging && state <= tsDischargDone)		
            sign = -1;

        for (uint32_t i = 0; i < index; i++) {
            g_batt_data[current_battI].line_chart_data[i] = (uint16_t)GetChannelPointData(current_battI, i, LINE_CHART_DISPLAY_POINT, sign);
        }
        lv_chart_refresh(chart);
    }
}


// 抽取公共的图表创建/重启逻辑（彻底解决内存泄漏风险）
void manage_chart_timer(int battI) {

    // 1. 如果已有定时器在运行，先安全销毁（lv_timer_del 会自动处理 user_data 的释放逻辑，如果配置了的话，或者我们手动释放）
    if (info_chart_timer != NULL) {
        // 释放之前定时器绑定的内存
        chart_timer_data_t *old = (chart_timer_data_t *)lv_timer_get_user_data(info_chart_timer);
        if (old != NULL) {
            lv_free(old);
        }
        lv_timer_del(info_chart_timer);
        info_chart_timer = NULL;
    }

    // 2. 检查工作状态，决定是否启动新定时器
    if (g_info_chart && (battI < 0 || battI >= MAX_BATT_TOTAL_COUNT || g_batt_data[battI].BatteryLoad == 0 || g_batt_data[battI].TaskState == tsStandby)) {
        lv_obj_add_flag(g_info_chart, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    // 3. 显示图表并创建新定时器
    
    chart_timer_data_t *timer_data = (chart_timer_data_t *)lv_malloc(sizeof(chart_timer_data_t));
    if (timer_data != NULL) {
        timer_data->chart = g_info_chart;
        timer_data->battI = battI;

        printf(">>> start battI(%d) info_chart_timer, workstatus=%d\n", battI, g_batt_data[battI].work_status);
        lv_chart_set_point_count(g_info_chart, LINE_CHART_DISPLAY_POINT); 
        update_chart_color(g_info_chart, get_batt_task_color(g_batt_data[battI].work_status));
        lv_chart_set_ext_y_array(g_info_chart, line_chart_ser,g_batt_data[battI].line_chart_data);
        lv_chart_set_update_mode(g_info_chart, LV_CHART_UPDATE_MODE_SHIFT);
        lv_chart_refresh(g_info_chart);
        info_chart_timer = lv_timer_create(chart_timer_cb, 500, timer_data);
        lv_obj_clear_flag(g_info_chart, LV_OBJ_FLAG_HIDDEN);
    }
}


static void chart_to_screen(lv_obj_t *chart, int32_t x_idx, int32_t y_val, lv_point_precise_t *out) {
    lv_area_t chart_area;
    lv_obj_get_coords(chart, &chart_area);
    
    int32_t y_min, y_max;
    y_min = chart_y_min;
    y_max = chart_y_max;
    
    int32_t w = lv_obj_get_width(chart);
    int32_t h = lv_obj_get_height(chart);
    uint16_t point_cnt = lv_chart_get_point_count(chart);
    
    /* X坐标：等间距分布 */
    out->x = chart_area.x1 + (x_idx * w) / (point_cnt - 1);
    /* Y坐标：数值映射到屏幕坐标（顶部最小，底部最大） */
    out->y = chart_area.y1 + h - ((y_val - y_min) * h) / (y_max - y_min);
}

static void chart_draw_event_cb(lv_event_t * e)
{
    lv_obj_t *chart = lv_event_get_target(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    
    /* 获取图表坐标 */
    lv_area_t chart_area;
    lv_obj_get_coords(chart, &chart_area);
    
    /* 获取数据系列 */
    lv_chart_series_t *ser = lv_chart_get_series_next(chart, NULL);
    if (!ser) return;
    
    /* 获取数据数组（适用于 lv_chart_set_ext_y_array 绑定的情况） */
    int32_t *data = lv_chart_get_y_array(chart, ser);
    if (!data) return;
    
    uint16_t point_cnt = lv_chart_get_point_count(chart);
    if (point_cnt < 2) return;
    
    /* 获取Y轴范围（使用你自行维护的变量） */
    int32_t y_min = chart_y_min;
    int32_t y_max = chart_y_max;
    if (y_max == y_min) return;
    
    /* 获取线条颜色 */
    lv_color_t ser_color = lv_chart_get_series_color(chart, ser);
    
    /* ---- 使用 lv_draw_triangle + lv_draw_rect 替代 lv_draw_polygon ---- */
    /* 缓存上一个有效点的坐标 */
    lv_point_precise_t prev_point;
    bool has_prev = false;
    
    for (int i = 0; i < point_cnt; i++) {
        int32_t val = data[i];
        
        /* 跳过无效数据（INT32_MIN 表示无数据） */
        if (val == INT32_MIN || val < y_min || val > y_max || val == 0) {
            has_prev = false;
            continue;
        }
        
        /* 将数据值转换为屏幕坐标 */
        lv_point_precise_t current_point;
        chart_to_screen(chart, i, val, &current_point);
        
        if (has_prev) {
            /* 1. 准备三角形绘制描述符 */
            lv_draw_triangle_dsc_t tri_dsc;
            lv_draw_triangle_dsc_init(&tri_dsc);
            
            /* 设置三个顶点坐标 */
            tri_dsc.p[0] = prev_point;
            tri_dsc.p[1] = current_point;
            /* 第三个点取较低点的垂直投影 */
            if (prev_point.y > current_point.y) {
                tri_dsc.p[2].x = prev_point.x;
                tri_dsc.p[2].y = prev_point.y;
            } else {
                tri_dsc.p[2].x = current_point.x;
                tri_dsc.p[2].y = current_point.y;
            }
            tri_dsc.grad.dir = LV_GRAD_DIR_VER;
            
            /* 设置填充属性 */
            tri_dsc.grad.stops[0].color = ser_color;
            tri_dsc.grad.stops[0].opa = 100;//(lv_opa_t)(255 - fract_upper);
            tri_dsc.grad.stops[0].frac = 255;//0;
            tri_dsc.grad.stops[1].color = ser_color;
            tri_dsc.grad.stops[1].opa = 100;//(lv_opa_t)(255 - fract_lower);
            tri_dsc.grad.stops[1].frac = 255;
            
            /* 2. 绘制三角形 */
            lv_draw_triangle(layer, &tri_dsc);
            
            /* 3. 矩形部分（使用独立描述符） */
            lv_draw_rect_dsc_t rect_dsc;
            lv_draw_rect_dsc_init(&rect_dsc);
            rect_dsc.bg_grad.dir = LV_GRAD_DIR_VER;
            rect_dsc.bg_grad.stops[0].color = ser_color;
            rect_dsc.bg_grad.stops[0].frac = 255;//0;
            rect_dsc.bg_grad.stops[0].opa = 100;//(lv_opa_t)(255 - fract_lower);
            rect_dsc.bg_grad.stops[1].color = ser_color;
            rect_dsc.bg_grad.stops[1].frac = 255;
            rect_dsc.bg_grad.stops[1].opa = 100;//0;
            
            lv_area_t rect_area;
            rect_area.x1 = LV_MIN(prev_point.x, current_point.x);
            rect_area.x2 = LV_MAX(prev_point.x, current_point.x);
            rect_area.y1 = LV_MAX(prev_point.y, current_point.y);
            rect_area.y2 = chart_area.y2;
            
            lv_draw_rect(layer, &rect_dsc, &rect_area);
        }
        
        prev_point = current_point;
        has_prev = true;
    }

}

static lv_obj_t* embedded_chart_create(lv_obj_t* parent) {
	// Force update of layout so that the parent object size can be obtained
    lv_obj_update_layout(parent); 

    int chart_max_h = 28;
    int chart_max_w = 192;

    // Create a chart
    lv_obj_t * line_chart = lv_chart_create(parent);
    if(!line_chart) {
       return NULL;
    }

		// Set range for Y axis
    lv_chart_set_range(line_chart, LV_CHART_AXIS_PRIMARY_Y, chart_y_min, chart_y_max); 

		// Hardware acceleration configuration
    lv_obj_add_flag(line_chart, LV_OBJ_FLAG_ADV_HITTEST);
		
	    // Style configuration
    lv_chart_set_type(line_chart, LV_CHART_TYPE_LINE);	
    lv_obj_set_size(line_chart, chart_max_w, chart_max_h);
    lv_obj_align(line_chart, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_opa(line_chart, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_line_width(line_chart, 0, LV_PART_MAIN);
    lv_obj_set_style_line_width(line_chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_border_width(line_chart, 0, LV_PART_MAIN);
    lv_obj_set_style_line_width(line_chart, 0, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_all(line_chart, 0, 0);
    lv_obj_set_style_size(line_chart, 0, 0, LV_PART_INDICATOR);
    lv_obj_set_style_line_rounded(line_chart, true, LV_PART_ITEMS);

    // Add event callback and Passing color parameters
    lv_obj_add_event_cb(line_chart, chart_draw_event_cb, LV_EVENT_DRAW_MAIN_END, NULL);
    lv_obj_add_flag(line_chart, LV_OBJ_FLAG_HIDDEN);
    
    return line_chart;
}



/* ------------------------------------------------------------------ */
/* info row                                                         */
/* ------------------------------------------------------------------ */

// 时间换算
static inline void format_time(char* buf, uint32_t run_time) {
    const uint8_t hours = run_time / 3600;
    const uint8_t mins = (run_time / 60) % 60;
    const uint8_t secs = run_time % 60;
    lv_snprintf(buf, 32, "%02d:%02d:%02d", hours, mins, secs);
}


const int32_t* get_state_setting(eBatteryType_t batt_type)
{
    switch (batt_type)
    {
    case btAuto:
        return state_value[1];
    case btNiMHCd:
        return state_value[2];
    default:
        return state_value[0];
    }
}

/**
 * @brief 根据任务设定值找寻列表中的索引
 * @param int32_t 当前工作任务
 * @param option_ids 任务条件列表
 */
static int find_state_ui_index_by_options(int32_t task_value, int32_t* option_ids){

    // 根据 task_value 查找对应的字符串ID
    int32_t target_str_id = -1;
    for (size_t i = 0; i < sizeof(state_value_to_strid) / sizeof(state_value_to_strid[0]); ++i) {
        if (task_value == state_value_to_strid[i].value) {
            target_str_id = state_value_to_strid[i].str_id;
            break;
        }
    }
    if (target_str_id == -1) {
        printf(">>> find_task_ui_index_by_options, unknown task value=%ld\n", task_value);
        return 0;
    }

    // printf("target_str_id=%ld, task_value=%ld\n", target_str_id, task_value);

    // 在 option_ids 中查找匹配的ID（数组以0结尾）
    for (int i = 0; option_ids[i] != 0; ++i) {
        if (option_ids[i] == (uint32_t)target_str_id) {
            return i;   // 返回选项索引
        }
    }

    printf(">>> task_value=%ld (str_id=%ld) not found in option_ids\n", task_value, target_str_id);
    return 0;  // 默认返回索引0（第一个选项）
}

/**
 * @brief 更新工作状态文本
 */
static void update_info_status_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    batt_data_t* data = &g_batt_data[batt_idx];

    info_row_t b = g_info_rows[g_current_layout][INFO_TASK];
    if (b.info_label_name)
    {
        const int32_t* option_ids = get_state_setting(data->batt_type);
        char buf[32];
        int actual_ui_idx = find_state_ui_index_by_options(data->work_status, option_ids);
        char* work_staus = GetLanguageString(data->TaskState == tsStandby ? STR_STANDBY : option_ids[actual_ui_idx]);

        lv_snprintf(buf, sizeof(buf), "%s", data->BatteryLoad == 0 ? "--" : work_staus);
        lv_label_set_text(b.info_label_name, buf);

    }
    if (b.info_label_value)
    {
        char buf[32];
        int ui_batt_idx = batt_idx - com_panel_cfg.selected*MAX_BATT_CNT_IN_COM;
        if (ui_batt_idx < MAX_BATT_CNT_VER)
        {
            lv_snprintf(buf, sizeof(buf), "(%d)", ui_batt_idx+1);
            lv_label_set_text(b.info_label_value, buf);
        }else{
            lv_snprintf(buf, sizeof(buf), "(%s)", ui_batt_idx == 4 ? "A" : "B");
            lv_label_set_text(b.info_label_value, buf);
        }
    }
}


/**
 * @brief 更新类型文本
 */
static void update_info_type_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    batt_data_t* data = &g_batt_data[batt_idx];

    printf("-》》》 batt(%d)  data->BatteryLoad = %d data->TaskState = %d\n",  batt_idx, data->BatteryLoad, data->TaskState);
   
    info_row_t b = g_info_rows[g_current_layout][INFO_TYPE_CHANNEL];
    if (b.info_label_name) {
        //电池有装载有工作但识别不了类型、或者电池有装载没有工作，文本显示为“--”
        lv_label_set_text(b.info_label_name, data->BatteryLoad == 1 && data->batt_type < 255 ? GetLanguageString(battery_value_default[data->batt_type]) : "--"); 
    }
    // if (b.info_label_value)
    // {
    //     char buf[32];
    //     int ui_batt_idx = batt_idx - com_panel_cfg.selected*MAX_BATT_CNT_IN_COM;
    //     if (ui_batt_idx < MAX_BATT_CNT_VER)
    //     {
    //         lv_snprintf(buf, sizeof(buf), "%d", ui_batt_idx+1);
    //         lv_label_set_text(b.info_label_value, buf);
    //     }else{
    //         lv_snprintf(buf, sizeof(buf), "%s", ui_batt_idx == 4 ? "A" : "B");
    //         lv_label_set_text(b.info_label_value, buf);
    //     }
    // }
}


/**
 * @brief 更新电压电流文本
 */
static void update_info_volcur_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    batt_data_t* data = &g_batt_data[batt_idx];

    int32_t vol_mv = data->vol_mv;
    int32_t cur_ma = data->cur_ma;
    char buf[32], buf2[32];
    lv_obj_t *label_name = g_info_rows[g_current_layout][INFO_VOL_CUR].info_label_name;
    if (label_name) {
        vol_mv += 5;
        vol_mv /= 10;
        snprintf(buf, sizeof(buf), "%ld.%02ldV", vol_mv/100, vol_mv%100); 
        lv_label_set_text(label_name, data->BatteryLoad == 0 ? "--" : buf); 
    }
    lv_obj_t *label_value = g_info_rows[g_current_layout][INFO_VOL_CUR].info_label_value;
    if (label_value) {
        if(cur_ma >= 0)
        {
            cur_ma += 5;
            cur_ma /= 10;        
            snprintf(buf2, sizeof(buf2), "%ld.%02ldA", cur_ma/100, cur_ma%100); 
        }
        else
        {
            cur_ma -= 5;
            cur_ma /= 10;
            cur_ma = -cur_ma;
            snprintf(buf2, sizeof(buf2), "-%ld.%02ldA", cur_ma/100, cur_ma%100); 
        }
        lv_label_set_text(label_value, data->BatteryLoad == 0 ? "--" : buf2); 
    }

}


/**
 * @brief 更新进度条时间文本
 */
static void update_info_time_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;
    batt_data_t* data = &g_batt_data[batt_idx];

    lv_obj_t *label_value = g_info_rows[g_current_layout][INFO_MW_TIME].info_label_value;
    if (label_value) {
        char buf2[32];
        format_time(buf2, data->time_s);
        lv_label_set_text(label_value, data->BatteryLoad == 0 ? "--" : buf2); 
    }
    
}


/**
 * @brief 更新百分比文本
 */
static void update_info_per_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_data_t* data = &g_batt_data[batt_idx];
    uint8_t value = data->value_percent > 100 ? 100 : data->value_percent;

    lv_obj_t *label_value = g_info_rows[g_current_layout][INFO_PER_MAH].info_label_name;
    if (label_value) {
        char buf2[32];
        snprintf(buf2, sizeof(buf2), "%d%%", value);
        lv_label_set_text(label_value, data->BatteryLoad == 0 ? "--" : buf2); 
    }
}


/**
 * @brief 更新瓦时文本
 */
static void update_info_wh_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_data_t* data = &g_batt_data[batt_idx];
    uint32_t value_mWh = data->value_mWh;
    
    // 直接使用全局数组，根据当前布局
    lv_obj_t *label_name = g_info_rows[g_current_layout][INFO_MW_TIME].info_label_name;
    if (label_name) {
        char buf[32];
        if(data->BatteryLoad == 0)
        {
            lv_label_set_text(label_name,"--");
        }
        else if(value_mWh < 1000)
        {
            snprintf(buf, sizeof(buf), "%ldmWh", value_mWh);
            lv_label_set_text(label_name, buf);
        }
        else
        {
            value_mWh += 5;
            value_mWh /= 10;
            snprintf(buf, sizeof(buf), "%ld.%02ldWh", value_mWh/100,value_mWh%100);
            lv_label_set_text(label_name, buf);
        }
    }
}


/**
 * @brief 更新欧姆文本
 */
static void update_info_ohms_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_data_t* data = &g_batt_data[batt_idx];
    uint32_t value = data->value_Ohms;

    lv_obj_t *label_name = g_info_rows[g_current_layout][INFO_OHMS_TEMP].info_label_name;
    if (label_name) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%ldmΩ", value); 
        if(data->BatteryLoad == 0 || value == 0)
            lv_label_set_text(label_name, "--"); 
        else
            lv_label_set_text(label_name, buf);
    }
}


/**
 * @brief 更新温度文本
 */
static void update_info_temp_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_data_t* data = &g_batt_data[batt_idx];
    int32_t value_tempc = data->value_tempc;
    int32_t value_tempf = data->value_tempf;

    // printf(">>> update_batt_temp_text, batt_index=%d, work_status=%d\n", batt_index, data->work_status);

    lv_obj_t *label_value = g_info_rows[g_current_layout][INFO_OHMS_TEMP].info_label_value;
    if (label_value) {
        char buf2[32];
        snprintf(buf2, sizeof(buf2), "%ld°C, %ld°F", value_tempc, value_tempf ); 
        lv_label_set_text(label_value, data->BatteryLoad == 0 ? "--" : buf2); 
    }

}


/**
 * @brief 更新毫安时文本
 */
static void update_info_mah_text() 
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return;

    batt_data_t* data = &g_batt_data[batt_idx];
    uint32_t value = data->value_mah;

    lv_obj_t *label_value = g_info_rows[g_current_layout][INFO_PER_MAH].info_label_value;
    if (label_value) {
        char buf2[32];
        snprintf(buf2, sizeof(buf2), "%ldmAh", value);
        lv_label_set_text(label_value, data->BatteryLoad == 0 ? "--" : buf2); 
    }
}


void update_battery_info_ui() {

    // printf(">>>  batt_index=%d, comp_index=%d\n", com_panel_cfg.current_batt_idx, com_panel_cfg.selected);

    update_info_status_text(); 
    update_info_type_text();
    update_info_volcur_text();
    update_info_time_text(); 
    update_info_per_text();
    update_info_mah_text();
    update_info_ohms_text();
    update_info_temp_text(); 
    update_info_wh_text();
}


/* ------------------------------------------------------------------ */
/* event                                                         */
/* ------------------------------------------------------------------ */

static void setting_btn_click_cb(lv_event_t *e)
{
    (void)e;
    printf(" batt_idx=%d\n", com_panel_cfg.current_batt_idx);

    build_setting_panel_cb();

}

static void info_panel_back_cb(lv_event_t *e)
{
    (void)e;
    printf("info_panel_back_cb \n");

    build_batt_panel_cb();

}

/* ------------------------------------------------------------------ */
/* public API                                                         */
/* ------------------------------------------------------------------ */


lv_obj_t *info_panel_create(lv_obj_t *parent)
{
    if (!parent) parent = lv_scr_act();
    
    const lv_color_t info_imgs_color[INFO_ROW_COUNT] = {
        COLOR_808080, COLOR_0066FF, COLOR_FF6600, COLOR_9E6EE8, COLOR_00C195, COLOR_3F85F5
    }; 
    static const lv_coord_t text_col_dsc[] = {42, 92, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; 


    s_root = lv_obj_create(parent);
    lv_obj_set_size(s_root, lv_pct(100), lv_pct(100));
    lv_obj_add_style(s_root, get_bg_style(), 0);
    lv_obj_clear_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_root, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(s_root, SCREEN_PAD, 0);
    lv_obj_set_scrollbar_mode(s_root, LV_SCROLLBAR_MODE_OFF);
    lv_obj_align(s_root, LV_ALIGN_CENTER, 0, 0);

    
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int idx_max = g_current_layout == LAYOUT_VER ? 4 : 2;
    int ui_batt_idx = com_panel_cfg.current_batt_idx - (com_panel_cfg.selected * MAX_BATT_CNT_IN_COM) - (g_current_layout == LAYOUT_VER ? 0 : 4);

    //避免 bar_row 透出底层对象
    lv_obj_t* obj = lv_obj_create(s_root);
    lv_obj_set_size(obj, 
        g_current_layout == LAYOUT_VER ? VER_ITEM_LIST_W : SCREEN_PAD+LINE_H+RADIUS, 
        g_current_layout == LAYOUT_VER ? SCREEN_PAD+LINE_H+RADIUS : HOR_ITEM_LIST_H); //pad+h+圆角10
        lv_obj_add_style(obj, get_bg_style(), 0);
    lv_obj_set_style_bg_color(obj, COLOR_000000, 0);
    lv_obj_align(obj, g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_RIGHT_MID, 0, 0);

    lv_obj_t* bar_row = lv_obj_create(obj);
    lv_obj_set_size(bar_row, 
        g_current_layout == LAYOUT_VER ? VER_ITEM_LIST_W : LINE_H, 
        g_current_layout == LAYOUT_VER ? LINE_H : HOR_ITEM_LIST_H);
    lv_obj_align(bar_row, g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_style(bar_row, get_bg_style(), 0);
    lv_obj_set_style_bg_color(bar_row, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(bar_row, LV_OPA_TRANSP, 0);

    lv_obj_set_style_pad_column(bar_row, g_current_layout == LAYOUT_VER ? 40 : 0, 0);
    lv_obj_set_style_pad_row(bar_row, g_current_layout == LAYOUT_VER ? 0 : 32, 0);

    lv_obj_set_style_pad_left(bar_row, g_current_layout == LAYOUT_VER ? 18 : 0, 0);
    lv_obj_set_style_pad_right(bar_row, g_current_layout == LAYOUT_VER ? 18 : 0, 0);
    lv_obj_set_style_pad_top(bar_row, g_current_layout == LAYOUT_VER ? 0 : 14, 0);
    lv_obj_set_style_pad_bottom(bar_row, g_current_layout == LAYOUT_VER ? 0 : 68, 0);

    lv_obj_set_grid_dsc_array(bar_row, 
        get_batt_comp_col_dsc(g_current_layout == LAYOUT_VER ? 4 : 1), 
        get_batt_comp_col_dsc(g_current_layout == LAYOUT_VER ? 1 : 2));

        
    for(int batt_idx = 0; batt_idx < idx_max; batt_idx++){
        lv_obj_t *item = lv_obj_create(bar_row);
        lv_obj_add_style(item, get_bg_style(), 0);
        lv_obj_set_style_bg_color(item, 
            batt_idx == ui_batt_idx ? COLOR_FFFFFF : COLOR_4D4D4D,
             0);
        lv_obj_set_grid_cell(item, 
            LV_GRID_ALIGN_STRETCH,  g_current_layout == LAYOUT_VER ? batt_idx : 0, 1, 
            LV_GRID_ALIGN_STRETCH,  g_current_layout == LAYOUT_VER ? 0 : batt_idx, 1);
    }

    lv_obj_t* content_bg = lv_obj_create(s_root);
    lv_obj_add_style(content_bg, get_bg_style(), 0);
    lv_obj_set_style_bg_color(content_bg, COLOR_FFFFFF, 0); 
    lv_obj_set_scrollbar_mode(content_bg, LV_SCROLLBAR_MODE_OFF); 
    lv_obj_set_style_radius(content_bg, RADIUS, 0);
    lv_obj_set_style_clip_corner(content_bg, true, 0);
    lv_obj_set_style_pad_row(content_bg, 0, 0);
    if (g_current_layout == LAYOUT_VER) {
        lv_obj_set_size(content_bg, VER_ITEM_LIST_W, VER_ITEM_LIST_H);    //320-4,240-4-4                   
        lv_obj_align(content_bg, LV_ALIGN_BOTTOM_MID, 0, 0);
    }else{
        lv_obj_set_size(content_bg, HOR_ITEM_LIST_W, HOR_ITEM_LIST_H);    //320-4-4,240-4             
        lv_obj_align(content_bg, LV_ALIGN_LEFT_MID, 0, 0);
    }

 
    lv_obj_t* title_row = lv_obj_create(content_bg);
    lv_obj_set_size(title_row, lv_pct(100), TITLE_ROW_H); 
    lv_obj_add_style(title_row, get_bg_style(), 0);
    lv_obj_set_style_bg_color(title_row, COLOR_F2F2F2, LV_PART_MAIN);
    lv_obj_align(title_row, 
        g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *icon = lv_image_create(title_row);  
    lv_image_set_src(icon, info_imgs[0]);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(icon, info_imgs_color[0], 0);
    //扩大点击范围
    lv_obj_set_style_pad_left(icon, 15, 0);
    lv_obj_set_style_pad_right(icon, 15, 0);
    lv_obj_set_style_pad_top(icon, 12, 0);
    lv_obj_set_style_pad_bottom(icon, 12, 0);
    lv_obj_add_flag(icon, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_add_event_cb(icon, info_panel_back_cb, LV_EVENT_CLICKED, NULL);

    // lv_obj_t *name_value = lv_label_create(title_row);
    // lv_label_set_text(name_value, "--");
    // lv_obj_set_style_text_font(name_value, &font_isdtyahei_18_2, 0);
    // lv_obj_align(name_value, LV_ALIGN_CENTER, 0, 0);
    // g_info_rows[g_current_layout][INFO_TASK].info_icon = icon;
    // g_info_rows[g_current_layout][INFO_TASK].info_label_name = name_value;

    lv_obj_t *name_value = lv_obj_create(title_row);
    lv_obj_set_size(name_value, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(name_value, LV_OPA_0, 0);
    lv_obj_set_style_border_width(name_value, 0, 0);
    lv_obj_set_style_pad_all(name_value, 0, 0);
    lv_obj_set_style_pad_column(name_value, 2, 0);  // 两个标签之间的间距
    lv_obj_set_flex_flow(name_value, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(name_value, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(name_value, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *name = lv_label_create(name_value);
    lv_label_set_text(name, "--");
    lv_obj_set_style_text_font(name, &font_isdtyahei_18_2, 0);

    lv_obj_t *value = lv_label_create(name_value);
    lv_label_set_text(value, "(--)");
    lv_obj_set_style_text_font(value, &font_isdtyahei_18_2, 0);
    
    // 保存到全局数组
    g_info_rows[g_current_layout][INFO_TASK].info_icon = icon;
    g_info_rows[g_current_layout][INFO_TASK].info_label_name = name;
    g_info_rows[g_current_layout][INFO_TASK].info_label_value = value;

    lv_obj_t *setting_btn = lv_btn_create(title_row);  
    lv_obj_remove_style_all(setting_btn);   // 清掉所有主题样式
    lv_obj_set_size(setting_btn, 25, 24);
    lv_obj_align(setting_btn, LV_ALIGN_RIGHT_MID, -7, 0);
    lv_obj_set_style_radius(setting_btn, 6, 0);
    lv_obj_set_style_bg_color(setting_btn, COLOR_FFFFFF, 0);
    lv_obj_set_style_bg_opa(setting_btn, LV_OPA_100, 0);
    lv_obj_set_style_border_color(setting_btn, COLOR_7F7F7F, 0);
    lv_obj_set_style_border_opa(setting_btn, LV_OPA_100, 0);
    lv_obj_set_style_border_width(setting_btn, 1, 0);

    lv_obj_add_event_cb(setting_btn, setting_btn_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *setting_img = lv_image_create(setting_btn);  
    lv_image_set_src(setting_img, &img_info_setting);
    lv_obj_set_style_image_recolor_opa(setting_img, LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(setting_img, COLOR_262626, 0);
    lv_obj_center(setting_img);



    lv_obj_t* cont = lv_obj_create(content_bg); 
    lv_obj_set_size(cont, 
        lv_pct(100), 
        g_current_layout == LAYOUT_VER ? VER_ITEM_LIST_H-TITLE_ROW_H : HOR_ITEM_LIST_H-TITLE_ROW_H);  //可视高度=实际高度 - 标题行高度37
    lv_obj_add_style(cont, get_bg_style(), 0);
    lv_obj_align(cont, LV_ALIGN_TOP_MID, 0, TITLE_ROW_H); 
    lv_obj_set_style_bg_color(cont, COLOR_FFFFFF, 0); 
    lv_obj_set_style_pad_left(cont, 15, 0);
    lv_obj_set_style_pad_right(cont, 15, 0);
    lv_obj_set_style_pad_bottom(cont, 10, 0);
    lv_obj_set_style_border_color(cont, COLOR_CCCCCC, 0);
    lv_obj_set_style_border_opa(cont, LV_OPA_100, 0);
    lv_obj_set_style_border_width(cont, 1, 0);
    lv_obj_set_style_border_side(cont, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_scrollbar_mode(cont, LV_SCROLLBAR_MODE_OFF);

    //创建 grid 布局： 3*4
    lv_obj_t* info_text_cont = lv_obj_create(cont); 
    lv_obj_set_size(info_text_cont, lv_pct(100), 172); 
    lv_obj_add_style(info_text_cont, get_bg_style(), 0);
    lv_obj_align(info_text_cont, LV_ALIGN_TOP_LEFT, 0, 5);
    lv_obj_set_style_bg_color(info_text_cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(info_text_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_grid_dsc_array(info_text_cont, text_col_dsc, get_batt_comp_col_dsc(5)); 


    for(int row_idx=1; row_idx<INFO_ROW_COUNT; row_idx++){

        // 创建每行的三个控件（图标、名称、值）
        lv_obj_t *icon = lv_image_create(info_text_cont);  
        lv_obj_t *name = lv_label_create(info_text_cont);
        lv_obj_t *value = lv_label_create(info_text_cont);
        
        lv_image_set_src(icon, info_imgs[row_idx]);
        if (row_idx != 1)
        {
            lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
            lv_obj_set_style_image_recolor(icon, info_imgs_color[row_idx], 0);
        }


        lv_label_set_text(name, "--");
        lv_obj_set_style_text_font(name, &font_isdtyahei_18_2, 0);

        lv_label_set_text(value, row_idx == INFO_TYPE_CHANNEL ? "" : "--");
        lv_obj_set_style_text_font(value, &font_isdtyahei_18_2, 0);

        // 设置它们在 Grid 中的位置（列索引 0,1,2）
        lv_obj_set_grid_cell(icon, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, row_idx-1, 1);
        lv_obj_set_grid_cell(name, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_CENTER, row_idx-1, 1);
        lv_obj_set_grid_cell(value, LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_CENTER, row_idx-1, 1);
        
        // 保存到全局数组
        g_info_rows[g_current_layout][row_idx].info_icon = icon;
        g_info_rows[g_current_layout][row_idx].info_label_name = name;
        g_info_rows[g_current_layout][row_idx].info_label_value = value;
    }

    //创建图表容器
    lv_obj_t* temporary_placeholder = lv_obj_create(cont);
    lv_obj_set_size(temporary_placeholder, lv_pct(100), 50);
    lv_obj_add_style(temporary_placeholder, get_bg_style(), 0);
    lv_obj_set_style_bg_color(temporary_placeholder, COLOR_F2F2F2, 0);
    lv_obj_set_style_bg_opa(temporary_placeholder, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(temporary_placeholder, 1, 0);
    lv_obj_set_style_border_opa(temporary_placeholder, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(temporary_placeholder, COLOR_CCCCCC, 0);
    lv_obj_align_to(temporary_placeholder, info_text_cont, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);

    g_info_chart = embedded_chart_create(temporary_placeholder);
    line_chart_ser = lv_chart_add_series(g_info_chart, lv_color_hex(0x00b7e5), LV_CHART_AXIS_PRIMARY_Y);

    
    //更新文本
    update_battery_info_ui();

    return s_root;

}