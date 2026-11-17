/**
* @file    task_panel.c
* @brief   
*
*/

#include "task_panel.h"
#include "page_main_v3.h"
#include "../../assets/font/font_defines.h"
#include "assets/img/image_defines.h"
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include <stdio.h>
#include <ctype.h>



#define LINE_H                  2 
#define SCREEN_PAD              2
#define RADIUS                  10
#define TITLE_ROW_H             37
#define VER_ITEM_LIST_H         240-SCREEN_PAD*3-LINE_H
#define HOR_ITEM_LIST_H         240-SCREEN_PAD*2
#define ROW_NUM_PER_PAGE        6                       //每页最多显示的行数
#define ROLLER_VISIBLE_ROW_CNT  5   
#define SUB_LIST_W          123
#define SUB_LIST_BORDER_W   4
#define A_LABEL_W           20
#define DOT_LABEL_W         8 
#define ROLLER_ROW_H        40
#define SUB_LIST_CONTENT_W  (SUB_LIST_W - SUB_LIST_BORDER_W * 2)

typedef struct {
    const lv_image_dsc_t* main_img;    // 图像指针
    const lv_image_dsc_t* selected_img;    // 图像指针
    int32_t main_text;                 // 主项文本ID
    int32_t selected_text;                 // 主项文本ID
    int32_t sub_texts[10];             // 子项ID数组，以 -1 结尾
} setting_row_display_t;    //设置行的全部显示内容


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


static const setting_row_display_t tasksetting_display_rows[MAX_SETTING_ROW_COUNT] = 
{
    {&img_arrow_back, NULL, STR_TASK, -1, {-1}},
    {&img_chemistry, NULL, STR_BATTERY, -1, {STR_AUTO, STR_LIHV, STR_LILON, STR_LIFE, STR_NIZN, STR_NIMH, STR_1_5_LILON, -1}},
    {&img_task_selection, NULL, STR_TASK_SETING, -1, {task_value[2][0], -1}},
    {&img_current_setting, NULL, STR_CURRENT_SET, -1, {chg_current_value[0][0], -1}},
    {&img_condition, NULL, STR_CONDITION, -1, {chg_conditon_value[0][0], -1}},
    {&img_charge_current, NULL, STR_CHARGE_CURRENT, -1, {chg_current_value[0][0], -1}},
    {&img_discharge_current, NULL, STR_DISCHARGE_CURRENT, -1, {dischg_current_value[0][0], -1}},
    {&img_task_cycle, NULL, STR_CYCLES, -1, {5, 10, 15, 20, 25, 30, -1}},
    {&img_task_start, NULL, STR_START_TASK, -1, {-1}},
};//任务设置每行的显示内容,0-标题行

static lv_obj_t *s_root = NULL;
static lv_obj_t* task_setting_text_cont = NULL;                                     // 任务主列表的内容行容器
setting_row_widgets_t setting_mainlist[MAX_SETTING_ROW_COUNT] = {NULL};             //父列表，内部每行由 create_setting_row 生成
static lv_obj_t* setting_sub_container[MAX_SETTING_ROW_COUNT] = {NULL};             //子 layout ，内部有多行, 每行由 create_setting_row 生成
task_settingrow_type_t current_selected_taskrow_idx = 0; //当前所选设置行的索引,0-标题行

static lv_obj_t *s_highlight_bar = NULL;


static void refresh_setting_row_visibility(void);
int32_t parse_task_string_to_int32(const char* str);
static void cancel_selected_setting_row();
static int32_t get_suggested_condition_by_battery_type(void);
int find_ui_index_by_task(int32_t task_value);
void update_setting_row_value(int setting_row_idx, int data);
static int find_idx_in_vals(const int32_t *vals, int n, int32_t v);

#define ROLLER_APPLY_DELAY_MS  300

static int        s_roller_row   = -1;
static lv_obj_t  *s_rollers[3]   = {NULL};
static int        s_roller_cnt   = 0;
static lv_timer_t *s_roller_timer = NULL;
/* 全局，供 apply 时还原真实值 */
static int32_t s_roller_vals[3][10];
static int     s_roller_nvals[3];   //电压值数量

static lv_obj_t *s_unit_label = NULL;   // 全局，供 highlight_bar 用

static void roller_apply_timer_cb(lv_timer_t *t);
static lv_obj_t *task_style_create_roller(lv_obj_t *parent,
                                          const char *options,
                                          uint32_t cnt,
                                          uint32_t selected,
                                          lv_coord_t width); 

static void cleanup_roller_state(void);

/* ------------------------------------------------------------------ */
/* helpers                                                         */
/* ------------------------------------------------------------------ */

static lv_obj_t *task_style_create_root(lv_obj_t *parent)
{
    lv_obj_t *root = lv_obj_create(parent);
    lv_obj_add_style(root, get_bg_style(), 0);
    lv_obj_add_style(root, &task_root_style, 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    return root;
}

static lv_obj_t *task_style_create_bar_bg(lv_obj_t *parent, layout_type_t layout)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_add_style(obj, get_bg_style(), 0);
    lv_obj_add_style(obj, &style_menu_img, 0);
    if (layout == LAYOUT_VER) {
        lv_obj_set_size(obj, 320 - SCREEN_PAD * 2, SCREEN_PAD + LINE_H + 10);
        lv_obj_align(obj, LV_ALIGN_TOP_MID, 0, 0);
    } else {
        lv_obj_set_size(obj, SCREEN_PAD + LINE_H + 10, HOR_ITEM_LIST_H);
        lv_obj_align(obj, LV_ALIGN_RIGHT_MID, 0, 0);
    }
    return obj;
}

static lv_obj_t *task_style_create_bar_row(lv_obj_t *parent, layout_type_t layout)
{
    lv_obj_t *bar_row = lv_obj_create(parent);
    lv_obj_add_style(bar_row, get_bg_style(), 0);
    lv_obj_add_style(bar_row,
        layout == LAYOUT_VER ? &task_bar_row_ver_style : &task_bar_row_hor_style, 0);
    lv_obj_set_grid_dsc_array(bar_row,
        get_batt_comp_col_dsc(layout == LAYOUT_VER ? 4 : 1),
        get_batt_comp_col_dsc(layout == LAYOUT_VER ? 1 : 2));
    return bar_row;
}

static lv_obj_t *task_style_create_bar_item(lv_obj_t *parent, bool selected,
                                            int col, int row)
{
    lv_obj_t *item = lv_obj_create(parent);
    lv_obj_add_style(item, get_bg_style(), 0);
    lv_obj_add_style(item, &task_bar_item_style, 0);
    lv_obj_set_style_bg_color(item, selected ? COLOR_FFFFFF : COLOR_4D4D4D, 0);
    lv_obj_set_grid_cell(item,
        LV_GRID_ALIGN_STRETCH, col, 1,
        LV_GRID_ALIGN_STRETCH, row, 1);
    return item;
}

/* content_bg：视觉全走 app_white_card_style，size/align 按 layout */
static lv_obj_t *task_style_create_content_bg(lv_obj_t *parent, layout_type_t layout)
{
    lv_obj_t *bg = lv_obj_create(parent);
    lv_obj_add_style(bg, get_bg_style(), 0);
    lv_obj_add_style(bg, &info_content_bg_style, 0);
    if (layout == LAYOUT_VER) {
        lv_obj_set_size(bg, 320 - SCREEN_PAD * 2, VER_ITEM_LIST_H);
        lv_obj_align(bg, LV_ALIGN_BOTTOM_MID, 0, 0);
    } else {
        lv_obj_set_size(bg, 320 - SCREEN_PAD * 3 - LINE_H, HOR_ITEM_LIST_H);
        lv_obj_align(bg, LV_ALIGN_LEFT_MID, 0, 0);
    }
    return bg;
}

/* 标题行：公共底色 + task 专属 flex/pad */
static lv_obj_t *task_style_create_title_row(lv_obj_t *parent)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_add_style(row, get_bg_style(), 0);
    lv_obj_add_style(row, &app_title_row_base_style, 0);
    lv_obj_add_style(row, &task_title_row_style, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICK_FOCUSABLE);
    return row;
}

/* 标题图标：公共 pad + task recolor/translate；src/event 动态 */
static lv_obj_t *task_style_create_title_icon(lv_obj_t *parent,
                                              const lv_image_dsc_t *src)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_obj_add_style(img, &info_title_icon_style, 0);
    lv_obj_add_style(img, &task_title_icon_style, 0);
    lv_image_set_src(img, src);
    lv_obj_add_flag(img, LV_OBJ_FLAG_CLICKABLE);
    return img;
}

static lv_obj_t *task_style_create_title_label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_obj_add_style(lbl, &task_title_label_style, 0);
    lv_label_set_text(lbl, text);
    return lbl;
}

/* 滚动列表：公共 base + size 动态 */
static lv_obj_t *task_style_create_scroll_list(lv_obj_t *parent, layout_type_t layout)
{
    lv_obj_t *list = lv_obj_create(parent);
    lv_obj_add_style(list, get_bg_style(), 0);
    lv_obj_add_style(list, &menu_scroll_list_style, 0);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF); 
    lv_obj_set_size(list, lv_pct(100),
        layout == LAYOUT_VER ? VER_ITEM_LIST_H - TITLE_ROW_H
                             : HOR_ITEM_LIST_H - TITLE_ROW_H);
    lv_obj_align(list, LV_ALIGN_TOP_MID, 0, TITLE_ROW_H);
    return list;
}

