/**
* @file    menu_panel.c
* @brief   
*
*/

#include "menu_panel.h"
#include "page_main_v3.h"
#include "../../assets/font/font_defines.h"
#include "assets/img/image_defines.h"
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include <stdio.h>
#include <ctype.h>

#define TITLE_ROW_H                     37
#define ROW_NUM_PER_PAGE                6                               //每页最多显示的行数

 
typedef enum {
    MENU_VOLUME = 1,
    MENU_BRIGHTNESS,
    MENU_CAPACITY_LIMIT,
    MENU_ACTIVATE_CHARGING, 
    MENU_LANGUAGE,
    MENU_SELFTEST,
    MENU_RESTORE, 
    MENU_SYSINFO,
    MENU_COUNT
} menu_row_type_t;  

typedef struct {
    lv_obj_t* row_cont;
    lv_obj_t* title_img;
    lv_obj_t* title_label;
    lv_obj_t* value_label;
    lv_obj_t* value_img;
    lv_obj_t* line;
} menu_row_widgets_t;                                                   //任务设置页面的每一行的控件指针

typedef struct {
    const lv_image_dsc_t* main_img;                                     // 图像指针
    const lv_image_dsc_t* selected_img;                                 // 图像指针
    int32_t main_text;                                                  // 主项文本ID
    int32_t selected_text;                                              // 主项文本ID
    int32_t sub_texts[10];                                              // 子项ID数组，以 -1 结尾
} menu_row_display_t;                                                   //设置行的全部显示内容

static lv_obj_t *s_root = NULL;
static lv_obj_t *new_win = NULL;
static lv_obj_t* menu_text_cont = NULL;
static menu_row_widgets_t menu_mainlist[MENU_COUNT] = {NULL};            //父列表，内部每行由 create_setting_row 生成
static lv_obj_t* menu_sub_container[MENU_COUNT] = {NULL};                //子 layout ，内部有多行, 每行由 create_setting_row 生成


/*变量*/
static menu_row_type_t current_selected_menu_idx = 0;                   //当前所选设置行的索引,0-标题行
static const menu_row_display_t menu_display_rows[MENU_COUNT] = 
{   
    {&img_arrow_back, NULL, STR_SYS_SETING, -1, {-1}},
    {&img_menu_volume, NULL, STR_VOLUME, -1, {STR_LOW, STR_MID, STR_HIG, -1}},
    {&img_brightness, NULL, STR_BACKLIGHT, -1, {STR_OFF, STR_LOW, STR_MID, STR_HIG, -1}},
    {&img_capacitylimit, NULL, STR_CAPACITY_LIMIT, -1, {STR_OFF, STR_ON, -1}},
    {&img_menu_charging, NULL, STR_ACTIVATE_CHARGING, -1, {STR_OFF, STR_ON, -1}},
    {&img_menu_language, NULL, STR_LANGUAGE, -1, {STR_ENGLISH, STR_CHINESE, STR_HK, STR_JA, STR_DE, STR_FR, STR_ES, STR_PY, -1}},
    {&img_menu_selftest, NULL, STR_SELFTEST, -1, {-1}},
    {&img_menu_restore, NULL, STR_FACT_PARA, -1, { -1}},
    {&img_menu_sysinfo, NULL, STR_ABOUT, -1, {-1}},
};  //每行的显示内容,0-标题行


/* ------------------------------------------------------------------ */
/* helpers                                                         */
/* ------------------------------------------------------------------ */

static void menu_back_event_cb(lv_event_t *e);
static void cancel_selected_menu_row();


/* ------------------------------------------------------------------ */
/* sub_row                                                         */
/* ------------------------------------------------------------------ */


static void anim_x_cb(void *obj, int32_t v)
{
    // printf("anim_x_cb called: v=%ld, obj=%p\n", v, obj);
    lv_obj_set_style_translate_x((lv_obj_t *)obj, v, 0);
}

