/**
* @file    task_panel.c
* @brief   demo build by Trae for LVGL, reproduced from test.svg
*
*
* All geometry is written in millimetres exactly as measured in the SVG and
* converted through MM() (UI_SCALE = pixels per millimetre).
*
* Visual structure
*   +------------------------------------------------------+
*   | (back)                     Task                      |   header
*   |------------------------------------------------------|
*   | [icon] Chemistry                              NiMh  >|   row 0
*   |------------------------------------------------------|
*   | [icon] Task                                 Charge  >|   row 1
*   |------------------------------------------------------|
*   | [icon] Current                                1.2A  >|   row 2
*   |------------------------------------------------------|
*   | [icon] Condition                             0.90V  >|   row 3
*   |------------------------------------------------------|
*   | [icon] Start                                         |
*   +------------------------------------------------------+
*
* Tapping a row opens the child list on the right, aligned with the top of the
* panel.  The currently selected option is highlighted; picking an option
* updates the parent row and closes the list.
*/

#include "../../common.h"
#include "../../ui_desks/n8evo/User_communication.h"
#include "task_icons.h"
#include "task_panel.h"
#include "demo_main.h"

#include <stdio.h>

/* ------------------------------------------------------------------------- */
/* scale + geometry (mm, taken verbatim from test.svg)                        */
/* ------------------------------------------------------------------------- */
#define UI_SCALE 5.0f
#define MM(v) ((lv_coord_t)((v) * UI_SCALE + 0.5f))

#define PANEL_W        63.9//84.666664f
#define PANEL_H        47.9//57.950000f
#define PANEL_RADIUS    1.000000f

#define HEADER_H       7.3//11.700000f
#define ROW_H          8.1//11.100000f

#define SEP_H           0.400000f
#define SEP_X0          2.100000f   /* line starts under the icon         */
#define SEP_X1         81.900000f   /* line ends under the arrow          */

#define ICON_BOX        4.600000f   /* icon bounding box (23 x 23 px)     */
#define ICON_CX         3.900000f   /* icon centre, from the panel edge   */
#define ROW_TEXT_X     10.350000f   /* caption left edge                  */
#define ROW_VALUE_R    77.500000f   /* value right edge                   */
#define TRI_BOX         3.400000f   /* arrow bounding box (17 x 17 px)    */
#define TRI_CX         80.900000f   /* arrow centre                       */

#define BACK_D          3.600000f   /* back button circle diameter        */
#define BACK_CX         3.900000f
#define BACK_CY         3.65//5.850000f   /* = HEADER_H / 2                     */

#define CHILD_W        32.600000f

/* Options share the parent grid: option 0 sits in the header slot, the
 * following ones fill the row slots - exactly as drawn in test.svg. */
static lv_coord_t child_slot_y(int i)
{
    return (i == 0) ? 0 : MM(HEADER_H + (i - 1) * ROW_H);
}

static lv_coord_t child_slot_h(int i)
{
    return (i == 0) ? MM(HEADER_H) : MM(ROW_H);
}

/* ------------------------------------------------------------------------- */
/* colours (hex values read straight from test.svg)                           */
/* ------------------------------------------------------------------------- */
#define C_PANEL        COLOR_F2F2F2     /* panel background                   */
#define C_SEP          COLOR_999999     /* row separators                     */
#define C_CAPTION      COLOR_595959     /* row caption + icon ink             */
#define C_VALUE        COLOR_000000     /* value text + arrow                 */
#define C_TITLE        COLOR_333333     /* header caption + back button       */
#define C_LIST_BG      COLOR_FFFFFF     /* child list background              */
#define C_SEL_BG       COLOR_00FF00     /* highlighted option                 */

/** Font used everywhere (enable LV_FONT_MONTSERRAT_26 in lv_conf.h). */
#define FONT &lv_font_montserrat_26