/* 设置行容器：公共 base + task pad */
static lv_obj_t *task_style_create_row_cont(lv_obj_t *parent)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_add_style(row, get_bg_style(), 0);
    lv_obj_add_style(row, &menu_row_cont_style, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_left(row, 9, 0);
    lv_obj_set_style_pad_right(row, 9, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICK_FOCUSABLE);
    return row;
}

static lv_obj_t *task_style_create_row_icon(lv_obj_t *parent,
                                            const lv_image_dsc_t *src)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_obj_add_style(img, &task_row_icon_style, 0);
    lv_image_set_src(img, src);
    return img;
}

static lv_obj_t *task_style_create_row_title_label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_obj_add_style(lbl, &task_row_title_label_style, 0);
    lv_label_set_text(lbl, text);
    return lbl;
}

static lv_obj_t *task_style_create_row_value_label(lv_obj_t *parent)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_obj_add_style(lbl, &task_row_value_label_style, 0);
    lv_label_set_text(lbl, "--");
    return lbl;
}

static lv_obj_t *task_style_create_row_arrow(lv_obj_t *parent)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_obj_add_style(img, &style_menu_img, 0);
    lv_image_set_src(img, &img_right_arrow);
    return img;
}


/* 子列表：公共 base + size/align 动态 */
static lv_obj_t *task_style_create_sub_list(lv_obj_t *parent, layout_type_t layout)
{
    lv_obj_t *list = lv_obj_create(parent);
    lv_obj_add_style(list, get_bg_style(), 0);
    lv_obj_add_style(list, &menu_sub_list_style, 0);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_size(list, 123,
        layout == LAYOUT_VER ? VER_ITEM_LIST_H : HOR_ITEM_LIST_H);
    lv_obj_align(list, LV_ALIGN_TOP_RIGHT,
        layout == LAYOUT_VER ? 0 : -SCREEN_PAD - LINE_H,
        layout == LAYOUT_VER ? SCREEN_PAD + LINE_H : 0);
    return list;
}


/* 子项按钮：公共 base + bg/fg 动态 */
static lv_obj_t *task_style_create_sub_btn(lv_obj_t *parent,
                                           bool selected)
{
    lv_obj_t *btn = lv_list_add_button(parent, NULL, "item");
    lv_obj_remove_style(btn, NULL, LV_STATE_PRESSED);
    lv_obj_add_style(btn, get_bg_style(), 0);
    lv_obj_add_style(btn, &menu_sub_btn_style, 0);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_bg_color(btn, selected ? COLOR_0066FF : COLOR_D9D9D9, 0);
    lv_obj_set_style_text_color(btn, selected ? COLOR_FFFFFF : COLOR_000000, 0);
    return btn;
}

static lv_obj_t *task_style_create_spacer(lv_obj_t *parent, lv_coord_t h)
{
    lv_obj_t *spacer = lv_obj_create(parent);
    lv_obj_add_style(spacer, get_bg_style(), 0);
    lv_obj_add_style(spacer, &task_spacer_style, 0);
    lv_obj_set_size(spacer, lv_pct(100), h);
    lv_obj_clear_flag(spacer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return spacer;
}


// 获取当前操作的电池数据结构体
static batt_data_t* get_current_batt_data(void) {
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return &g_batt_data[0]; 
    return &g_batt_data[batt_idx];
}    


//获取电流条件
const uint16_t *get_current_setting(eTaskType_t work_status,layout_type_t g_current_layout)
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
const uint16_t *get_condition_setting(eBatteryType_t batt_type,eTaskType_t work_status)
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


//获取当前任务设置的子列表选中索引
static int get_task_list_idx(int row)
{
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];//batt_coms[current_selected_batt_comp_idx].batt_cont_layout;
    int idx = 0;
    batt_data_t* data = get_current_batt_data();
    int type = data->setting_items[0]; // 第0项是电池类型索引
    int status = data->setting_items[1]; 
    if(row == SET_CHEMISTRY)
    {
        idx = type;
    }
    else if(row == SET_TASK)
    {
        idx = find_ui_index_by_task(data->setting_items[1]);
    }
    else if(row == SET_CURRENT)
    {
        const uint16_t* option_ids = get_current_setting(status,g_current_layout);
        idx = (data->setting_items[2] - option_ids[0]) / 100;
    }
    else if(row == SET_CONDITION)
    {
        const uint16_t* option_ids = get_condition_setting(type,status);
        if(type == btNiMHCd && status == ttCharge)
            idx = data->setting_items[3] - option_ids[0];
        else
            idx = (data->setting_items[3] - option_ids[0]) / 10;
    }
    else if(row == SET_CHG_CURRENT)
    {
        const uint16_t* option_ids = get_current_setting(ttCharge,g_current_layout);
        idx = (data->setting_items[4] - option_ids[0]) / 100;
    }
    else if(row == SET_DISCHG_CURRENT)
    {  //可能情况: 初始值 data->setting_items[5] = 0,而 option_ids[0] = 100, idx = -1
        const uint16_t* option_ids = get_current_setting(ttDischarge,g_current_layout);
        idx = (data->setting_items[5] - option_ids[0]) / 100;
    }
    else if(row == SET_CYC)
    {  ////可能情况: 初始值 data->setting_items[6] = 0,而 tasksetting_display_rows[row].sub_texts[0] = 5, idx = -1
        idx = (data->setting_items[6] - tasksetting_display_rows[row].sub_texts[0]) / 5;
    }
    return idx == -1 ? 0 : idx;         //防呆
}



/* ------------------------------------------------------------------ */
/* sub list                                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief  延时 100ms 再销毁子列表
 */
static void delete_callback(lv_timer_t* timer)
{

    lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
    cancel_selected_setting_row();
}

//更新子列表每行标签文本
void update_single_item_value(int setting_row_idx, lv_obj_t* label, int32_t ui_idx){

    // 获取子对象数量，即选项列表长度
    // printf("update row(%d) item list value = %ld \n", setting_row_idx, ui_idx);
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];//batt_coms[current_selected_batt_comp_idx].batt_cont_layout;
    const int32_t* option_ids;
    const uint16_t* u16option_ids;
    batt_data_t* data = get_current_batt_data();
    int type = data->setting_items[0]; // 第0项是电池类型索引
    int status = data->setting_items[1]; 
    char buf[16];

    switch (setting_row_idx){
        case SET_CHEMISTRY://Chemistry
            option_ids = tasksetting_display_rows[setting_row_idx].sub_texts;  
            snprintf(buf, sizeof(buf), "%s",  GetLanguageString(option_ids[ui_idx]));
            break;

        case SET_TASK://Task
            option_ids = get_task_setting(type);
            snprintf(buf, sizeof(buf), "%s", GetLanguageString(option_ids[ui_idx]));
            break;

        case SET_CURRENT: //3-Current, 5-charge_c
        case SET_CHG_CURRENT:
            // u16option_ids = get_current_setting(status, g_current_layout);
            // if (ui_idx == 0 && u16option_ids[0] == 0){
            //     snprintf(buf, sizeof(buf), "%s", GetLanguageString(STR_AUTO));
            // }else{
            //     snprintf(buf, sizeof(buf), "%.2fA", ui_idx * 0.1f + u16option_ids[0] * 0.001f);
            // }
            // break;
            u16option_ids = get_current_setting(status, g_current_layout);
            if (ui_idx == 0 && u16option_ids[0] == 0){
                snprintf(buf, sizeof(buf), "%s", GetLanguageString(STR_AUTO));
            }else{
                // snprintf(buf, sizeof(buf), "%.2fA", ui_idx * 0.1f + u16option_ids[0] * 0.001f);
                if ( ui_idx > 20){
                    snprintf(buf, sizeof(buf), "%.2fA", (ui_idx-20) * 0.5f + 2);
                }else{
                    snprintf(buf, sizeof(buf), "%.2fA", ui_idx * 0.1f + u16option_ids[0] * 0.001f);
                }
            }
            break;

        case SET_DISCHG_CURRENT:
             u16option_ids = get_current_setting(ttDischarge, g_current_layout);
            snprintf(buf, sizeof(buf), "%.2fA", ui_idx * 0.1f + u16option_ids[0] * 0.001f);
            break;

        case SET_CONDITION://Condition
            u16option_ids = get_condition_setting(type,status); 
            if(type != btAuto || type != btLi5V)
            {
                if(type != btNiMHCd || status != ttCharge)
                    snprintf(buf, sizeof(buf), "%.2fV", (u16option_ids[0] + 10 * ui_idx) / 1000.0f);
                else
                    snprintf(buf, sizeof(buf), "-\u2206%" PRId32 "mV", (u16option_ids[0] + ui_idx));
            }               
            break;

        case SET_CYC://7-cycle
            option_ids = tasksetting_display_rows[setting_row_idx].sub_texts;
            snprintf(buf, sizeof(buf), "%d",  option_ids[ui_idx]);
            break;

        default:
            break;
    }

    lv_label_set_text(label, buf);

}


