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


static void refresh_setting_row_visibility(void);
int32_t parse_task_string_to_int32(const char* str);
static void cancel_selected_setting_row();
static int32_t get_suggested_condition_by_battery_type(void);
int find_ui_index_by_task(int32_t task_value);
void update_setting_row_value(int setting_row_idx, int data);



/* ------------------------------------------------------------------ */
/* helpers                                                         */
/* ------------------------------------------------------------------ */


// 获取当前操作的电池数据结构体
static batt_data_t* get_current_batt_data(void) {
    int batt_idx = com_panel_cfg.current_batt_idx;
    if (batt_idx >= MAX_BATT_TOTAL_COUNT) return &g_batt_data[0]; 
    return &g_batt_data[batt_idx];
}    


//获取电流条件
uint16_t *get_current_setting(eTaskType_t work_status,layout_type_t g_current_layout)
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
uint16_t *get_condition_setting(eBatteryType_t batt_type,eTaskType_t work_status)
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
            u16option_ids = get_current_setting(status, g_current_layout);
            if (ui_idx == 0 && u16option_ids[0] == 0){
                snprintf(buf, sizeof(buf), "%s", GetLanguageString(STR_AUTO));
            }else{
                snprintf(buf, sizeof(buf), "%.2fA", ui_idx * 0.1f + u16option_ids[0] * 0.001f);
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
            snprintf(buf, sizeof(buf), "%ld",  option_ids[ui_idx]);
            break;

        default:
            break;
    }

    lv_label_set_text(label, buf);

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
        const uint16_t* option_ids = get_current_setting(status,g_current_layout);
        length = (option_ids[1] - option_ids[0]) / 100 + 1;    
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

    lv_coord_t w = lv_display_get_horizontal_resolution(NULL);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, item_list);
    lv_anim_set_values(&a, w, 0);
    lv_anim_set_time(&a, row_i == SET_CURRENT ? (g_current_layout == LAYOUT_HOR ? 700 : 350) : 300);        //ms
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&a, anim_x_cb);
    lv_anim_start(&a);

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
    
    // else if (code == LV_EVENT_SCROLL){
    //   // printf("-》》》 Scrolling, current_selected_taskrow_idx=%d \n", current_selected_taskrow_idx);
    //     //显示子列表时，需要删除子列表
    //     if (current_selected_taskrow_idx > 0 && setting_sub_container[current_selected_taskrow_idx]){
    //         lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);

    //         cancel_selected_setting_row();
    //     }
    // }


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
                printf("start slave work task");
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
                lv_delete_layout(&setting_sub_container[current_selected_taskrow_idx]);
                return;
            }
        }


        // ---------- 3. 创建并展开新行 ----------
        // 获取当前行的子容器
        if (!clicked_list) {
            // printf(">>> first build setting_item_list\n");
            setting_sub_container[row_i] = add_item_list(row_i);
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
    
    s_root = lv_obj_create(parent);
    lv_obj_set_size(s_root, lv_pct(100), lv_pct(100));
    lv_obj_add_style(s_root, get_bg_style(), 0);
    lv_obj_clear_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_root, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(s_root, SCREEN_PAD, 0);
    lv_obj_set_scrollbar_mode(s_root, LV_SCROLLBAR_MODE_OFF);
    lv_obj_align(s_root, LV_ALIGN_CENTER, 0, 0);
    //设置变换支点到右上角，想让支点在左上角，就改成 (-bg_w/2, -bg_h/2)；想右下角就 (bg_w/2, bg_h/2)
    lv_obj_set_style_transform_pivot_x(s_root,  320, 0);    // 向右 → 右边缘 bg_w / 2
    lv_obj_set_style_transform_pivot_y(s_root,  -240, 0);   // 向上 → 上边缘 -bg_h / 2

    
    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int idx_max = g_current_layout == LAYOUT_VER ? 4 : 2;
    int ui_batt_idx = com_panel_cfg.current_batt_idx - (com_panel_cfg.selected * MAX_BATT_CNT_IN_COM) - (g_current_layout == LAYOUT_VER ? 0 : 4);

    //避免 bar_row 透出底层对象
    lv_obj_t* obj = lv_obj_create(s_root);
    lv_obj_set_size(obj, 
        g_current_layout == LAYOUT_VER ? 320-SCREEN_PAD*2 : SCREEN_PAD+LINE_H+10, 
        g_current_layout == LAYOUT_VER ? SCREEN_PAD+LINE_H+10 : HOR_ITEM_LIST_H); //pad+h+圆角10
        lv_obj_add_style(obj, get_bg_style(), 0);
    lv_obj_set_style_bg_color(obj, COLOR_000000, 0);
    lv_obj_align(obj, g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_RIGHT_MID, 0, 0);

    lv_obj_t* bar_row = lv_obj_create(obj);
    lv_obj_set_size(bar_row, 
        g_current_layout == LAYOUT_VER ? 320-SCREEN_PAD*2 : LINE_H, 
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
        lv_obj_set_size(content_bg, 320-SCREEN_PAD*2, VER_ITEM_LIST_H);    //320-4,240-4-4                   
        lv_obj_align(content_bg, LV_ALIGN_BOTTOM_MID, 0, 0);

    }else{
        lv_obj_set_size(content_bg, 320-SCREEN_PAD*3-LINE_H, HOR_ITEM_LIST_H);    //320-4-4,240-4             
        lv_obj_align(content_bg, LV_ALIGN_LEFT_MID, 0, 0);
    }

    setting_mainlist[0].row_cont = lv_obj_create(content_bg);
    lv_obj_add_style(setting_mainlist[0].row_cont, get_bg_style(), 0);
    lv_obj_set_size(setting_mainlist[0].row_cont, lv_pct(100), TITLE_ROW_H);
    lv_obj_set_style_bg_color(setting_mainlist[0].row_cont, COLOR_F2F2F2, 0);
    lv_obj_set_style_bg_opa(setting_mainlist[0].row_cont, LV_OPA_100, 0);
    lv_obj_align(setting_mainlist[0].row_cont, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(setting_mainlist[0].row_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(setting_mainlist[0].row_cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_left(setting_mainlist[0].row_cont, 7, 0);                  //title_img 与父级间距
    lv_obj_set_style_pad_right(setting_mainlist[0].row_cont, 35, 0); 
    lv_obj_clear_flag(setting_mainlist[0].row_cont, LV_OBJ_FLAG_CLICK_FOCUSABLE);    // 清除焦点事件，绑定点击回调

    // 图像
    setting_mainlist[0].title_img = lv_image_create(setting_mainlist[0].row_cont);
    lv_obj_set_style_image_recolor_opa(setting_mainlist[0].title_img, LV_OPA_COVER, 0);
    lv_img_set_src(setting_mainlist[0].title_img, tasksetting_display_rows[0].main_img);
    lv_obj_set_style_img_recolor(setting_mainlist[0].title_img, COLOR_808080, 0);
    lv_obj_set_style_translate_x(setting_mainlist[0].title_img, -7, 0);
    // lv_image_set_inner_align(setting_mainlist[0].title_img, LV_IMAGE_ALIGN_LEFT_MID);   //调整内容层：实际的图像像素，它在对象内部的显示位置
    //扩大点击范围
    lv_obj_set_style_pad_left(setting_mainlist[0].title_img, 15, 0);
    lv_obj_set_style_pad_right(setting_mainlist[0].title_img, 15, 0);
    lv_obj_set_style_pad_top(setting_mainlist[0].title_img, 12, 0);
    lv_obj_set_style_pad_bottom(setting_mainlist[0].title_img, 12, 0);

    lv_obj_add_flag(setting_mainlist[0].title_img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(setting_mainlist[0].title_img, setting_panel_back_cb, LV_EVENT_ALL, NULL);


    // 标题
    setting_mainlist[0].title_label = lv_label_create(setting_mainlist[0].row_cont);
    lv_obj_set_style_text_color(setting_mainlist[0].title_label, COLOR_333333, 0);
    lv_obj_set_style_text_font(setting_mainlist[0].title_label, &font_isdt_c8pro_18_2, 0);
    lv_obj_set_style_text_align(setting_mainlist[0].title_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_right(setting_mainlist[0].title_label, 23, 0);
    lv_label_set_text(setting_mainlist[0].title_label, GetLanguageString(tasksetting_display_rows[0].main_text));
    lv_obj_set_flex_grow(setting_mainlist[0].title_label, 1);


    // 文本行容器（可滚动）: 父容器使用 Flex 布局支持滚动
    task_setting_text_cont = lv_obj_create(content_bg);
    lv_obj_add_style(task_setting_text_cont, get_bg_style(), 0);
    lv_obj_set_style_bg_color(task_setting_text_cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(task_setting_text_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(task_setting_text_cont, LV_SCROLLBAR_MODE_OFF); 
    lv_obj_set_style_clip_corner(task_setting_text_cont, true, 0);
    lv_obj_set_style_pad_row(task_setting_text_cont, 0, 0);
    lv_obj_set_flex_flow(task_setting_text_cont, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align( task_setting_text_cont,  LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(task_setting_text_cont, LV_ALIGN_TOP_MID, 0, TITLE_ROW_H);
    lv_obj_set_size(task_setting_text_cont, 
        lv_pct(100), 
        g_current_layout == LAYOUT_VER ? VER_ITEM_LIST_H-TITLE_ROW_H : HOR_ITEM_LIST_H-TITLE_ROW_H);  //可视高度=实际高度 - 标题行高度37
    lv_obj_add_event_cb(task_setting_text_cont, monitor_scroll_event_cb, LV_EVENT_SCROLL, NULL);

    // 循环创建
    for (int i = 1; i < MAX_SETTING_ROW_COUNT; i++) {
        setting_mainlist[i].row_cont = lv_obj_create(task_setting_text_cont);
        lv_obj_set_size(setting_mainlist[i].row_cont, lv_pct(100), 41); 
        lv_obj_add_style(setting_mainlist[i].row_cont, get_bg_style(), 0);
        lv_obj_set_style_bg_color(setting_mainlist[i].row_cont, COLOR_CLEAR, 0);
        lv_obj_set_style_bg_opa(setting_mainlist[i].row_cont, LV_OPA_TRANSP, 0);
        lv_obj_set_flex_flow(setting_mainlist[i].row_cont, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(setting_mainlist[i].row_cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_left(setting_mainlist[i].row_cont, 9, 0);
        lv_obj_set_style_pad_right(setting_mainlist[i].row_cont, 9, 0);
        lv_obj_set_style_pad_column(setting_mainlist[i].row_cont, 0, 0);

        lv_obj_clear_flag(setting_mainlist[i].row_cont, LV_OBJ_FLAG_CLICK_FOCUSABLE); //滚动时不触发焦点事件 LV_EVENT_FOCUSED
        lv_obj_set_user_data(setting_mainlist[i].row_cont, (void*)(intptr_t)i);//使用 intptr_t 保证可移植性
        lv_obj_add_event_cb(setting_mainlist[i].row_cont, row_click_event_cb, LV_EVENT_ALL, NULL);

        // --- 图像 ---
        setting_mainlist[i].title_img = lv_image_create(setting_mainlist[i].row_cont);
        lv_image_set_src(setting_mainlist[i].title_img, tasksetting_display_rows[i].main_img);
        lv_obj_set_style_image_recolor_opa(setting_mainlist[i].title_img, LV_OPA_COVER, 0);
        lv_obj_set_style_image_recolor(setting_mainlist[i].title_img, COLOR_4D4D4D, 0);
        lv_obj_set_style_margin_right(setting_mainlist[i].title_img, 15, 0);

        // --- 文本标签 1 ---
        setting_mainlist[i].title_label = lv_label_create(setting_mainlist[i].row_cont);
        lv_obj_set_style_text_color(setting_mainlist[i].title_label, COLOR_4D4D4D, 0);
        lv_label_set_text(setting_mainlist[i].title_label, GetLanguageString(tasksetting_display_rows[i].main_text));
        lv_obj_set_style_text_font(setting_mainlist[i].title_label, &font_isdt_c8pro_18_2, 0);
        lv_obj_set_flex_grow(setting_mainlist[i].title_label, 1); // 撑满剩余空间 → 右侧元素自动贴右
        if (GetCurrentLanguage() == LANGUAGE_SPA && i == SET_CONDITION)
            lv_obj_set_style_text_letter_space(setting_mainlist[i].title_label, -1, 0); // 缩小字间距


        if(i != MAX_SETTING_ROW_COUNT-1){
            // // --- 文本标签 2 ---
            setting_mainlist[i].value_label = lv_label_create(setting_mainlist[i].row_cont);
            lv_obj_set_style_text_color(setting_mainlist[i].value_label, COLOR_000000, 0);
            lv_label_set_text(setting_mainlist[i].value_label, "--");
            lv_obj_set_style_text_font(setting_mainlist[i].value_label, &font_isdt_c8pro_18_2, 0);
            lv_obj_set_style_margin_right(setting_mainlist[i].value_label, 9, 0);  

            lv_obj_t* right_arrow = lv_image_create(setting_mainlist[i].row_cont);
            lv_image_set_src(right_arrow, &img_right_arrow);
            lv_obj_set_style_image_recolor_opa(right_arrow, LV_OPA_COVER, 0);
            lv_obj_set_style_image_recolor(right_arrow, COLOR_000000, 0);
        }

    }

    refresh_setting_row_visibility();

    return s_root;

}