/* ------------------------------------------------------------------------- */
/* context                                                                    */
/* ------------------------------------------------------------------------- */
typedef struct {
    const task_panel_cfg_t *cfg;
    lv_obj_t *panel;
    lv_obj_t *title_box;
    lv_obj_t *title;
    lv_obj_t *value[TASK_PANEL_ROWS];
    lv_obj_t *list;                 /* child list (NULL when closed)      */
    uint8_t   sel[TASK_PANEL_ROWS]; /* selected option of each row        */
    int       open;                 /* index of the open row, -1 = closed */
} task_ctx_t;


typedef enum {
    SET_CHEMISTRY = 0,
    SET_TASK,    
    SET_CURRENT,       
    SET_CONDITION,    
    SET_CHG_CURRENT, 
    SET_DISCHG_CURRENT,
    SET_CYC,
    SET_START,
    SET_COUNT
} task_settingrow_type_t;   //任务设置行的每一项类型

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

static const int32_t task_value[][8] =   
{
    {STR_CHARGE, STR_DISCHARGE, STR_STROAGE, STR_CYCLE, STR_ANALYSE, STR_ACTIVATION, STR_DESTROY, -1},  
    {STR_CHARGE, STR_DESTROY, -1},    
    {STR_CHARGE, STR_DISCHARGE, STR_CYCLE, STR_ANALYSE, STR_ACTIVATION, STR_DESTROY, -1},
};

static const uint16_t chg_conditon_value[][2] =   
{
    //min,max
    {0,0},           //Auto
    {4250,4450},     //LiHv
    {4100,4300},     //Lilon
    {3550,3750},     //LiFe
    {1800,2000},     //NiZn
    {3,15},          //NiMH  
    {0,0}            //1.5 Lilon 
};

static const uint16_t storage_conditon_value[][2] =   
{
    //min,max
    {0,0},
    {3600,4000},     //LiHv
    {3500,3900},     //Lilon
    {3000,3400},     //LiFe
    {1300,1700},     //NiZn 
    {0,0}
};

static const uint16_t dischg_conditon_value[][2] =   
{
    //min,max
    {0,0},
    {3100,3500},     //LiHv
    {2500,3300},     //Lilon
    {2700,3100},     //LiFe
    {1100,1500},     //NiZn
    {700,1100},      //NiMH  
    {0,0}
};

static const uint16_t chg_current_value[][2] =   
{
    //min,max  
    {0,3000},     //ver
    {0,6000},     //hor
};

static const uint16_t dischg_current_value[][2] =   
{
    //min,max
    {100,1000},     //ver
    {100,2000},     //hor
};

static const uint16_t storage_current_value[][2] =   
{
    //min,max  
    {100,3000},     //ver
    {100,6000},     //hor
};

static const uint16_t cycle_value[] = {5, 10, 15, 20, 25, 30};
static const uint16_t chemistry_value[] = {STR_AUTO, STR_LIHV, STR_LILON, STR_LIFE, STR_NIZN, STR_NIMH, STR_1_5_LILON};



/* ------------------------------------------------------------------------- */
/* helpers                                                                    */
/* ------------------------------------------------------------------------- */

/** Plain, style-free box. */
static lv_obj_t *box(lv_obj_t *parent, lv_coord_t x, lv_coord_t y,
                     lv_coord_t w, lv_coord_t h)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(o, 0, 0);
    return o;
}

/** Flat 1-px-ish line, used for every separator of the design. */
static void line(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t w,
                 lv_color_t color)
{
    lv_obj_t *o = box(parent, x, y, w, MM(SEP_H));
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
}

/** A sprite tinted through the A8 mask. */
static lv_obj_t *sprite(lv_obj_t *parent, const lv_image_dsc_t *src,
                        lv_color_t tint, lv_coord_t x, lv_coord_t y,
                        lv_coord_t size)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, src);
    lv_obj_set_size(img, size, size);
    lv_obj_set_pos(img, x, y);
    lv_obj_clear_flag(img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_image_recolor(img, tint, 0);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    return img;
}