static void refresh_menu_main_language(void)
{
    for (int row_i = 0; row_i < MENU_COUNT; row_i++)
    {
        // 标题
        if (menu_mainlist[row_i].title_label)
        {
            lv_label_set_text(menu_mainlist[row_i].title_label,
                              GetLanguageString(menu_display_rows[row_i].main_text));
        }

        // 右侧值（SYSINFO 是固定版本号，不翻译）
        if (menu_mainlist[row_i].value_label)
        {
            if (row_i == MENU_SYSINFO || row_i == MENU_SELFTEST || row_i == MENU_RESTORE)
            {
                // lv_label_set_text(menu_mainlist[row_i].value_label, "1.1.1.1");
            }
            else
            {
                const int32_t* sub_option_ids = menu_display_rows[row_i].sub_texts;
                lv_label_set_text(menu_mainlist[row_i].value_label,
                                  GetLanguageString(sub_option_ids[menu_items_data[row_i - 1]]));
            }
        }
    }
}

/**
 * @brief  延时 100ms 再销毁子列表
 */
static void delete_callback(lv_timer_t* timer)
{

    lv_delete_layout(&menu_sub_container[current_selected_menu_idx]);
    // 清除父按钮的选中样式
    cancel_selected_menu_row();
}

static void menu_child_click_cb(lv_event_t *e)
{
    lv_obj_t* child_btn = lv_event_get_target(e);                   // 当前点击的子项行容器 row_cont 
    lv_obj_t* sub_container = lv_obj_get_parent(child_btn);         // 子容器 layout
    lv_event_code_t code = lv_event_get_code(e);


    if (code == LV_EVENT_CLICKED)
    {
        // 检查当前展开的父项行索引是否有效
        if (current_selected_menu_idx < 1 || current_selected_menu_idx >= MENU_COUNT) {
            printf("Invalid current_selected_taskrow_idx: %d\n", current_selected_menu_idx);
            return;
        }

        int current_selected_sub = menu_items_data[current_selected_menu_idx-1];            // 曾经选中的子项索引
        int clicked_sub_idx = (int)(intptr_t)lv_obj_get_user_data(child_btn);               // 当前点击的子项索引

        printf("-》》》 row(%d) child list olddata = %d, newdata = %d\n", 
            current_selected_menu_idx, current_selected_sub, clicked_sub_idx);

        // // ====== 1. 如果点击已选中子项 → 仅折叠（删除） ======
        if (current_selected_sub == clicked_sub_idx) {
            lv_delete_layout(&menu_sub_container[current_selected_menu_idx]);
            
            // 清除父按钮的选中样式
            cancel_selected_menu_row();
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


        // 持久化到电池数据结构
        menu_items_data[current_selected_menu_idx - 1] = clicked_sub_idx;
        if (current_selected_menu_idx == MENU_LANGUAGE )
        {
            uint8_t lang = GetCurrentLanguage();
            if (lang == menu_items_data[current_selected_menu_idx - 1]) return;

            SetCurrentLanguage(menu_items_data[current_selected_menu_idx - 1]);
            refresh_menu_main_language();          

        }else{

            const int32_t* sub_option_ids = menu_display_rows[current_selected_menu_idx].sub_texts;
            lv_label_set_text(menu_mainlist[current_selected_menu_idx].value_label, GetLanguageString(sub_option_ids[clicked_sub_idx]));
        }



        // ====== 3. 选择后自动折叠（删除子容器） ======
        // 注意：子容器索引与父按钮索引，其实数值上一致
        lv_refr_now(lv_display_get_default());      //手动强制刷新
        // vTaskDelay(100 / portTICK_PERIOD_MS);       //延时100ms

        // lv_delete_layout(&menu_sub_container[current_selected_menu_idx]);
        // // 清除父按钮的选中样式
        // cancel_selected_menu_row();

        //  GUI 开发中, LVGL 的非阻塞定时器事件
        lv_timer_t * timer = lv_timer_create(delete_callback, 100, NULL);
        lv_timer_set_repeat_count(timer, 1);                            // 重复次数为 1，执行完自动删除


    }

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
    lv_obj_t* item_list = menu_sub_container[row_i];
    if (item_list != NULL && lv_obj_is_valid(item_list )) {
        printf("item_list != NULL && lv_obj_is_valid\n");
        return NULL;
    }

    if (item_list) {
        printf("item_list != NULL\n");
        lv_delete_layout(&item_list);
    }

    layout_type_t g_current_layout = com_panel_cfg.layouts[com_panel_cfg.selected];
    int length = 0;                           //子列表长度
    int current_selected = row_i <= 0 ? 0 : menu_items_data[row_i-1];     //选中的子项索引
    const int32_t* sub_option_ids = menu_display_rows[row_i].sub_texts;


    if (row_i < 0 || row_i > MENU_COUNT) return NULL;
    while (sub_option_ids[length] != -1) {
        length++;
    }

    item_list = lv_obj_create(s_root);
    lv_obj_set_size(item_list, 123, lv_pct(100)); 
    lv_obj_align(item_list, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_add_style(item_list, get_bg_style(), 0);
    lv_obj_set_style_bg_color(item_list, COLOR_D9D9D9, 0);
    lv_obj_set_style_border_width(item_list, 4, 0);
    lv_obj_set_style_border_color(item_list, COLOR_D9D9D9, 0);
    lv_obj_set_style_border_opa(item_list, LV_OPA_100, 0);
    lv_obj_set_style_clip_corner(item_list, true, 0); // 启用圆角裁剪
    lv_obj_set_style_radius(item_list, 10, 0);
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
            lv_obj_scroll_to_view(btn, LV_ANIM_OFF);               /*  如果不可见就滚到可见 */
            // lv_obj_scroll_by(item_list, 0, -2, LV_ANIM_OFF);   // 对齐底部
            // lv_group_focus_obj(item_bg);
        }

        lv_obj_set_user_data(btn, (void*)(intptr_t)child_i);
        lv_obj_add_event_cb(btn, menu_child_click_cb, LV_EVENT_ALL, NULL);

        /* 取出 button 里的 label（list_add_button 里最后一个子对象一般是 label） */
        lv_obj_t* item_text = lv_obj_get_child(btn, -1);
        if (item_text) {
            lv_label_set_text(item_text, GetLanguageString(sub_option_ids[child_i]));
        }
        
    }

      
    //item list 每页 ROW_NUM_PER_PAGE 行
    if (length < ROW_NUM_PER_PAGE) {
        lv_obj_add_event_cb(item_list, monitor_item_list_scroll_event_cb, LV_EVENT_SCROLL_END, NULL);

        lv_obj_t* spacer = lv_obj_create(item_list);
        lv_obj_set_size(spacer, lv_pct(100), 240 - 40*length - 4*2); //btn_h=40, border_w=4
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
    lv_anim_set_time(&a, 300);        //ms
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&a, anim_x_cb);
    lv_anim_start(&a);

    return item_list;
}