//获取子项ID数组长度
int get_sub_items_count(int row_idx) {
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];//batt_coms[com_panel_cfg.selected].batt_cont_layout;
    batt_data_t* data = get_current_batt_data();
    int type = data->setting_items[0]; // 第0项是电池类型索引
    int status = data->setting_items[1]; 
    int length = 0;

    if(row_idx == SET_CHEMISTRY)
    {
        const int32_t* option_ids = tasksetting_display_rows[row_idx].sub_texts;
        while (option_ids[length] != -1) {
            length++;
        }
    }
    else if(row_idx == SET_TASK)
    {
        const int32_t* option_ids = get_task_setting(type);
        while (option_ids[length] != -1) {
            length++;
        }
    }
    else if(row_idx == SET_CURRENT)
    {
        // const uint16_t* option_ids = get_current_setting(status,g_current_layout);
        // length = (option_ids[1] - option_ids[0]) / 100 + 1;    

        const uint16_t* option_ids = get_current_setting(status,g_current_layout);
        length = (option_ids[1] - 2000) / 500 + (2000 - option_ids[0]) / 100 + 1;
    }
    else if(row_idx == SET_CONDITION)
    {
        const uint16_t* option_ids = get_condition_setting(type,status); 
        if(type != btAuto || type != btLi5V)
        {
            if(type != btNiMHCd)
                length = (option_ids[1] - option_ids[0]) / 10 + 1;
            else
                length = (option_ids[1] - option_ids[0]) + 1;
        }         
    }
    else if(row_idx == SET_CHG_CURRENT)
    {
        const uint16_t* option_ids = get_current_setting(ttCharge,g_current_layout);
        length = (option_ids[1] - option_ids[0]) / 100 + 1;    
    }
    else if(row_idx == SET_DISCHG_CURRENT)
    {
        const uint16_t* option_ids = get_current_setting(ttDischarge,g_current_layout);
        length = (option_ids[1] - option_ids[0]) / 100 + 1;    
    }
    else if(row_idx == SET_CYC)
    {
        const int32_t* option_ids = tasksetting_display_rows[row_idx].sub_texts;
        while (option_ids[length] != -1) {
            length++;
        }  
    }
    
    // printf("sublist total count, type = %d, status = %d, length = %d\n", type, status, length);
    return length;
}


static void anim_x_cb(void *obj, int32_t v)
{
    // printf("anim_x_cb called: v=%ld, obj=%p\n", v, obj);
    lv_obj_set_style_translate_x((lv_obj_t *)obj, v, 0);
}


static void monitor_item_list_scroll_event_cb(lv_event_t *e)
{
    lv_obj_t* obj = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_SCROLL_END)
    {
        // 强制归零，防止弹性回弹残留
        lv_obj_scroll_to_y(obj, 0, LV_ANIM_OFF);
    }
}


static void child_click_cb(lv_event_t *e) {
    lv_obj_t* child_btn = lv_event_get_target(e);                   // 当前点击的子项行容器 row_cont 
    lv_obj_t* sub_container = lv_obj_get_parent(child_btn);         // 子容器 layout
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_CLICKED)
    {
        // 检查当前展开的父项行索引是否有效
        if (current_selected_taskrow_idx <= 0 || current_selected_taskrow_idx >= MAX_SETTING_ROW_COUNT) {
            printf("Invalid current_selected_taskrow_idx: %d\n", current_selected_taskrow_idx);
            return;
        }

        int current_selected_sub = get_task_list_idx(current_selected_taskrow_idx);     // 曾经选中的子项索引
        int clicked_sub_idx = (int)(intptr_t)lv_obj_get_user_data(child_btn);           // 当前点击的子项索引

        printf("row(%d) child list old_ui_idx = %d, new_ui_idx = %d\n", 
            current_selected_taskrow_idx, current_selected_sub, clicked_sub_idx);

        // ====== 1. 如果点击已选中子项 → 仅折叠（删除） ======
        if (current_selected_sub == clicked_sub_idx) {
            lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
            
            // 清除父按钮的选中样式
            cancel_selected_setting_row();
            return;
        }

        // ====== 2. 点击不同子项 → 切换选中 ======
        // 清除旧选中
        if (current_selected_sub >= 0) {
            lv_obj_t* last_obj = lv_obj_get_child(sub_container, current_selected_sub);
            if (last_obj && lv_obj_is_valid(last_obj)) {
                lv_obj_set_style_bg_opa(last_obj, LV_OPA_TRANSP, 0);
                lv_obj_set_style_text_color(lv_obj_get_child(last_obj, 0), COLOR_000000, 0);
                // printf(" cancel last_idx \n");
            }
        }

        // 设置新选中
        if (child_btn && lv_obj_is_valid(child_btn)) {
            lv_obj_set_style_bg_opa(child_btn, LV_OPA_COVER, 0);
            lv_obj_set_style_bg_color(child_btn, COLOR_0066FF, 0);

            lv_obj_set_style_text_color(lv_obj_get_child(child_btn, 0), COLOR_FFFFFF, 0);
            // lv_obj_scroll_to_view(child_btn, LV_ANIM_OFF); //滚动定位
        }


        // 保存数据 & 更新父按钮显示值
        layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];//batt_coms[current_selected_batt_comp_idx].batt_cont_layout;
        batt_data_t* data = get_current_batt_data();
        if (!data) return;
        int type = data->setting_items[0]; // 第0项是电池类型索引
        int status = data->setting_items[1];

        int row = current_selected_taskrow_idx;
        int32_t newdata = 0;
        const uint16_t* u16option_ids; 
        const int32_t* option_ids = get_task_setting(type);
        switch (row) {
            case SET_CHEMISTRY: 
                newdata = clicked_sub_idx;
                break;

            case SET_TASK: 
                const char* value_str = GetLanguageString(option_ids[clicked_sub_idx]);
                newdata = parse_task_string_to_int32(value_str);
                break;

            case SET_CURRENT:
                u16option_ids = get_current_setting(status,g_current_layout);
                newdata = clicked_sub_idx * 100 + u16option_ids[0];
                break;

            case SET_CHG_CURRENT:
                u16option_ids = get_current_setting(ttCharge,g_current_layout);
                newdata = clicked_sub_idx * 100 + u16option_ids[0];
                break;

            case SET_DISCHG_CURRENT:
                u16option_ids = get_current_setting(ttDischarge,g_current_layout);
                newdata = clicked_sub_idx * 100 + u16option_ids[0];
                break;

            case SET_CONDITION://condition
                u16option_ids = get_condition_setting(type,status);
                if(type == btNiMHCd && status == ttCharge)
                    newdata = u16option_ids[0] + clicked_sub_idx;
                else
                    newdata = u16option_ids[0] + clicked_sub_idx * 10;
                break;

            case SET_CYC:
                newdata = clicked_sub_idx * 5 + tasksetting_display_rows[SET_CYC].sub_texts[0];
                break;

            default:
                break;
        }

        // 持久化到电池数据结构
        data->setting_items[row - 1] = newdata;
        update_setting_row_value(row, newdata);
        printf(">>> setting row(%d) save new data = %ld\n", row, newdata);

        // 更新行上显示的文本
        if(row == SET_CHEMISTRY)
        {
            int ui_index = 0;
            ui_index = find_ui_index_by_task(data->setting_items[1]);
            const int32_t* option_ids = get_task_setting(data->setting_items[0]);
            const char* value_str = GetLanguageString(option_ids[ui_index]);
            newdata = parse_task_string_to_int32(value_str);

            data->setting_items[1] = newdata;
            update_setting_row_value(SET_TASK, newdata);

            u16option_ids = get_condition_setting(data->setting_items[0],data->setting_items[1]);
            if(data->setting_items[0] != btAuto || data->setting_items[0] != btLi5V || data->setting_items[1] != ttDestroy)
            {
                if(data->setting_items[3] < u16option_ids[0] || data->setting_items[3] > u16option_ids[1] || u16option_ids[0] == 0)
                {
                    
                    data->setting_items[3] = get_suggested_condition_by_battery_type();
                }
                update_setting_row_value(SET_CONDITION, data->setting_items[3]);  
            }
                
        }
        else if(row == SET_TASK)
        {
            if(data->setting_items[1] == ttCharge || data->setting_items[1] == ttDischarge || data->setting_items[1] == ttStorage)
            {
                data->setting_items[2] = 1000;
                update_setting_row_value(SET_CURRENT, data->setting_items[2]);
            }
            
            u16option_ids = get_condition_setting(type,data->setting_items[1]);
            if(data->setting_items[0] != btAuto || data->setting_items[0] != btLi5V || data->setting_items[1] != ttDestroy)
            {
                if(data->setting_items[3] < u16option_ids[0] || data->setting_items[3] > u16option_ids[1] || u16option_ids[0] == 0)
                {
                    data->setting_items[3] = get_suggested_condition_by_battery_type();
                }
                update_setting_row_value(SET_CONDITION, data->setting_items[3]);
            }     
            
        }
        

        // 若更改了电池类型（索引 1），需要刷新相关设置行和结束条件
        if (current_selected_taskrow_idx == SET_CHEMISTRY || current_selected_taskrow_idx == SET_TASK) {
            batt_data_t* data = get_current_batt_data();
            if (data) {
                // 刷新所有设置行的可见性（例如某些类型需要隐藏/显示行）
                refresh_setting_row_visibility();
            }
        }
        // btn_indev_group_add_setting_rows();


        // ====== 3. 选择后自动折叠（删除子容器） ======
        // 注意：子容器索引与父按钮索引，其实数值上一致
        lv_refr_now(lv_display_get_default());      //手动强制刷新
        // vTaskDelay(100 / portTICK_PERIOD_MS);       //延时100ms

        // lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
        // cancel_selected_setting_row();

         //  GUI 开发中, LVGL 的非阻塞定时器事件
        lv_timer_t * timer = lv_timer_create(delete_callback, 100, NULL);
        lv_timer_set_repeat_count(timer, 1);                            // 重复次数为 1，执行完自动删除


    }


}
/**
 * @brief 创建菜单页面子列表、任务设置子列表
 * @param row_i 父列表的点击行索引
 * @return 返回 子列表
 */