static lv_obj_t *caption(lv_obj_t *parent, const char *txt, lv_color_t color,
                         lv_text_align_t align)
{
    lv_obj_t *lb = lv_label_create(parent);
    lv_obj_remove_style_all(lb);
    lv_label_set_text(lb, txt);
    lv_obj_set_style_text_font(lb, FONT, 0);
    lv_obj_set_style_text_color(lb, color, 0);
    lv_obj_set_style_text_align(lb, align, 0);
    lv_obj_clear_flag(lb, LV_OBJ_FLAG_CLICKABLE);
    return lb;
}

/* ------------------------------------------------------------------------- */
/* child list                                                                 */
/* ------------------------------------------------------------------------- */
static void item_cb(lv_event_t *e);

/** Re-centre the header caption on the part of the panel that is not covered. */
static void title_recentre(task_ctx_t *ctx)
{
    lv_obj_set_width(ctx->title_box,
                     ctx->open < 0 ? MM(PANEL_W) : MM(PANEL_W - CHILD_W));
    lv_obj_center(ctx->title);
}

/** Close the child list. */
static void list_close(task_ctx_t *ctx)
{
    if(ctx->open != -1) 
    {
        lv_obj_t *row = lv_obj_get_parent(ctx->value[ctx->open]);
        lv_obj_set_style_bg_color(row, C_PANEL, 0);
    }

    if(ctx->list) {
        lv_obj_delete(ctx->list);
        ctx->list = NULL;
    }
    ctx->open = -1;
    title_recentre(ctx);
}


/**
 * @brief 获取任务条件
 * @param eBatteryType_t 电池类型
 */
static const int32_t* get_task_setting_1(eBatteryType_t batt_type)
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

//获取电流条件
static uint16_t *get_current_setting(eTaskType_t work_status,layout_type_t g_current_layout)
{
    switch (work_status)
    {
    case ttCharge:
        return &chg_current_value[g_current_layout][0];
    case ttDischarge:
        return &dischg_current_value[g_current_layout][0];
    case ttStorage:
        return &storage_current_value[g_current_layout][0];
    default:
        return &chg_current_value[g_current_layout][0];
    }
}

//获取截止电压条件
static uint16_t *get_condition_setting(eBatteryType_t batt_type,eTaskType_t work_status)
{
    switch (work_status)
    {
    case ttCharge:
        if(batt_type == btAuto || batt_type == btLi5V)
            return &chg_conditon_value[btLi5V][0];
        else
            return &chg_conditon_value[batt_type][0];
    case ttDischarge:
    case ttCycle:
    case ttAnalysis:
    case ttActivate:
        if(batt_type == btAuto || batt_type == btLi5V)
            return &dischg_conditon_value[btLi5V][0];
        else
            return &dischg_conditon_value[batt_type][0];
    case ttStorage:
        if(batt_type == btAuto || batt_type == btNiMHCd || batt_type == btLi5V)
            return &storage_conditon_value[btNiMHCd][0];
        else
            return &storage_conditon_value[batt_type][0];
    default:
        return &chg_conditon_value[batt_type][0];
    }
} 

//将任务字符串转为对应索引
static int32_t parse_task_string_to_int32(const char* str) {
    if (!str) return -1;
    for (size_t i = 0; i < sizeof(task_value_to_strid)/sizeof(task_value_to_strid[0]); ++i) {
        const char* localized = GetLanguageString(task_value_to_strid[i].str_id);
        if (localized && lv_strcmp(localized, str) == 0) {
            return task_value_to_strid[i].value;
        }
    }

    printf("no found task_value_to_strid[i].value,  return 0 \n" );
    return 0;  // 默认值
}