/* ------------------------------------------------------------------ */
/* main_row                                                         */
/* ------------------------------------------------------------------ */

static void cancel_selected_menu_row(){

    if (current_selected_menu_idx == 0) return;

    lv_obj_set_style_bg_opa(menu_mainlist[current_selected_menu_idx].row_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_color(menu_mainlist[current_selected_menu_idx].row_cont, COLOR_CLEAR, 0);

    lv_obj_set_style_img_recolor(menu_mainlist[current_selected_menu_idx].title_img, COLOR_4D4D4D, 0);
    lv_obj_set_style_text_color(menu_mainlist[current_selected_menu_idx].title_label, COLOR_4D4D4D, 0);

}


static void update_menu_row_bg(int new_row){

    cancel_selected_menu_row();

    lv_obj_set_style_bg_opa(menu_mainlist[new_row].row_cont, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(menu_mainlist[new_row].row_cont, COLOR_808080, 0);

    lv_obj_set_style_img_recolor(menu_mainlist[new_row].title_img, COLOR_FFFFFF, 0);
    lv_obj_set_style_text_color(menu_mainlist[new_row].title_label, COLOR_FFFFFF, 0);

}

/**
 * @brief 创建结构体作为单个设置行，但层级结构是 line 、 cont 分别添加到 parent
 * @param parent 父容器指针
 * @param is_first 是否为标题行（不显示右箭头，且值默认为空）
 * @param is_last 是否为最后一行（最后一行不显示右箭头，且值默认为空）
 * @return 返回 menu_row_type_t 内部对象有分隔线、图标、标题、值、箭头
 */
menu_row_widgets_t create_setting_row(lv_obj_t* parent, bool is_last)
{
    menu_row_widgets_t widget;

    widget.line = lv_obj_create(parent);
    lv_obj_set_size(widget.line, 302, 1);
    lv_obj_add_style(widget.line, get_bg_style(), 0);
    lv_obj_set_style_bg_color(widget.line, COLOR_999999, 0);

    // 创建容器
    widget.row_cont = lv_obj_create(parent);
    lv_obj_set_size(widget.row_cont, lv_pct(100), 41);
    lv_obj_add_style(widget.row_cont, get_bg_style(), 0);
    lv_obj_set_style_bg_color(widget.row_cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(widget.row_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_flex_flow(widget.row_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(widget.row_cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_left(widget.row_cont, 0, 0); //title_img 与父级间距
    lv_obj_set_style_pad_right(widget.row_cont, 10, 0); 
    lv_obj_set_style_pad_column(widget.row_cont, 0, 0);

    lv_obj_add_flag(widget.row_cont, LV_OBJ_FLAG_CHECKABLE);               //允许选中 
    lv_obj_clear_flag(widget.row_cont, LV_OBJ_FLAG_CLICK_FOCUSABLE);    // 清除焦点事件，绑定点击回调

    // 图像
    widget.title_img = lv_image_create(widget.row_cont);
    lv_image_set_src(widget.title_img, &img_chemistry);
    lv_obj_set_style_image_recolor_opa(widget.title_img, LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(widget.title_img, COLOR_333333, 0);
    lv_obj_set_style_margin_right(widget.title_img, 8, 0); //title_img 与 title_label 间距

    // 标题
    widget.title_label = lv_label_create(widget.row_cont);
    lv_obj_set_style_text_color(widget.title_label, COLOR_333333, 0);
    lv_obj_set_style_text_font(widget.title_label, &font_isdt_c8pro_18_2, 0);


    if (!is_last) 
    {
        lv_obj_set_flex_grow(widget.title_label, 1);    // 撑满剩余空间 → 右侧元素自动贴右

        widget.value_label = lv_label_create(widget.row_cont);
        lv_label_set_text(widget.value_label, "--");
        lv_obj_set_style_text_font(widget.value_label, &font_isdt_c8pro_18_2, 0);
        lv_obj_set_style_margin_right(widget.value_label, 9, 0);   // 与 value_img 间距
        // lv_label_set_long_mode(widget.value_label, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
        // 注意：值标签不设置 flex_grow，保持内容宽度

        widget.value_img = lv_image_create(widget.row_cont);
        lv_image_set_src(widget.value_img, &img_right_arrow);
    }
    
    return widget;
}


static void build_new_panel(menu_row_type_t row_i)
{
    new_win = lv_obj_create(s_root);
    lv_obj_set_size(new_win, lv_pct(100), lv_pct(100));
    lv_obj_add_style(new_win, get_bg_style(), 0);
    lv_obj_set_style_bg_color(new_win, COLOR_FFFFFF, 0); 
    lv_obj_set_style_radius(new_win, 10, 0);
    lv_obj_set_style_clip_corner(new_win, true, 0);
    lv_obj_remove_flag(new_win, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(new_win, LV_SCROLLBAR_MODE_OFF);
    lv_obj_align(new_win, LV_ALIGN_CENTER, 0, 0);


    lv_obj_t *row_cont = lv_obj_create(new_win);
    lv_obj_add_style(row_cont, get_bg_style(), 0);
    lv_obj_set_size(row_cont, lv_pct(100), TITLE_ROW_H);
    lv_obj_set_style_bg_color(row_cont, COLOR_F2F2F2, 0);
    lv_obj_set_style_bg_opa(row_cont, LV_OPA_100, 0);
    lv_obj_set_style_border_color(row_cont, COLOR_999999, 0);
    lv_obj_set_style_border_opa(row_cont, LV_OPA_100, 0);
    lv_obj_set_style_border_width(row_cont, 1, 0);
    lv_obj_set_style_border_side(row_cont, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_align(row_cont, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(row_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row_cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_left(row_cont, 7, 0); //title_img 与父级间距
    lv_obj_set_style_pad_right(row_cont, 35, 0); 
    lv_obj_clear_flag(row_cont, LV_OBJ_FLAG_CLICK_FOCUSABLE);    // 清除焦点事件，绑定点击回调

    // 图像
    lv_obj_t *title_img = lv_image_create(row_cont);
    lv_obj_set_style_image_recolor_opa(title_img, LV_OPA_COVER, 0);
    lv_img_set_src(title_img, menu_display_rows[0].main_img);
    lv_obj_set_style_img_recolor(title_img, COLOR_808080, 0);
    lv_obj_set_style_translate_x(title_img, -7, 0);
    lv_obj_set_style_pad_left(title_img, 15, 0);
    lv_obj_set_style_pad_right(title_img, 15, 0);
    lv_obj_set_style_pad_top(title_img, 12, 0);
    lv_obj_set_style_pad_bottom(title_img, 12, 0);

    lv_obj_add_flag(title_img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(title_img, menu_back_event_cb, LV_EVENT_CLICKED, NULL);


    // 标题
    lv_obj_t *title_label = lv_label_create(row_cont);
    lv_obj_set_flex_grow(title_label, 1);
    lv_obj_set_style_text_color(title_label, COLOR_000000, 0);
    lv_obj_set_style_text_font(title_label, &font_isdt_c8pro_18_2, 0);
    lv_obj_set_style_text_align(title_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_right(title_label, 0, 0);
    lv_label_set_text(title_label, GetLanguageString(menu_display_rows[row_i].main_text));


    lv_obj_t *content_label = lv_label_create(new_win);
    lv_obj_set_style_text_font(content_label, &font_isdt_c8pro_18_2, 0);
    lv_obj_set_style_text_color(content_label, COLOR_000000, 0);
    lv_obj_center(content_label);
    if (row_i == MENU_SELFTEST)
        lv_label_set_text(content_label, GetLanguageString(STR_SELFTEST_ING)); 
    else if (row_i == MENU_RESTORE)
        lv_label_set_text(content_label, "System Restore ...");
    else if (row_i == MENU_SYSINFO)
        lv_label_set_text(content_label, "System Version");

}

static void menu_row_click_event_cb(lv_event_t *e)
{
    lv_obj_t* parent_btn = lv_event_get_target(e);
    menu_row_type_t row_i = (menu_row_type_t)(intptr_t)lv_obj_get_user_data(parent_btn);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED)
    {
        // printf("-》》》 current_selected_menu_idx = %d, row_i = %d\n", current_selected_menu_idx, row_i);

        lv_obj_t* clicked_list = menu_sub_container[row_i];

        // ---------- 1. 点击的是当前展开的行 → 删除子列表 ----------
        if (current_selected_menu_idx == row_i && clicked_list) {
            lv_delete_layout(&menu_sub_container[current_selected_menu_idx]);
            // 清除父按钮的选中样式
            cancel_selected_menu_row();
            return;
        }

        // ---------- 2. 点击的是新行 → 先删除旧行 ----------
        if (current_selected_menu_idx > 0 && current_selected_menu_idx < MENU_COUNT) {
            lv_obj_t* old_list = menu_sub_container[current_selected_menu_idx];
            if (old_list && lv_obj_is_valid(old_list)) {
                // 如果已经可见，滑出并隐藏
                cancel_selected_menu_row();
                lv_delete_layout(&menu_sub_container[current_selected_menu_idx]);

                // printf("old_list is invalid,  return \n");
                return;
            }
        }

        if (row_i == MENU_SELFTEST || row_i == MENU_RESTORE || row_i == MENU_SYSINFO)
        {
            build_new_panel(row_i);
            return;
        }

        // ---------- 3. 创建并展开新行 ----------
                // 获取当前行的子容器
        if (!clicked_list) {
            // printf(">>> first build setting_item_list2\n");
            // create_menu_sublist(row_i);
            menu_sub_container[row_i] = add_item_list(row_i);
            clicked_list = menu_sub_container[row_i];
        }
        update_menu_row_bg(row_i);
        current_selected_menu_idx = row_i;
    }
}


static void menu_back_event_cb(lv_event_t *e)
{
    lv_obj_t* obj = lv_event_get_target(e); 
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        printf("-》》》 menu page back, current_selected_menu_idx = %d \n", current_selected_menu_idx);

        //显示子列表时退出，需要删除子列表
        if (menu_sub_container[current_selected_menu_idx]){
            lv_delete_layout(&menu_sub_container[current_selected_menu_idx]);
        }
        if (new_win)
        {
            lv_delete_layout(&new_win);
            new_win = NULL;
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
        // printf("-》》》 Scrolling, current_selected_menu_idx=%d \n", current_selected_menu_idx);
        //显示子列表时，需要删除子列表
        if (current_selected_menu_idx > 0 && menu_sub_container[current_selected_menu_idx]){
            lv_delete_layout(&menu_sub_container[current_selected_menu_idx]);

            cancel_selected_menu_row();
        }
        

    }
}

/* ------------------------------------------------------------------ */
/* public API                                                         */
/* ------------------------------------------------------------------ */



lv_obj_t *menu_panel_create(lv_obj_t *parent)
{
    if (!parent) parent = lv_scr_act();

    s_root = lv_obj_create(parent);
    lv_obj_set_size(s_root, lv_pct(100), lv_pct(100));
    lv_obj_add_style(s_root, get_bg_style(), 0);
    lv_obj_set_style_bg_color(s_root, COLOR_FFFFFF, 0); 
    lv_obj_set_style_margin_all(s_root, 2, 0);
    lv_obj_set_style_radius(s_root, 10, 0);
    lv_obj_set_style_clip_corner(s_root, true, 0);
    lv_obj_remove_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(s_root, LV_SCROLLBAR_MODE_OFF);
    lv_obj_align(s_root, LV_ALIGN_CENTER, 0, 0);


    menu_mainlist[0].row_cont = lv_obj_create(s_root);
    lv_obj_add_style(menu_mainlist[0].row_cont, get_bg_style(), 0);
    lv_obj_set_size(menu_mainlist[0].row_cont, lv_pct(100), TITLE_ROW_H);
    lv_obj_set_style_bg_color(menu_mainlist[0].row_cont, COLOR_F2F2F2, 0);
    lv_obj_set_style_bg_opa(menu_mainlist[0].row_cont, LV_OPA_100, 0);
    lv_obj_set_style_border_color(menu_mainlist[0].row_cont, COLOR_999999, 0);
    lv_obj_set_style_border_opa(menu_mainlist[0].row_cont, LV_OPA_100, 0);
    lv_obj_set_style_border_width(menu_mainlist[0].row_cont, 1, 0);
    lv_obj_set_style_border_side(menu_mainlist[0].row_cont, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_align(menu_mainlist[0].row_cont, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_flex_flow(menu_mainlist[0].row_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(menu_mainlist[0].row_cont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_left(menu_mainlist[0].row_cont, 7, 0); //title_img 与父级间距
    lv_obj_set_style_pad_right(menu_mainlist[0].row_cont, 35, 0); 
    lv_obj_clear_flag(menu_mainlist[0].row_cont, LV_OBJ_FLAG_CLICK_FOCUSABLE);    // 清除焦点事件，绑定点击回调

    // 图像
    menu_mainlist[0].title_img = lv_image_create(menu_mainlist[0].row_cont);
    lv_obj_set_style_image_recolor_opa(menu_mainlist[0].title_img, LV_OPA_COVER, 0);
    lv_img_set_src(menu_mainlist[0].title_img, menu_display_rows[0].main_img);
    lv_obj_set_style_img_recolor(menu_mainlist[0].title_img, COLOR_808080, 0);
    lv_obj_set_style_translate_x(menu_mainlist[0].title_img, -7, 0);
    // lv_image_set_inner_align(setting_mainlist[0].title_img, LV_IMAGE_ALIGN_LEFT_MID);   //调整内容层：实际的图像像素，它在对象内部的显示位置
    //扩大点击范围
    lv_obj_set_style_pad_left(menu_mainlist[0].title_img, 15, 0);
    lv_obj_set_style_pad_right(menu_mainlist[0].title_img, 15, 0);
    lv_obj_set_style_pad_top(menu_mainlist[0].title_img, 12, 0);
    lv_obj_set_style_pad_bottom(menu_mainlist[0].title_img, 12, 0);

    lv_obj_add_flag(menu_mainlist[0].title_img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(menu_mainlist[0].title_img, menu_back_event_cb, LV_EVENT_CLICKED, NULL);


    // 标题
    menu_mainlist[0].title_label = lv_label_create(menu_mainlist[0].row_cont);
    lv_obj_set_flex_grow(menu_mainlist[0].title_label, 1);
    lv_obj_set_style_text_color(menu_mainlist[0].title_label, COLOR_333333, 0);
    lv_obj_set_style_text_font(menu_mainlist[0].title_label, &font_isdt_c8pro_18_2, 0);
    lv_obj_set_style_text_align(menu_mainlist[0].title_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_right(menu_mainlist[0].title_label, 30, 0);    //23
    lv_label_set_text(menu_mainlist[0].title_label, GetLanguageString(menu_display_rows[0].main_text));


    // 文本行容器（可滚动）: 父容器使用 Flex 布局支持滚动
    menu_text_cont = lv_obj_create(s_root);
    lv_obj_set_size(menu_text_cont, lv_pct(100), 240-TITLE_ROW_H);   //可视高度=实际高度240 - 标题行高度37
    lv_obj_add_style(menu_text_cont, get_bg_style(), 0);
    lv_obj_set_style_bg_color(menu_text_cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(menu_text_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_clip_corner(menu_text_cont, true, 0);
    lv_obj_set_style_pad_bottom(menu_text_cont, 4, 0);
    lv_obj_align(menu_text_cont, LV_ALIGN_TOP_MID, 0, TITLE_ROW_H);
    lv_obj_set_scrollbar_mode(menu_text_cont, LV_SCROLLBAR_MODE_OFF); 
    lv_obj_set_style_pad_row(menu_text_cont, 0, 0);
    lv_obj_set_flex_flow(menu_text_cont, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(menu_text_cont,  LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_event_cb(menu_text_cont, monitor_scroll_event_cb, LV_EVENT_SCROLL, NULL);


    // 循环创建
    for (int row_i = 1; row_i < MENU_COUNT; row_i++) {
        menu_mainlist[row_i] = create_setting_row(menu_text_cont, false);
        lv_obj_set_user_data(menu_mainlist[row_i].row_cont, (void *)(intptr_t)row_i);
        lv_obj_add_event_cb(menu_mainlist[row_i].row_cont, menu_row_click_event_cb, LV_EVENT_ALL, NULL);

        // 更新图像、标题
        lv_img_set_src(menu_mainlist[row_i].title_img, menu_display_rows[row_i].main_img);
        lv_label_set_text(menu_mainlist[row_i].title_label, GetLanguageString(menu_display_rows[row_i].main_text));

        if (row_i == MENU_VOLUME)
            lv_obj_add_flag(menu_mainlist[row_i].line, LV_OBJ_FLAG_HIDDEN);

        if (row_i <= MENU_LANGUAGE)
        {
            const int32_t* sub_option_ids = menu_display_rows[row_i].sub_texts;
            lv_label_set_text(menu_mainlist[row_i].value_label, GetLanguageString(sub_option_ids[menu_items_data[row_i-1]]));

        }else if (row_i == MENU_SYSINFO){
            lv_obj_add_flag(menu_mainlist[row_i].value_img, LV_OBJ_FLAG_HIDDEN); 
            lv_obj_set_style_margin_right(menu_mainlist[row_i].value_label, 0, 0);
            lv_label_set_text(menu_mainlist[row_i].value_label, "1.1.1.1");
            
        }else{
            lv_obj_add_flag(menu_mainlist[row_i].value_label, LV_OBJ_FLAG_HIDDEN); 
        }
    }

    //若菜单主项少于 ROW_NUM_PER_PAGE, 增加空白块
    if (MENU_COUNT < ROW_NUM_PER_PAGE-1) {
        lv_obj_t* spacer = lv_obj_create(menu_text_cont);
        lv_obj_set_size(spacer, lv_pct(100), 240 - TITLE_ROW_H - 40*MENU_COUNT - 4); //btn_h=40, pad_bottom=4
        lv_obj_add_style(spacer, get_bg_style(), 0);
        lv_obj_set_style_bg_color(spacer, COLOR_D9D9D9, 0); 
        lv_obj_clear_flag(spacer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    }

    return s_root;
}