static lv_obj_t* add_item_list(int row_i)
{
    lv_obj_t* item_list = setting_sub_container[row_i];

    if (item_list != NULL && lv_obj_is_valid(item_list )) {
        printf("item_list != NULL && lv_obj_is_valid\n");
        return NULL;
    }

    if (item_list) {
        printf("item_list != NULL\n");
        lv_delete_layout(&item_list);
    }

    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int length = get_sub_items_count(row_i);                                        //子列表长度
    int current_selected = row_i == -1 ? 0 : get_task_list_idx(row_i);              //选中的子项索引

        
    item_list = lv_obj_create(s_root);
    lv_obj_set_size(item_list, 123, g_current_layout == LAYOUT_VER ? VER_ITEM_LIST_H : HOR_ITEM_LIST_H); 
    lv_obj_align(item_list, LV_ALIGN_TOP_RIGHT, 
        g_current_layout == LAYOUT_VER ? 0 : -SCREEN_PAD-LINE_H, 
        g_current_layout == LAYOUT_VER ? SCREEN_PAD+LINE_H : 0);
    lv_obj_add_style(item_list, get_bg_style(), 0);
    lv_obj_set_style_bg_color(item_list, COLOR_D9D9D9, 0);
    lv_obj_set_style_border_width(item_list, 4, 0);
    lv_obj_set_style_border_color(item_list, COLOR_D9D9D9, 0);
    lv_obj_set_style_border_opa(item_list, LV_OPA_100, 0);
    lv_obj_set_style_clip_corner(item_list, true, 0); // 启用圆角裁剪
    lv_obj_set_style_radius(item_list, RADIUS, 0);
    lv_obj_set_scrollbar_mode(item_list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_pad_row(item_list, 0, 0);
    lv_obj_set_flex_flow(item_list, LV_FLEX_FLOW_COLUMN);    // Flex 列布局，子项 list_btn 顶部对齐
    lv_obj_set_flex_align(
        item_list,                         
        LV_FLEX_ALIGN_START,              // 主轴(COLUMN)：子项从容器顶部开始排列
        LV_FLEX_ALIGN_CENTER,             // 交叉轴(ROW): 子项整体在容器内垂直居中   
        LV_FLEX_ALIGN_CENTER              // 交叉轴(ROW): 子项整体在容器内垂直居中     
    );
    
    for (int child_i = 0; child_i < length; child_i ++) {
        lv_obj_t* btn = lv_list_add_button(item_list, NULL, "item");
        lv_obj_set_size(btn, lv_pct(100), 40);
        lv_obj_remove_style(btn, NULL, LV_STATE_PRESSED);
        lv_obj_add_style(btn, get_bg_style(), 0);
        lv_obj_set_style_radius(btn, 10, 0);
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);         /* 让按钮内部的 label 在水平+垂直方向都居中 */
        lv_obj_set_flex_align(btn,
                            LV_FLEX_ALIGN_CENTER,   /* 主轴：水平居中 */
                            LV_FLEX_ALIGN_CENTER,   /* 交叉轴：垂直居中 */
                            LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_text_font(btn, &font_isdt_c8pro_18_2, 0);
        lv_obj_set_style_text_align(btn, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_bg_color(btn, child_i==current_selected ? COLOR_0066FF : COLOR_D9D9D9, 0);
        lv_obj_set_style_text_color(btn, child_i==current_selected ? COLOR_FFFFFF : COLOR_000000, 0);
            
        if (child_i==current_selected) {
            lv_obj_scroll_to_view(btn, LV_ANIM_OFF);
            // lv_obj_scroll_by(item_list, 0, -2, LV_ANIM_OFF);   // 对齐底部
            // lv_group_focus_obj(item_bg);
        }

        lv_obj_set_user_data(btn, (void*)(intptr_t)child_i);
        lv_obj_add_event_cb(btn, child_click_cb, LV_EVENT_ALL, NULL);
        

        /* 取出 button 里的 label（list_add_button 里最后一个子对象一般是 label） */
        lv_obj_t* item_text = lv_obj_get_child(btn, -1);
        if (item_text) {
            update_single_item_value(row_i, item_text, child_i);
        }
    }
    //item list 每页 ROW_NUM_PER_PAGE 行
    if (length < ROW_NUM_PER_PAGE) {
        lv_obj_add_event_cb(item_list, monitor_item_list_scroll_event_cb, LV_EVENT_SCROLL_END, NULL);

        lv_obj_t* spacer = lv_obj_create(item_list);
        lv_obj_set_size(spacer, 
            lv_pct(100), 
            (g_current_layout == LAYOUT_VER ? VER_ITEM_LIST_H : HOR_ITEM_LIST_H) - 40*length); //btn_h=40, border_w=4
        // lv_obj_set_size(spacer, 
        //     lv_pct(100), 
        //     (g_current_layout == LAYOUT_VER ? VER_ITEM_LIST_H : HOR_ITEM_LIST_H) - 40*length - 4*2); //btn_h=40, border_w=4
        lv_obj_add_style(spacer, get_bg_style(), 0);
        lv_obj_set_style_bg_color(spacer, COLOR_D9D9D9, 0);
        lv_obj_clear_flag(spacer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    }

    // lv_coord_t cur_x = lv_obj_get_x(item_list);
    // printf("row_i=%d, item_list current x=%ld\n", row_i, cur_x);

    // lv_coord_t w = lv_display_get_horizontal_resolution(NULL);
    // lv_anim_t a;
    // lv_anim_init(&a);
    // lv_anim_set_var(&a, item_list);
    // lv_anim_set_values(&a, w, 0);
    // lv_anim_set_time(&a, row_i == SET_CURRENT ? (g_current_layout == LAYOUT_HOR ? 700 : 350) : 300);        //ms
    // lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    // lv_anim_set_exec_cb(&a, anim_x_cb);
    // lv_anim_start(&a);

    return item_list;
}


/* ------------------------------------------------------------------ */
/* roller sub list                                                    */
/* ------------------------------------------------------------------ */


static void cleanup_roller_state(void)
{
    if (s_roller_timer) {
        lv_timer_del(s_roller_timer);
        s_roller_timer = NULL;
    }
    s_roller_row = -1;
    s_roller_cnt = 0;
    for (int k = 0; k < 3; k++) s_rollers[k] = NULL;
}

static void roller_apply_timer_cb(lv_timer_t *t)
{
    int row = s_roller_row;
    if (row < 0 || s_roller_cnt == 0) {
        lv_timer_del(t);
        s_roller_timer = NULL;
        return;
    }

    const uint16_t* u16option_ids; 
    batt_data_t *data = get_current_batt_data();
    layout_type_t layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int type   = data->setting_items[0];
    int status = data->setting_items[1];
    int32_t newdata = 0;

    switch (row) {
        case SET_CHEMISTRY:
            newdata = lv_roller_get_selected(s_rollers[0]);
            break;

        case SET_TASK: {
            int ui_idx = lv_roller_get_selected(s_rollers[0]);
            const int32_t *opts = get_task_setting(type);
            newdata = parse_task_string_to_int32(GetLanguageString(opts[ui_idx]));
            break;
        }

        case SET_CYC: {
            const int32_t *opts = tasksetting_display_rows[SET_CYC].sub_texts;
            newdata = opts[lv_roller_get_selected(s_rollers[0])];
            break;
        }

        case SET_CURRENT:
        case SET_CHG_CURRENT:
        case SET_DISCHG_CURRENT: {

            eTaskType_t task = (row == SET_CHG_CURRENT) ? ttCharge
                             : (row == SET_DISCHG_CURRENT) ? ttDischarge
                             : (eTaskType_t)status;
            const uint16_t *opt = get_current_setting(task, layout);
            int i = lv_roller_get_selected(s_rollers[0]);
            int d = lv_roller_get_selected(s_rollers[1]) ;
            // printf("index-0 = %d index-1 = %d\n", opt[0],  opt[1]);
            newdata = i * 1000 + d * 100 ;
            if (newdata < opt[0]) 
            {
                newdata = opt[0];
                int sel_0 = newdata / 1000;
                int sel_1 =  (newdata / 100) % 10;
                lv_roller_set_selected(s_rollers[0], sel_0, LV_ANIM_OFF);
                lv_roller_set_selected(s_rollers[1], sel_1, LV_ANIM_OFF);
            }
            if (newdata > opt[1])
            {
                newdata = opt[1];
                int sel_0 = newdata / 1000;
                int sel_1 = (newdata / 100) % 10;
                lv_roller_set_selected(s_rollers[0], sel_0, LV_ANIM_OFF);
                lv_roller_set_selected(s_rollers[1], sel_1, LV_ANIM_OFF);
            } 
            break;
        }

        case SET_CONDITION: {
                const uint16_t *opt = get_condition_setting(type, status);

    if (type == btNiMHCd && status == ttCharge) {
        int i0 = lv_roller_get_selected(s_rollers[0]);
        newdata = opt[0] + i0;
    } else {
        int idx0 = lv_roller_get_selected(s_rollers[0]);
        int idx1 = lv_roller_get_selected(s_rollers[1]);
        int idx2 = lv_roller_get_selected(s_rollers[2]);

        /* 用值数组还原真实数字，而不是 min_int + i */
        int32_t d0 = s_roller_vals[0][idx0];
        int32_t d1 = s_roller_vals[1][idx1];
        int32_t d2 = s_roller_vals[2][idx2];

        newdata = d0 * 1000 + d1 * 100 + d2 * 10;
    }

            if (newdata < opt[0]) 
            {
                newdata = opt[0];
                int sel_1 = find_idx_in_vals(s_roller_vals[1], s_roller_nvals[1], (newdata / 100) % 10);
                int sel_2 = find_idx_in_vals(s_roller_vals[2], s_roller_nvals[1], (newdata / 10) % 10);
                lv_roller_set_selected(s_rollers[1], sel_1, LV_ANIM_OFF);
                lv_roller_set_selected(s_rollers[2], sel_2, LV_ANIM_OFF);
            }
            if (newdata > opt[1])
            {
                newdata = opt[1];
                int sel_1 = find_idx_in_vals(s_roller_vals[1], s_roller_nvals[1], (newdata / 100) % 10);
                int sel_2 = find_idx_in_vals(s_roller_vals[2], s_roller_nvals[1], (newdata / 10) % 10);
                lv_roller_set_selected(s_rollers[1], sel_1, LV_ANIM_OFF);
                lv_roller_set_selected(s_rollers[2], sel_2, LV_ANIM_OFF);
            } 

break;
        }

        default:
            break;
    }

    // 持久化到电池数据结构
        data->setting_items[row - 1] = newdata;
        update_setting_row_value(row, newdata);
        // printf(">>> roller setting row(%d) save new data = %ld\n", row, newdata);

                // 更新行上显示的文本
        if(row == SET_CHEMISTRY)
        {
            int ui_index = 0;
            ui_index = find_ui_index_by_task(data->setting_items[1]);
            const int32_t* option_ids = get_task_setting(data->setting_items[0]);
            const char* value_str = GetLanguageString(option_ids[ui_index]);
            newdata = parse_task_string_to_int32(value_str);

            data->setting_items[1] = newdata;
            update_setting_row_value(SET_TASK, newdata);

            u16option_ids = get_condition_setting(data->setting_items[0],data->setting_items[1]);
            if(data->setting_items[0] != btAuto || data->setting_items[0] != btLi5V || data->setting_items[1] != ttDestroy)
            {
                if(data->setting_items[3] < u16option_ids[0] || data->setting_items[3] > u16option_ids[1] || u16option_ids[0] == 0)
                {
                    
                    data->setting_items[3] = get_suggested_condition_by_battery_type();
                }
                update_setting_row_value(SET_CONDITION, data->setting_items[3]);  
            }
                
        }
        else if(row == SET_TASK)
        {
            if(data->setting_items[1] == ttCharge || data->setting_items[1] == ttDischarge || data->setting_items[1] == ttStorage)
            {
                data->setting_items[2] = 1000;
                update_setting_row_value(SET_CURRENT, data->setting_items[2]);
            }
            
            u16option_ids = get_condition_setting(type,data->setting_items[1]);
            if(data->setting_items[0] != btAuto || data->setting_items[0] != btLi5V || data->setting_items[1] != ttDestroy)
            {
                if(data->setting_items[3] < u16option_ids[0] || data->setting_items[3] > u16option_ids[1] || u16option_ids[0] == 0)
                {
                    data->setting_items[3] = get_suggested_condition_by_battery_type();
                }
                update_setting_row_value(SET_CONDITION, data->setting_items[3]);
            }     
            
        }
        

        // 若更改了电池类型（索引 1），需要刷新相关设置行和结束条件
        if (current_selected_taskrow_idx == SET_CHEMISTRY || current_selected_taskrow_idx == SET_TASK) {
            batt_data_t* data = get_current_batt_data();
            if (data) {
                // 刷新所有设置行的可见性（例如某些类型需要隐藏/显示行）
                refresh_setting_row_visibility();
            }
        }
        


    lv_timer_del(t);
    s_roller_timer = NULL;

    // lv_refr_now(lv_display_get_default());
    // vTaskDelay(100 / portTICK_PERIOD_MS);

    // if (setting_sub_container[current_selected_taskrow_idx]) {
    //     cleanup_roller_state();
    //     lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
    // }
    // cancel_selected_setting_row();
    // s_roller_row = -1;
    // s_roller_cnt = 0;
}

static void calc_digit_range(int32_t min_v, int32_t max_v, int32_t div,
                             int *lo, int *hi)
{
    int32_t min_high = min_v / (div * 10);
    int32_t max_high = max_v / (div * 10);
    if (min_high == max_high) {
        *lo = (min_v / div) % 10;
        *hi = (max_v / div) % 10;
    } else {
        *lo = 0;
        *hi = 9;
    }
}
/* 返回选项个数；buf 为 "a\nb\nc" 形式；values 存真实值 */
static int build_digit_opts(int32_t min_v, int32_t max_v, int32_t div,
                            char *buf, size_t sz,
                            int32_t *values, int max_cnt)
{
    int lo, hi;
    calc_digit_range(min_v, max_v, div, &lo, &hi);

    int cnt = 0;
    size_t pos = 0;
    for (int d = lo; d <= hi && cnt < max_cnt; d++) {
        values[cnt++] = d;
        pos += snprintf(buf + pos, sz - pos, "%d\n", d);
    }
    if (pos > 0) buf[pos - 1] = '\0';
    return cnt;
}

// /* 生成 "0\n1\n2\n..." 到 max 的字符串 */
static void build_digit_options(char *buf, size_t sz, int from, int to)
{
    size_t pos = 0;
    for (int i = from; i <= to && pos < sz - 4; i++) {
        pos += snprintf(buf + pos, sz - pos, "%d\n", i);
    }
    if (pos > 0) buf[pos - 1] = '\0';
}


static int find_idx_in_vals(const int32_t *vals, int n, int32_t v)
{
    for (int k = 0; k < n; k++) if (vals[k] == v) return k;
    return 0;   // 不在范围内时退回第一项
}



/* 任一 roller 变化 → 重置防抖定时器 */
static void roller_value_changed_cb(lv_event_t *e)
{
    if (s_roller_timer) {
        lv_timer_reset(s_roller_timer);
    } else {
        s_roller_timer = lv_timer_create(roller_apply_timer_cb,
                                         ROLLER_APPLY_DELAY_MS, NULL);
    }
}
/* 单个 roller 创建：options 为 "a\nb\nc" 形式 */
static lv_obj_t *task_style_create_roller(lv_obj_t *parent,
                                          const char *options,
                                          uint32_t cnt,
                                          uint32_t selected,
                                          lv_coord_t width)   
{
    lv_obj_t *roller = lv_roller_create(parent);
    lv_obj_add_style(roller, get_bg_style(), 0);
    lv_obj_add_style(roller, &menu_title_label_style, 0);
    lv_obj_set_style_bg_opa(roller, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_opa(roller, LV_OPA_TRANSP, LV_PART_SELECTED);
    lv_obj_set_style_border_width(roller, 0, LV_PART_SELECTED);

    lv_roller_set_options(roller, options, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(roller, ROLLER_VISIBLE_ROW_CNT);
    lv_roller_set_selected(roller, selected, LV_ANIM_OFF);

    lv_obj_set_width(roller, width);                                  
    lv_obj_set_height(roller, ROLLER_VISIBLE_ROW_CNT * ROLLER_ROW_H);

    lv_obj_add_event_cb(roller, roller_value_changed_cb,
                        LV_EVENT_VALUE_CHANGED, NULL);
    return roller;
}

/* 创建宽度为 w、可指定样式的文本标签 */
static lv_obj_t *create_roller_text_label(lv_obj_t *parent,
                                          const char *text,
                                          lv_coord_t w,
                                          lv_style_t *style,
                                          bool ignore_layout)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_add_style(label, style, 0);
    if (ignore_layout) {
        lv_obj_add_flag(label, LV_OBJ_FLAG_IGNORE_LAYOUT);
    }
    lv_obj_set_width(label, w);
    lv_label_set_text(label, text);
    return label;
}

/* 在 base 右侧创建 “.” 分隔标签（白色，宽度 DOT_LABEL_W） */
static lv_obj_t *create_dot_after(lv_obj_t *parent, lv_obj_t *base)
{
    lv_obj_t *dot = create_roller_text_label(parent, ".", DOT_LABEL_W,
                                             &style_roller_label_white, false);
    lv_obj_align_to(dot, base, LV_ALIGN_OUT_RIGHT_MID, 0, 0);
    return dot;
}

/* 在 base 右侧创建单位标签（IGNORE_LAYOUT，可指定黑色/白色样式） */
static lv_obj_t *create_unit_after(lv_obj_t *parent, lv_obj_t *base,
                                   const char *text, lv_coord_t w,
                                   lv_style_t *style)
{
    lv_obj_t *label = create_roller_text_label(parent, text, w, style, true);
    lv_obj_align_to(label, base, LV_ALIGN_OUT_RIGHT_MID, 0, 0);
    return label;
}

/* 计算 roller 宽度：SUB_LIST_CONTENT_W 扣除后缀宽度后均分 */
static lv_coord_t calc_roller_width(int roller_cnt, lv_coord_t suffix_w)
{
    return (SUB_LIST_CONTENT_W - suffix_w) / roller_cnt;
}

/* SET_CURRENT / SET_CHG_CURRENT / SET_DISCHG_CURRENT */
static void create_current_rollers(int row_i, lv_obj_t *parent)
{
    batt_data_t *data = get_current_batt_data();
    layout_type_t layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int status = data->setting_items[1];

    eTaskType_t task = (row_i == SET_CHG_CURRENT) ? ttCharge
                     : (row_i == SET_DISCHG_CURRENT) ? ttDischarge
                     : (eTaskType_t)status;
    const uint16_t *opt = get_current_setting(task, layout);

    int32_t cur = data->setting_items[row_i - 1];
    int cur_int = cur / 1000;
    int cur_dec = (cur / 100) % 10;
    int max_int = opt[1] / 1000;
    if (cur_int > max_int) cur_int = max_int;

    lv_coord_t roller_w = calc_roller_width(2, A_LABEL_W + DOT_LABEL_W);

    char int_opts[64];
    build_digit_options(int_opts, sizeof(int_opts), 0, max_int);

    s_rollers[0] = task_style_create_roller(parent, int_opts,
                                            max_int + 1, cur_int, roller_w);
    lv_obj_align(s_rollers[0], LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *dot = create_dot_after(parent, s_rollers[0]);

    s_rollers[1] = task_style_create_roller(parent,
        "0\n1\n2\n3\n4\n5\n6\n7\n8\n9", 10, cur_dec, roller_w);
    lv_obj_align_to(s_rollers[1], dot, LV_ALIGN_OUT_RIGHT_MID, 0, 0);

    s_roller_cnt = 2;

    s_unit_label = create_unit_after(parent, s_rollers[1], "A", A_LABEL_W,
                                     &style_roller_label_black);

    
}

/* SET_CONDITION */
static void create_condition_rollers(int row_i, lv_obj_t *parent)
{
    batt_data_t *data = get_current_batt_data();
    int type   = data->setting_items[0];
    int status = data->setting_items[1];
    const uint16_t *opt = get_condition_setting(type, status);
    int32_t vol = data->setting_items[3];

    /* ---- NiMH 充电：-∆mV ---- */
    if (type == btNiMHCd && status == ttCharge) {

        static const int32_t opts[] = {3,4,5,6,7,8,9,10,11,12,13,14,15,-1};
        int len = 0;
        while (opts[len] != -1) len++;

        char buf[256] = {0};
        size_t pos = 0;
        for (int i = 0; i < len && pos < sizeof(buf) - 32; i++) {
            pos += snprintf(buf + pos, sizeof(buf) - pos, "%ld\n", (long)opts[i]);
        }
        if (pos > 0) buf[pos - 1] = '\0';

        lv_coord_t w = SUB_LIST_CONTENT_W / 3;
        int cur = get_task_list_idx(row_i);

        s_rollers[0] = task_style_create_roller(parent, buf, len, cur, w);
        s_roller_cnt = 1;

        /* 左侧 -∆ 标签 */
        lv_obj_t *minus_delta = create_roller_text_label(
            parent, "-\u2206", w, &style_roller_label_black, true);
        lv_obj_align(minus_delta, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_align_to(s_rollers[0], minus_delta, LV_ALIGN_OUT_RIGHT_MID, 0, 0);

        /* 右侧 mV 单位 */
        s_unit_label = create_unit_after(parent, s_rollers[0], "mV", w,
                                         &style_roller_label_black);
        return;
    }

    /* ---- 电压：千/百/十位 ---- */
    char opts[3][32];
    int  n[3];
    int  sel[3];
    int32_t d[3];
    int32_t vals[3];

    n[0] = build_digit_opts(opt[0], opt[1], 1000,
                            opts[0], sizeof(opts[0]),
                            s_roller_vals[0], 10);
    d[0] = vol / 1000;
    sel[0] = find_idx_in_vals(s_roller_vals[0], n[0], d[0]);

    n[1] = build_digit_opts(opt[0], opt[1], 100,
                            opts[1], sizeof(opts[1]),
                            s_roller_vals[1], 10);
    d[1] = (vol / 100) % 10;
    sel[1] = find_idx_in_vals(s_roller_vals[1], n[1], d[1]);

    n[2] = build_digit_opts(opt[0], opt[1], 10,
                            opts[2], sizeof(opts[2]),
                            s_roller_vals[2], 10);
    d[2] = (vol / 10) % 10;
    sel[2] = find_idx_in_vals(s_roller_vals[2], n[2], d[2]);

    s_roller_nvals[0] = n[0];
    s_roller_nvals[1] = n[1];
    s_roller_nvals[2] = n[2];

    // printf("vol=%ld %d %d %d\n", vol, sel[0], sel[1], sel[2]);

    lv_coord_t w = calc_roller_width(3, A_LABEL_W + DOT_LABEL_W);

    s_rollers[0] = task_style_create_roller(parent, opts[0], n[0], sel[0], w);
    lv_obj_align(s_rollers[0], LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *dot = create_dot_after(parent, s_rollers[0]);

    s_rollers[1] = task_style_create_roller(parent, opts[1], n[1], sel[1], w);
    lv_obj_align_to(s_rollers[1], dot, LV_ALIGN_OUT_RIGHT_MID, 0, 0);

    s_rollers[2] = task_style_create_roller(parent, opts[2], n[2], sel[2], w);
    lv_obj_align_to(s_rollers[2], s_rollers[1], LV_ALIGN_OUT_RIGHT_MID, 0, 0);

    s_roller_cnt = 3;

    /* V 单位靠右 */
    s_unit_label = create_unit_after(parent, s_rollers[2], "V", A_LABEL_W,
                                     &style_roller_label_black);

    
}


/* SET_CHEMISTRY / SET_TASK / SET_CYC */
static void create_enum_roller(int row_i, lv_obj_t *parent)
{
    const int32_t *opts;
    if (row_i == SET_CHEMISTRY) {
        opts = tasksetting_display_rows[SET_CHEMISTRY].sub_texts;
    } else if (row_i == SET_TASK) {
        batt_data_t *data = get_current_batt_data();
        opts = get_task_setting(data->setting_items[0]);
    } else {
        opts = tasksetting_display_rows[SET_CYC].sub_texts;
    }

    int len = 0;
    while (opts[len] != -1) len++;

    char buf[256] = {0};
    size_t pos = 0;
    for (int i = 0; i < len && pos < sizeof(buf) - 32; i++) {
        const char *s = (row_i == SET_CYC)
                      ? NULL
                      : GetLanguageString(opts[i]);
        if (s) {
            pos += snprintf(buf + pos, sizeof(buf) - pos, "%s\n", s);
        } else {
            pos += snprintf(buf + pos, sizeof(buf) - pos, "%ld\n", (long)opts[i]);
        }
    }
    if (pos > 0) buf[pos - 1] = '\0';

    int cur = get_task_list_idx(row_i);
    s_rollers[0] = task_style_create_roller(parent, buf, len, cur,
                                            SUB_LIST_CONTENT_W);
    lv_obj_align(s_rollers[0], LV_ALIGN_CENTER, 0, 0);
    s_roller_cnt = 1;

}



static void task_style_update_highlight_bar(void)
{
    if (!s_highlight_bar || !lv_obj_is_valid(s_highlight_bar)) return;
    if (s_roller_cnt <= 0) return;
    for (int k = 0; k < s_roller_cnt; k++) {
        if (!s_rollers[k] || !lv_obj_is_valid(s_rollers[k])) return;
    }

    lv_obj_t *parent = lv_obj_get_parent(s_highlight_bar);
    lv_obj_update_layout(parent);

    /* 用内容区坐标，而不是外框, 去除影响： 父对象 item_list 的 border + pad：menu_sub_list_style 里的 border_width 4，可能的 pad_row/pad_column ，roller 自身的 border + pad */
    lv_area_t first, last;
    lv_obj_get_content_coords(s_rollers[0], &first);
    lv_obj_get_content_coords(s_rollers[s_roller_cnt - 1], &last);

    /* 中间行中心 = 内容区垂直中心 */
    lv_coord_t content_h = first.y2 - first.y1 + 1;
    lv_coord_t row_h     = content_h / ROLLER_VISIBLE_ROW_CNT;
    lv_coord_t y_center  = first.y1 + content_h / 2;

    // lv_area_t bar_area = {
    //     .x1 = first.x1 + 2,
    //     .x2 = last.x2  - 2,
    //     .y1 = y_center - row_h / 2,
    //     .y2 = y_center + row_h / 2 - 1,
    // };
    /* 横向：从第一个 roller 左，到 A 的左（含 .） */
    lv_coord_t x1 = first.x1;
    lv_coord_t x2;
    if (s_unit_label && lv_obj_is_valid(s_unit_label)) {
        lv_area_t a_coords;
        lv_obj_get_coords(s_unit_label, &a_coords);
        x2 = a_coords.x1 - 1;
    } else {
        x2 = last.x2;
    }

    lv_area_t bar_area = {
        .x1 = x1,
        .x2 = x2,
        .y1 = y_center - row_h / 2,
        .y2 = y_center + row_h / 2 - 1,
    };

    /* 父内容区左上角，作为 set_pos 的基准 */
    lv_area_t parent_content;
    lv_obj_get_content_coords(parent, &parent_content);
    lv_area_move(&bar_area, -parent_content.x1, -parent_content.y1);

    lv_obj_set_pos(s_highlight_bar, bar_area.x1, bar_area.y1);
    lv_obj_set_size(s_highlight_bar,
        bar_area.x2 - bar_area.x1 + 1,
        bar_area.y2 - bar_area.y1 + 1);
    // lv_obj_set_size(s_highlight_bar,
    //     123 - 4*2,
    //     bar_area.y2 - bar_area.y1 + 1);

}

static lv_obj_t *task_style_create_highlight_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_add_flag(bar, LV_OBJ_FLAG_IGNORE_LAYOUT);   //脱离 flex 管理
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(bar, COLOR_0066FF, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_100, 0);       
    // lv_obj_set_style_radius(bar, 8, 0);
    lv_obj_set_style_border_width(bar, 0, 0);


// lv_obj_t *l = lv_label_create(bar);
// lv_obj_set_style_border_width(l, 1, 0);
// lv_label_set_text(l, ".");
// lv_obj_set_style_text_color(l, COLOR_FFFFFF, 0);
// lv_obj_center(l);


    return bar;
}


/**
 * @brief 创建菜单页面子列表、任务设置子列表
 * @param row_i 父列表的点击行索引
 * @return 返回 子列表
 */
static lv_obj_t* add_item_list_roller(int row_i)
{
    lv_obj_t* item_list = setting_sub_container[row_i];
    if (item_list != NULL && lv_obj_is_valid(item_list)) return NULL;
    if (item_list) lv_delete_layout(&item_list);

    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];

    item_list = task_style_create_sub_list(s_root, g_current_layout);

    /* 清空 roller 状态 */
    s_roller_row = row_i;
    s_roller_cnt = 0;
    for (int k = 0; k < 3; k++) s_rollers[k] = NULL;

    //高亮条
    s_highlight_bar = task_style_create_highlight_bar(item_list);

    if (row_i == SET_CURRENT || row_i == SET_CHG_CURRENT || row_i == SET_DISCHG_CURRENT) {
        create_current_rollers(row_i, item_list);
    } else if (row_i == SET_CONDITION) {
        create_condition_rollers(row_i, item_list);
    } else {
        create_enum_roller(row_i, item_list);
    }

    //高亮条定位
    task_style_update_highlight_bar();   


    return item_list;
}


/* ------------------------------------------------------------------ */
/* main list                                                          */
/* ------------------------------------------------------------------ */



//取消选中的父项行背景
static void cancel_selected_setting_row(){

    if (current_selected_taskrow_idx == 0) return;
    lv_obj_set_style_bg_opa(setting_mainlist[current_selected_taskrow_idx].row_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_color(setting_mainlist[current_selected_taskrow_idx].row_cont, COLOR_CLEAR, 0);

    lv_obj_set_style_img_recolor(setting_mainlist[current_selected_taskrow_idx].title_img, COLOR_4D4D4D, 0);
    lv_obj_set_style_text_color(setting_mainlist[current_selected_taskrow_idx].title_label, COLOR_4D4D4D, 0);

}


//增加选中的父项行背景
static void update_setting_row_bg(int new_row){

    cancel_selected_setting_row();

    lv_obj_set_style_bg_opa(setting_mainlist[new_row].row_cont, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(setting_mainlist[new_row].row_cont, COLOR_808080, 0);

    lv_obj_set_style_img_recolor(setting_mainlist[new_row].title_img, COLOR_FFFFFF, 0);
    lv_obj_set_style_text_color(setting_mainlist[new_row].title_label, COLOR_FFFFFF, 0);

}

//根据电池类型获取建议的结束条件
static int32_t get_suggested_condition_by_battery_type(void) {
    batt_data_t* data = &g_batt_data[com_panel_cfg.current_batt_idx];
    if (!data) return 0;  // 错误：无数据

    int type = data->setting_items[0];
    int status = data->setting_items[1];
    // printf("get_suggested_condition com_panel_cfg.current_batt_idx=%d, %d %d\n", com_panel_cfg.current_batt_idx, type, status);

    switch(type) {
        case btLiHv: 
            if(status == ttCharge)
                return 4350;
            else if(status == ttDischarge || status == ttCycle || status == ttAnalysis || status == ttActivate)
                return 3300;
            else if(status == ttStorage)
                return 3800;
            else
                return 4350;
        case btLiIon:
            if(status == ttCharge)
                return 4200;
            else if(status == ttDischarge || status == ttCycle || status == ttAnalysis || status == ttActivate)
                return 3100;
            else if(status == ttStorage)
                return 3700;
            else
                return 4200;
        case btLiFe:
            if(status == ttCharge)
                return 3650;
            else if(status == ttDischarge || status == ttCycle || status == ttAnalysis || status == ttActivate)
                return 2900;
            else if(status == ttStorage)
                return 3200;
            else
                return 3650;
        case btNiMHCd:
            if(status == ttCharge)
                return 5;
            else if(status == ttDischarge || status == ttCycle || status == ttAnalysis || status == ttActivate)
                return 900;
            else
                return 5;
        case btNiZn:
            if(status == ttCharge)
                return 1900;
            else if(status == ttDischarge || status == ttCycle || status == ttAnalysis || status == ttActivate)
                return 1300;
            else if(status == ttStorage)
                return 1500;
            else
                return 1900;
        default: return 0;   // 未知类型
    }
}



//将任务字符串转为对应索引
int32_t parse_task_string_to_int32(const char* str) {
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
int find_ui_index_by_task(int32_t task_value) 
{
    batt_data_t* batt_data = &g_batt_data[com_panel_cfg.current_batt_idx];
    int type = batt_data->setting_items[0]; // 第0项是电池类型索引

    // 获取当前电池类型对应的任务选项ID列表（以0结尾）
    const int32_t* option_ids = get_task_setting(type);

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

    // printf("type=%d, target_str_id=%ld, task_value=%ld\n", type, target_str_id, task_value);

    // 在 option_ids 中查找匹配的ID（数组以0结尾）
    for (int i = 0; option_ids[i] != -1; ++i) {
        if (option_ids[i] == (uint32_t)target_str_id) {
            return i;   // 返回选项索引
        }
    }

    // printf(">>> task_value=%ld (str_id=%ld) not found in option_ids\n", task_value, target_str_id);
    return 0;  // 默认返回索引0（第一个选项）
}



//更新主列表 value 
void update_setting_row_value(int setting_row_idx, int data) {
    // 检查该行是否可见
    if (lv_obj_has_flag(setting_mainlist[setting_row_idx].row_cont, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }

    const int32_t* option_ids;
    char new_text[32] = {0};
    const char* current_text = lv_label_get_text(setting_mainlist[setting_row_idx].value_label);
    batt_data_t* batt_data = get_current_batt_data();
    int type = batt_data->setting_items[0]; // 第0项是电池类型索引
    int status = batt_data->setting_items[1]; 

    switch (setting_row_idx) {
        case SET_CHEMISTRY: // Chemistry
            option_ids = tasksetting_display_rows[setting_row_idx].sub_texts;
            snprintf(new_text, sizeof(new_text), "%s", GetLanguageString(option_ids[data]));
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
            option_ids = get_task_setting(type);
            int actual_ui_idx = find_ui_index_by_task(data);
            snprintf(new_text, sizeof(new_text), "%s", GetLanguageString(option_ids[actual_ui_idx]));
            break;

        case SET_CONDITION: // Condition

            if(type != btAuto || type != btLi5V)
            {
                if(type != btNiMHCd || status != ttCharge)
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
        // printf("update_setting_row_value, row = %d, data = %d \n", setting_row_idx, data);
        lv_label_set_text(setting_mainlist[setting_row_idx].value_label, new_text);
    }
}



static void monitor_main_list_scroll_event_cb(lv_event_t *e)
{
    lv_obj_t* obj = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_SCROLL_END)
    {
        printf("lv_obj_scroll_to_y \n");
        // 强制归零，防止弹性回弹残留
        lv_obj_scroll_to_y(obj, 0, LV_ANIM_OFF);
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
static void refresh_setting_row_visibility(void) {

    batt_data_t* data = get_current_batt_data();
    int battery_type = data->setting_items[0];
    int task = data->setting_items[1]; 

    // 1. 隐藏所有设置行（从行1到行 MAX_SETTING_ROW_COUNT-2，不隐藏标题行和开始按钮）
    for (int i = 1; i < MAX_SETTING_ROW_COUNT - 1; i++) {
        set_obj_visibility(setting_mainlist[i].row_cont, false);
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
            } else if (task == ttDestroy) {     // 销毁
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_START);
            }
            break;

        case btLi5V:   // 1.5V Lilon
            if (task == ttCharge || task == ttDestroy) {
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_START);
            }
            break;

        default:   // 其他类型
            if (task == ttCycle) {            // 循环
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_CONDITION); ADD_ROW(SET_CHG_CURRENT); ADD_ROW(SET_DISCHG_CURRENT); ADD_ROW(SET_CYC); ADD_ROW(SET_START);
            } else if (task == ttAnalysis || task == ttActivate) {     // 分析、激活
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_CONDITION); ADD_ROW(SET_CHG_CURRENT); ADD_ROW(SET_DISCHG_CURRENT); ADD_ROW(SET_START);
            }else if (task == ttDestroy) {     // 销毁
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_START);
            } else {                    // 其他任务：充电、放电、存储等
                ADD_ROW(SET_CHEMISTRY); ADD_ROW(SET_TASK); ADD_ROW(SET_CURRENT); ADD_ROW(SET_CONDITION); ADD_ROW(SET_START);
            }
            break;
    }

    #undef ADD_ROW   // 取消宏定义，避免污染


    printf("row visibility  type = %d, task = %d, visible_count= %d\n", battery_type, task, visible_count);

    //实现子对象总高度小于可视高度，仍可上下滚动
    lv_obj_set_style_pad_bottom(task_setting_text_cont, visible_count > (ROW_NUM_PER_PAGE-1) ? 0 : (5-visible_count)*40, 0);
    if (visible_count < (ROW_NUM_PER_PAGE-1)) {
        lv_obj_add_event_cb(task_setting_text_cont, monitor_main_list_scroll_event_cb, LV_EVENT_SCROLL_END, NULL);
    }else{
        lv_obj_remove_event_cb(task_setting_text_cont, monitor_main_list_scroll_event_cb);
    }

    
    // 3. 遍历可见行列表，设置为可见
    for (int i = 0; i < visible_count; i++) {
        int row = visible_rows[i];
        // 安全检查，防止越界
        if (row >= 1 && row < MAX_SETTING_ROW_COUNT) {
            set_obj_visibility(setting_mainlist[row].row_cont, true);
        } else {
            printf("ERROR: invalid row %d in visible_rows\n", row);
        }
    }


    // 更新所有设置行的值（只更新可见行）
    for (int row = 1; row < MAX_SETTING_ROW_COUNT - 1; row++) {
        int new_data;
        if (row == SET_DISCHG_CURRENT)
        {
            new_data = 100;     //放电电流
        }else if (row == SET_CYC)
        {
            new_data = 5;       //循环次数
        }else
        {
            new_data = data->setting_items[row - 1];
        }
        update_setting_row_value(row, new_data);
    }

}

/* ------------------------------------------------------------------ */
/* event                                                         */
/* ------------------------------------------------------------------ */


// 任务设置父项行的点击事件
static void row_click_event_cb(lv_event_t *e)
{
    lv_obj_t* parent_btn = lv_event_get_target(e);
    task_settingrow_type_t row_i = (task_settingrow_type_t)(intptr_t)lv_obj_get_user_data(parent_btn);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED)
    {
        if(row_i == MAX_SETTING_ROW_COUNT - 1){
            int battI = com_panel_cfg.current_batt_idx;
            TaskContent_t TaskContent;
            
            TaskContent.BatteryType = g_batt_data[battI].setting_items[0];

            TaskContent.Task = g_batt_data[battI].setting_items[1];
            if(TaskContent.Task == ttCharge || TaskContent.Task == ttStorage)
            {
                TaskContent.ChargeCurrent = g_batt_data[battI].setting_items[2];
                TaskContent.ChargeVoltage = g_batt_data[battI].setting_items[3];
            }
            else if(TaskContent.Task == ttDischarge)
            {
                TaskContent.DischargeCurrent = g_batt_data[battI].setting_items[2];
                TaskContent.DischargeVoltage = g_batt_data[battI].setting_items[3];
            }
            else if(TaskContent.Task == ttCycle || TaskContent.Task == ttAnalysis || TaskContent.Task == ttActivate)
            {
                TaskContent.ChargeCurrent = g_batt_data[battI].setting_items[4];
                TaskContent.DischargeCurrent = g_batt_data[battI].setting_items[5];
                TaskContent.DischargeVoltage = g_batt_data[battI].setting_items[3];
            }

            TaskContent.TaskCommand = tcStart;
            g_batt_data[battI].work_status = g_batt_data[battI].setting_items[1];
            printf(">>> start task %d: BatteryType:%d Task:%d Current:%d Voltage:%d\n",battI,TaskContent.BatteryType,TaskContent.Task,TaskContent.ChargeCurrent,TaskContent.ChargeVoltage);

            if(g_batt_data[battI].BatteryLoad)
            {
                // set_slave_work_task(com_panel_cfg.selected,com_panel_cfg.current_batt_idx,TaskContent);
            }

            lv_obj_send_event(lv_obj_get_child(setting_mainlist[0].row_cont, 0), LV_EVENT_CLICKED,NULL);

            return;

        }

        lv_obj_t* clicked_list = setting_sub_container[row_i];

        // printf("current_selected_taskrow_idx = %d, row_i = %d\n", current_selected_taskrow_idx, row_i);
        // ---------- 1. 点击的是当前展开的行 → 删除子列表 ----------
        if (current_selected_taskrow_idx == row_i && clicked_list) {
            printf(">>> delete current_list\n");
            lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
            cancel_selected_setting_row();
            return;
        }
      
        // ---------- 2. 点击的是新行 → 先删除旧行 ----------
        // 点击了新行 -> 先隐藏旧行
        if (current_selected_taskrow_idx > 0 && current_selected_taskrow_idx < MAX_SETTING_ROW_COUNT) {
            lv_obj_t* old_list = setting_sub_container[current_selected_taskrow_idx];
            if (old_list && lv_obj_is_valid(old_list)) {
                printf(">>> delete old_list\n");
                // 如果已经可见，滑出并隐藏
                cancel_selected_setting_row();
                cleanup_roller_state();
                lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
                return;
            }
        }


        // ---------- 3. 创建并展开新行 ----------
        // 获取当前行的子容器
        if (!clicked_list) {
            printf(">>> first build setting_item_list (true=1)%d\n", is_create_by_list_btn);

            if (is_create_by_list_btn){
                //使用 lv_list_add_button 创建子项列表
                setting_sub_container[row_i] = add_item_list(row_i);
            }else{
                //roller item list
                setting_sub_container[row_i] = add_item_list_roller(row_i);
            }
            
            clicked_list = setting_sub_container[row_i];
        }

        // printf(">>> update current_selected_taskrow_idx\n");

        // 更新背景并显示新行
        update_setting_row_bg(row_i);
        current_selected_taskrow_idx = row_i;

    }
}


static void setting_panel_back_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        printf("setting panel back to other panel, current_selected_taskrow_idx=%d\n", current_selected_taskrow_idx);

        //显示子列表时退出，需要删除子列表
        if (setting_sub_container[current_selected_taskrow_idx]){
            cleanup_roller_state();
            lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
        }
        lv_delete_layout(&s_root);

        build_batt_panel_cb();
    }

}

static void monitor_scroll_event_cb(lv_event_t *e)
{
    // lv_obj_t* obj = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_SCROLL)
    {
        // printf("-》》》 Scrolling, current_selected_taskrow_idx=%d \n", current_selected_taskrow_idx);
        //显示子列表时，需要删除子列表
        if (current_selected_taskrow_idx > 0 && setting_sub_container[current_selected_taskrow_idx]){
            cleanup_roller_state();
            lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);

            cancel_selected_setting_row();
        }
    }

}

/* ------------------------------------------------------------------ */
/* public API                                                         */
/* ------------------------------------------------------------------ */


lv_obj_t *task_panel_create(lv_obj_t *parent)
{
    if (!parent) parent = lv_scr_act();

    s_root = task_style_create_root(parent);
    // // pivot 依赖屏幕尺寸，留 create
    // lv_obj_set_style_transform_pivot_x(s_root, 320, 0);
    // lv_obj_set_style_transform_pivot_y(s_root, -240, 0);

    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];

    int idx_max = g_current_layout == LAYOUT_VER ? 4 : 2;
    int ui_batt_idx = com_panel_cfg.current_batt_idx - (com_panel_cfg.selected * MAX_BATT_CNT_IN_COM) - (g_current_layout == LAYOUT_VER ? 0 : 4);

    lv_obj_t* obj = task_style_create_bar_bg(s_root, g_current_layout);
    lv_obj_t* bar_row = task_style_create_bar_row(obj, g_current_layout);

    for (int batt_idx = 0; batt_idx < idx_max; batt_idx++) {
        task_style_create_bar_item(bar_row, batt_idx == ui_batt_idx,
            g_current_layout == LAYOUT_VER ? batt_idx : 0,
            g_current_layout == LAYOUT_VER ? 0 : batt_idx);
    }

    lv_obj_t* content_bg = task_style_create_content_bg(s_root, g_current_layout);

    setting_mainlist[0].row_cont = task_style_create_title_row(content_bg);

    setting_mainlist[0].title_img =
        task_style_create_title_icon(setting_mainlist[0].row_cont,
                                     tasksetting_display_rows[0].main_img);
    lv_obj_add_event_cb(setting_mainlist[0].title_img,
                        setting_panel_back_cb, LV_EVENT_ALL, NULL);

    setting_mainlist[0].title_label =
        task_style_create_title_label(setting_mainlist[0].row_cont,
            GetLanguageString(tasksetting_display_rows[0].main_text));

    task_setting_text_cont = task_style_create_scroll_list(content_bg, g_current_layout);
    lv_obj_add_event_cb(task_setting_text_cont, monitor_scroll_event_cb,
                        LV_EVENT_SCROLL, NULL);

    for (int i = 1; i < MAX_SETTING_ROW_COUNT; i++) {
        setting_mainlist[i].row_cont = task_style_create_row_cont(task_setting_text_cont);
        lv_obj_set_user_data(setting_mainlist[i].row_cont, (void*)(intptr_t)i);
        lv_obj_add_event_cb(setting_mainlist[i].row_cont, row_click_event_cb,
                            LV_EVENT_ALL, NULL);

        setting_mainlist[i].title_img =
            task_style_create_row_icon(setting_mainlist[i].row_cont,
                                       tasksetting_display_rows[i].main_img);

        setting_mainlist[i].title_label =
            task_style_create_row_title_label(setting_mainlist[i].row_cont,
                GetLanguageString(tasksetting_display_rows[i].main_text));

        if (i != MAX_SETTING_ROW_COUNT - 1) {
            setting_mainlist[i].value_label =
                task_style_create_row_value_label(setting_mainlist[i].row_cont);
            task_style_create_row_arrow(setting_mainlist[i].row_cont);
        }
    }

    refresh_setting_row_visibility();
    return s_root;
}