//在任务条件数组中找到对应的 ui 索引
static int find_ui_index_by_task(task_ctx_t *ctx, int32_t task_value) {
    // batt_data_t* batt_data = get_current_batt_data();
    int type = ctx->sel[SET_CHEMISTRY];//batt_data->setting_items[0]; // 第0项是电池类型索引

    // 获取当前电池类型对应的任务选项ID列表（以0结尾）
    const int32_t* option_ids = get_task_setting_1(type);//get_current_task_options_by_battery_type();

    // 根据 task_value 查找对应的字符串ID
    int32_t target_str_id = -1;
    for (size_t i = 0; i < sizeof(task_value_to_strid) / sizeof(task_value_to_strid[0]); ++i) {
        if (task_value == task_value_to_strid[i].value) {
            target_str_id = task_value_to_strid[i].str_id;
            break;
        }
    }
    if (target_str_id == -1) {
        // printf(">>> unknown task value=%ld\n", task_value);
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

//更新主列表 value 
static void update_setting_row_value(task_ctx_t *ctx, int setting_row_idx, int data) {

    // 检查该行是否可见
    if (setting_row_idx < 0 && lv_obj_has_flag(ctx->value[setting_row_idx], LV_OBJ_FLAG_HIDDEN)) {
        return;
    }

    const int32_t* option_ids;
    char new_text[32] = {0};
    const char* current_text = lv_label_get_text(ctx->value[setting_row_idx]);
    // batt_data_t* batt_data = get_current_batt_data();
    // int type = batt_data->setting_items[0]; // 第0项是电池类型索引
    // int status = batt_data->setting_items[1]; 
    uint8_t type = ctx->sel[SET_CHEMISTRY];
    uint8_t task = ctx->sel[SET_TASK];

    switch (setting_row_idx) {
        case SET_CHEMISTRY: // Chemistry
            snprintf(new_text, sizeof(new_text), "%s", GetLanguageString(chemistry_value[data]));
            break;

        case SET_CURRENT:
        case SET_CHG_CURRENT: // Current / charge_c
        case SET_DISCHG_CURRENT:
            if (data == 0) {
                snprintf(new_text, sizeof(new_text), "%s", GetLanguageString(STR_AUTO));
            } else {
                snprintf(new_text, sizeof(new_text), "%.2fA", data * 0.001f);
            }
            break;

        case SET_TASK: // Task
            option_ids = get_task_setting_1(type);
            int actual_ui_idx = find_ui_index_by_task(ctx, data);
            snprintf(new_text, sizeof(new_text), "%s", GetLanguageString(option_ids[actual_ui_idx]));
            break;

        case SET_CONDITION: // Condition
            if(type != btAuto || type != btLi5V)
            {
                if(type != btNiMHCd || task != ttCharge)
                    snprintf(new_text, sizeof(new_text), "%.2fV", data / 1000.0f);
                else
                    snprintf(new_text, sizeof(new_text), "-\u2206%dmV", data);
            } 
            break;

        case SET_CYC: // cycle
            snprintf(new_text, sizeof(new_text), "%d", data);
            break;

        default:
            return;
    }

    // 仅当文本不同时才更新
    if (current_text && lv_strcmp(current_text, new_text) != 0) {
        printf("update_setting_row_value, row = %d, data = %d \n", setting_row_idx, data);
        // lv_label_set_text(setting_mainlist[setting_row_idx].value_label, new_text);
        lv_label_set_text(ctx->value[setting_row_idx], new_text);
    }
}


/**
 * @brief 设置控件的可见性（封装隐藏/显示标志操作）
 * @param obj 控件对象指针
 * @param visible true=显示, false=隐藏
 */
static inline void set_obj_visibility(lv_obj_t* obj, bool visible) {
    if (obj && lv_obj_is_valid(obj)) {
        if (visible) {
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

//刷新设置行的可见性
static void refresh_setting_row_visibility(task_ctx_t *ctx) {

    // task_panel_cfg_t *panel_cfg = ctx->cfg; 
    uint8_t battery_type = ctx->sel[SET_CHEMISTRY];//panel_cfg->rows[SET_CHEMISTRY].selected; 
    uint8_t task = ctx->sel[SET_TASK];//panel_cfg->rows[SET_TASK].selected; 
    lv_obj_t *task_setting_text_cont = lv_obj_get_child(ctx->panel, -1);

    // 1. 隐藏所有设置行（从行1到行 MAX_SETTING_ROW_COUNT-2，不隐藏标题行和开始按钮）
    for (int i = 0; i < TASK_PANEL_ROWS - 1; i++) {
        lv_obj_t *row = lv_obj_get_child(task_setting_text_cont, i);
        set_obj_visibility(row, false);
    }

    // 2. 构建可见行列表（行号从1开始）
    int visible_rows[10];          // 最多存放10个行号，足够
    int visible_count = 0;

    // 辅助宏：添加行号（自动检查越界，可选）
    #define ADD_ROW(row) do { \
        if (visible_count < (int)(sizeof(visible_rows)/sizeof(visible_rows[0]))) { \
            visible_rows[visible_count++] = (row); \
        } else { \
            printf("WARNING: visible_rows overflow, row %d ignored\n", (row)); \
        } \
    } while(0)

    // 根据电池类型和任务决定显示哪些行
    switch (battery_type) {
        case btAuto:   // 自动
            if (task == ttCharge) {            // 充电
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_CURRENT); ADD_ROW(SET_START);
                lv_obj_set_style_pad_bottom(task_setting_text_cont, 40, 0);
            } else if (task == ttDestroy) {     // 销毁
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_START);
                lv_obj_set_style_pad_bottom(task_setting_text_cont, 80, 0);//实现子对象总高度小于可视高度，仍可上下滚动
            }
            break;

        case btLi5V:   // 1.5V Lilon
            lv_obj_set_style_pad_bottom(task_setting_text_cont, 0, 0);
            if (task == ttCharge || task == ttDestroy) {
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_START);
                 lv_obj_set_style_pad_bottom(task_setting_text_cont, 80, 0);
            }
            break;

        default:   // 其他类型
            lv_obj_set_style_pad_bottom(task_setting_text_cont, 10, 0);
            if (task == ttCycle) {            // 循环
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_CONDITION); ADD_ROW(SET_CHG_CURRENT); ADD_ROW(SET_DISCHG_CURRENT); ADD_ROW(SET_CYC); ADD_ROW(SET_START);
            } else if (task == ttAnalysis || task == ttActivate) {     // 分析、激活
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_CONDITION); ADD_ROW(SET_CHG_CURRENT); ADD_ROW(SET_DISCHG_CURRENT); ADD_ROW(SET_START);
            }else if (task == ttDestroy) {     // 销毁
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_START);
                 lv_obj_set_style_pad_bottom(task_setting_text_cont, 80, 0);//实现子对象总高度小于可视高度，仍可上下滚动
            } else {                    // 其他任务：充电、放电、存储等
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_CURRENT); ADD_ROW(SET_CONDITION); ADD_ROW(SET_START);
            }
            break;
    }

    #undef ADD_ROW   // 取消宏定义，避免污染


    printf("type = %d, task = %d, visible_count= %d\n", battery_type, task, visible_count);

    
    // 3. 遍历可见行列表，设置为可见
    for (int i = 0; i < visible_count; i++) {
        int row_i = visible_rows[i];
        // 安全检查，防止越界
        if (row_i >= 0 && row_i < TASK_PANEL_ROWS) {
            // printf("row_i = %d \n", row_i);
            lv_obj_t *row = lv_obj_get_child(task_setting_text_cont, row_i);
            set_obj_visibility(row, true);
            lv_obj_invalidate(row);
        } else {
            printf("ERROR: invalid row %d in visible_rows\n", row_i);
        }
    }

    // 更新所有设置行的值（只更新可见行）
    for (int row = 0; row < TASK_PANEL_ROWS - 1; row++) {
        int data;
        if (row == SET_DISCHG_CURRENT)
        {
            data = 100;     //放电电流
        }else if (row == SET_CYC)
        {
            data = 5;       //循环次数
        }else
        {
            data =  ctx->sel[row];//g_batt_data[battI].setting_items[row - 1];
        }
        update_setting_row_value(ctx, row, data);
    }

}

/** Open the child list of @p row (rebuilding it if it is already visible). */
static void list_open(task_ctx_t *ctx, uint8_t row)
{
    if(ctx->open != -1) 
    {
        lv_obj_t *row = lv_obj_get_parent(ctx->value[ctx->open]);
        lv_obj_set_style_bg_color(row, C_PANEL, 0);
    }
    lv_obj_set_style_bg_color(lv_obj_get_parent(ctx->value[row]), COLOR_CCCCCC, 0);

    if(ctx->list) {
        lv_obj_delete(ctx->list);
        ctx->list = NULL;
    }

    const task_row_cfg_t *r = &ctx->cfg->rows[row];
    int n = r->option_count;
    lv_coord_t total = child_slot_y(n - 1) + child_slot_h(n - 1);
    lv_coord_t h     = total > MM(PANEL_H) ? MM(PANEL_H) : total;

    printf("row=%d, option_count=%d\n", row, n);

    lv_obj_t *list = box(lv_scr_act(), MM(PANEL_W - CHILD_W), 0, MM(CHILD_W), h);
    lv_obj_set_style_bg_color(list, C_LIST_BG, 0);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, 0);
    lv_obj_add_flag(list, LV_OBJ_FLAG_CLICKABLE);   /* swallow row clicks */
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);

    lv_obj_t *highlight = NULL;
    for(int i = 0; i < n; i++) {
        bool on = (i == ctx->sel[row]);

        lv_obj_t *it = box(list, 0, child_slot_y(i), MM(CHILD_W), child_slot_h(i));
        lv_obj_add_flag(it, LV_OBJ_FLAG_CLICKABLE);
        if(on) {
            lv_obj_set_style_bg_color(it, C_SEL_BG, 0);
            lv_obj_set_style_bg_opa(it, LV_OPA_COVER, 0);
            lv_obj_invalidate(it);              // 标记这个 item 需要重绘,调用 lv_timer_handler 时刷新
        }
        lv_obj_set_user_data(it, (void *)(intptr_t)i);
        lv_obj_add_event_cb(it, item_cb, LV_EVENT_CLICKED, ctx);

        lv_obj_t *lb = caption(it, r->options[i], C_VALUE, LV_TEXT_ALIGN_CENTER);
        lv_obj_center(lb);

        if(on) highlight = it;
    }

    /* Separators sit on the slot boundaries and are drawn last so that the
     * highlighted row keeps the line at its bottom edge, as in test.svg. */
    for(int i = 1; i <= n; i++)
        line(list, 0, child_slot_y(i) - MM(SEP_H), MM(CHILD_W), C_SEP);

    ctx->list = list;
    ctx->open = row;

    lv_obj_update_layout(list);
    if(highlight && h < total) lv_obj_scroll_to_view(highlight, LV_ANIM_OFF);

    /* the header now only owns the part that is not covered by the list */
    title_recentre(ctx);
}

static void list_close_timer_cb(lv_timer_t *timer)
{
    task_ctx_t *ctx = lv_timer_get_user_data(timer);
    list_close(ctx);
    lv_timer_delete(timer); // 一次性定时器，用完删除
}

/** An option of the child list was tapped: update the parent row. */
static void item_cb(lv_event_t *e)
{
    task_ctx_t *ctx = lv_event_get_user_data(e);
    lv_obj_t   *it  = lv_event_get_target_obj(e);
    int opt = (int)(intptr_t)lv_obj_get_user_data(it);

    if(ctx->open < 0) return;

    //save data
    task_panel_set_option(ctx->panel, (uint8_t)ctx->open, (uint8_t)opt);
    lv_timer_create(list_close_timer_cb, 100, ctx);

}

/* ------------------------------------------------------------------------- */
/* parent rows                                                                */
/* ------------------------------------------------------------------------- */

static void row_cb(lv_event_t *e)
{
    task_ctx_t *ctx = lv_event_get_user_data(e);
    lv_obj_t   *row = lv_event_get_target_obj(e);
    int idx = (int)(intptr_t)lv_obj_get_user_data(row);

    if(ctx->open == idx) list_close(ctx);
    else    list_open(ctx, (uint8_t)idx);           
}

static void back_cb(lv_event_t *e)
{
    task_ctx_t *ctx = lv_event_get_user_data(e);
    const task_panel_cfg_t *cfg = ctx->cfg;
    if(ctx->open != -1)    list_close(ctx);
    if(cfg->on_back)        cfg->on_back();

}

/* ------------------------------------------------------------------------- */
/* public API                                                                 */
/* ------------------------------------------------------------------------- */
void task_panel_set_option(lv_obj_t *panel, uint8_t row, uint8_t option)
{
    task_ctx_t *ctx = lv_obj_get_user_data(panel);
    if(!ctx || row >= TASK_PANEL_ROWS) return;

    const task_row_cfg_t *r = &ctx->cfg->rows[row];
    if(option >= r->option_count) return;

    // 持久化到电池数据结构

    printf("row[%d] new item data = %d\n", row, option);
    
        layout_type_t g_current_layout = LAYOUT_VER;//batt_coms[current_selected_batt_comp_idx].batt_cont_layout;
        // batt_data_t* data = get_current_batt_data();
        // if (!data) return;
        uint8_t type = ctx->sel[SET_CHEMISTRY];
        uint8_t task = ctx->sel[SET_TASK];
        // int type = &ctx->cfg->rows[SET_CHEMISTRY];//data->setting_items[0]; // 第0项是电池类型索引
        // int task = &ctx->cfg->rows[SET_TASK];//data->setting_items[1];

        // int row = ctx->open;
        int32_t newdata = 0;
        const uint16_t* u16option_ids; 
        const int32_t* option_ids = get_task_setting_1(type);
        switch (row) {
            case SET_CHEMISTRY: 
                newdata = option;
                break;

            case SET_TASK: 
                const char* value_str = GetLanguageString(option_ids[option]);
                newdata = parse_task_string_to_int32(value_str);
                break;

            case SET_CURRENT:
                u16option_ids = get_current_setting(task,g_current_layout);
                newdata = option * 100 + u16option_ids[0];
                break;

            case SET_CHG_CURRENT:
                u16option_ids = get_current_setting(ttCharge,g_current_layout);
                newdata = option * 100 + u16option_ids[0];
                break;

            case SET_DISCHG_CURRENT:
                u16option_ids = get_current_setting(ttDischarge,g_current_layout);
                newdata = option * 100 + u16option_ids[0];
                break;

            case SET_CONDITION://condition
                u16option_ids = get_condition_setting(type,task);
                if(type == btNiMHCd && task == ttCharge)
                    newdata = u16option_ids[0] + option;
                else
                    newdata = u16option_ids[0] + option * 10;
                break;

            case SET_CYC:
                newdata = option * 5 + cycle_value[0];
                break;

            default:
                break;
        }

        // 持久化到电池数据结构
        // data->setting_items[row - 1] = newdata;
    ctx->sel[row] = newdata;

    // lv_label_set_text(ctx->value[row], r->options[option]);
    update_setting_row_value(ctx, row, newdata);




        // 若更改了电池类型（索引 1），需要刷新相关设置行和结束条件
        if (ctx->open == SET_CHEMISTRY || ctx->open == SET_TASK) {
            // batt_data_t* data = get_current_batt_data();
            // if (data) {
                // 刷新所有设置行的可见性（例如某些类型需要隐藏/显示行）
                refresh_setting_row_visibility(ctx);
                // lv_refr_now(NULL); 
            // }
            
        }

    if(ctx->open == (int)row) list_open(ctx, row);   /* refresh highlight */
}

static lv_obj_t *task_panel_create(lv_obj_t *parent, const task_panel_cfg_t *cfg)
{
    task_ctx_t *ctx = lv_malloc(sizeof(*ctx));
    lv_memzero(ctx, sizeof(*ctx));
    ctx->cfg  = cfg;
    ctx->open = -1;
    for(int i = 0; i < TASK_PANEL_ROWS; i++) ctx->sel[i] = cfg->rows[i].selected;

    /* ---- panel ---------------------------------------------------------- */
    lv_obj_t *p = lv_obj_create(parent);
    lv_obj_remove_style_all(p);
    lv_obj_set_size(p, MM(PANEL_W), MM(PANEL_H));
    lv_obj_set_style_bg_color(p, C_PANEL, 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(p, MM(PANEL_RADIUS), 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_user_data(p, ctx);
    ctx->panel = p;

    /* ---- header --------------------------------------------------------- */
    lv_obj_t *disc = box(p, MM(BACK_CX - BACK_D / 2), MM(BACK_CY - BACK_D / 2),
                         MM(BACK_D), MM(BACK_D));
    lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(disc, C_TITLE, 0);
    lv_obj_set_style_bg_opa(disc, LV_OPA_COVER, 0);
    if(cfg->on_back) {
        lv_obj_add_flag(disc, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(disc, back_cb, LV_EVENT_CLICKED, ctx);
    }

    sprite(p, &ic_back, lv_color_hex(0xFFFFFF),
           MM(BACK_CX - ICON_BOX / 2), MM(BACK_CY - ICON_BOX / 2), MM(ICON_BOX));

    ctx->title_box = box(p, 0, 0, MM(PANEL_W), MM(HEADER_H));
    ctx->title = caption(ctx->title_box, cfg->title, C_TITLE, LV_TEXT_ALIGN_CENTER);
    lv_obj_center(ctx->title);

    line(ctx->title_box, MM(SEP_X0), MM(HEADER_H)-1, MM(PANEL_W) - MM(SEP_X0)*2,
            C_SEP);

    /* ---- rows ----------------------------------------------------------- */
    lv_obj_t *row_cont = lv_obj_create(p);
    lv_obj_add_style(row_cont, get_bg_style_1(), 0);
    lv_obj_set_style_bg_color(row_cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(row_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(row_cont, LV_SCROLLBAR_MODE_OFF); 
    lv_obj_set_style_clip_corner(row_cont, true, 0);
    lv_obj_set_style_pad_row(row_cont, 0, 0);
    lv_obj_set_flex_flow(row_cont, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align( row_cont,  LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_size(row_cont, MM(PANEL_W), MM(PANEL_H - HEADER_H));   //可视高度=实际高度240 - 标题行高度37
    lv_obj_align(row_cont, LV_ALIGN_TOP_MID, 0, MM(HEADER_H));

    for(int i = 0; i < TASK_PANEL_ROWS; i++) {
        const task_row_cfg_t *r = &cfg->rows[i];
        lv_obj_t *row = box(row_cont, 0, MM(HEADER_H + i * ROW_H), MM(PANEL_W), MM(ROW_H));
        lv_obj_set_style_bg_color(row, C_PANEL, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_user_data(row, (void *)(intptr_t)i);
        lv_obj_add_event_cb(row, row_cb, LV_EVENT_CLICKED, ctx);

        sprite(row, r->icon, C_CAPTION,
               MM(ICON_CX - ICON_BOX / 2), (MM(ROW_H) - MM(ICON_BOX)) / 2, MM(ICON_BOX));

        lv_obj_t *lb = caption(row, r->label, C_CAPTION, LV_TEXT_ALIGN_LEFT);
        lv_obj_align(lb, LV_ALIGN_LEFT_MID, MM(ROW_TEXT_X), 0);

        ctx->value[i] = caption(row, r->options[r->selected], C_VALUE,
                                LV_TEXT_ALIGN_RIGHT);
        lv_obj_align(ctx->value[i], LV_ALIGN_RIGHT_MID,  - MM(SEP_X0)*1.5 - MM(TRI_BOX), 0);
        
        
        sprite(row, &ic_tri, C_VALUE,
               MM(PANEL_W) - MM(SEP_X0) - MM(TRI_BOX), (MM(ROW_H) - MM(TRI_BOX)) / 2, MM(TRI_BOX));

        /* ---- separators  --------------------------- */
        line(row, MM(SEP_X0), MM(ROW_H)-1, i == TASK_PANEL_ROWS - 1 ? 0 : MM(PANEL_W) - MM(SEP_X0)*2,
             C_SEP);
    }


    refresh_setting_row_visibility(ctx);

    return p;
}
