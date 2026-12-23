/**
 * @file ui_clock.c
 * Recreate the "xiaozhi" design (two 320x240 screens) with LVGL 9.5.
 *
 * Screen 1: standby clock
 * Screen 2: chat
 */

#include "ui_clock.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include <math.h>

/* ------------------------------------------------------------------ */
/*  Color palette (sampled from the reference SVG)                     */
/* ------------------------------------------------------------------ */
#define C_SCR1_BG      0x09090B
#define C_SCR2_BG      0x08090B
#define C_SEP          0x191A1C
#define C_BUBBLE       0x1D1E20
#define C_ICON_GRAY    0x777C80
#define C_DATE_GRAY    0x929298
#define C_HINT_GRAY    0x65656E
#define C_COLON        0x992E00
#define C_STATUS_GREEN 0x00C795
#define C_LABEL_ORANGE 0xFF5107
#define C_DOT_GRAY     0x343638
#define C_WHITE        0xFFFFFF

static lv_obj_t *con_bg;
static lv_obj_t *g_clock = NULL;
static lv_obj_t *g_chat  = NULL;
static void clock_cont_create(lv_obj_t *con);
static void chat_cont_create_v2(lv_obj_t *con);
lv_obj_t * ui_clock_screen(lv_obj_t *scr);
lv_obj_t * ui_chat_screen(lv_obj_t *scr);

/* ------------------------------------------------------------------ */
/*  Helpers                                                           */
/* ------------------------------------------------------------------ */

static lv_obj_t *make_rect(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h,
                           uint32_t color, int32_t radius)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(o, 0, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}



/* 返回 true 表示“没有可视内容” */
static bool text_is_empty(const char *text)
{
    if (text == NULL) return true;              /* 1. NULL */
    while (*text) {                             /* 2/3. "" 或纯空白 */
        if (!isspace((unsigned char)*text)) return false;
        text++;
    }
    return true;
}

/* 设置基础样式 */
static void base_screen_style(lv_obj_t *scr, uint32_t bg)
{
    lv_obj_set_style_bg_opa(scr, LV_OPA_0, 0);
    lv_obj_set_style_bg_color(scr, lv_color_hex(bg), 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_margin_all(scr, 0, 0);
    lv_obj_set_style_radius(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

/* ------------------------------------------------------------------ */
/*  Screens                                                           */
/* ------------------------------------------------------------------ */


static void switch_cb(lv_event_t *e)
{
    if (g_clock){
        lv_obj_del(g_clock);
        g_clock = NULL;

        printf("ui_chat_screen \n");
        g_chat = ui_chat_screen(con_bg);
    }else if (g_chat){
        lv_obj_del(g_chat);
        g_chat = NULL;

        printf("ui_clock_screen \n");
        g_clock = ui_clock_screen(con_bg);
    }

}



/* 创建消息行：is_user=true 右对齐（用户对话），false 左对齐（助手对话） */
static lv_obj_t *new_msg_row_v2(lv_obj_t *parent, bool is_user, const char *text)
{
    lv_obj_t *avatar_img = lv_obj_create(parent);
    lv_obj_set_size(avatar_img, 30, 30);
    base_screen_style(avatar_img, 0xff5107);
    lv_obj_set_style_bg_opa(avatar_img, LV_OPA_100, 0);
    lv_obj_align(avatar_img, 
        is_user ? LV_ALIGN_TOP_RIGHT : LV_ALIGN_TOP_LEFT, 
        is_user ? -13 : 11, 
        is_user ? 0 : 94);

    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_width(row, LV_SIZE_CONTENT);           // 自适应宽度
    lv_obj_set_style_max_width(row, 256, 0);          // 限制最大 256
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_style_max_height(row, 88, 0);          // 最大高度 88（可滚）
    base_screen_style(row, 0x00C795);
    lv_obj_set_style_pad_all(row, 5, 0);
    // lv_obj_set_style_bg_opa(row, LV_OPA_100, 0);
    lv_obj_set_style_radius(row, 5, 0);
    lv_obj_add_flag(row, LV_OBJ_FLAG_SCROLLABLE);  
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_pad_row(row, 0, 0);
    lv_obj_align(row,
        is_user ? LV_ALIGN_TOP_RIGHT : LV_ALIGN_TOP_LEFT,
        is_user ? -53 : 51 , 
        is_user ? 0 : 94);

    
    lv_obj_t *bubble = lv_label_create(row);
    lv_obj_set_style_max_width(bubble, 246, 0);
    lv_label_set_long_mode(bubble, LV_LABEL_LONG_WRAP);
    base_screen_style(bubble, 0x1d1e20);
    lv_obj_set_style_text_color(bubble, lv_color_hex(0xffffff), 0);
    lv_label_set_text(bubble, text_is_empty(text) ? "waiting..." : text);
    
    return row;
}


/* 更新消息文本 */
static void update_msg_text(lv_obj_t *parent_row, const char *new_text){
    lv_obj_t *l = lv_obj_get_child(parent_row, 0);
    lv_label_set_text(l, text_is_empty(new_text) ? "waiting..." : new_text);

        // 关键：先强制刷新布局，确保 scroll_bottom 计算准确
lv_obj_update_layout(parent_row);

// 计算滚动到底部的目标 Y 坐标
int32_t scroll_y = lv_obj_get_scroll_y(parent_row);
int32_t scroll_bottom = lv_obj_get_scroll_bottom(parent_row); // 底部还有多少像素未显示
int32_t target_y = scroll_y + scroll_bottom;

printf(" scroll_y= %ld,scroll_bottom= %ld, target_y=%ld\n", scroll_y, scroll_bottom, target_y);
// 滚动到目标位置
lv_obj_scroll_to_y(parent_row, target_y, LV_ANIM_OFF); // 或 LV_ANIM_ON 带动画
}


/* ---------- Screen 2: chat ---------- */
/**
 * 对话内容块
 */
static void chat_cont_create_v2(lv_obj_t *con){

    // /* 清除子对象 */
    // lv_obj_clean(con);

    lv_obj_t *message_con = lv_obj_create(con);
    lv_obj_set_size(message_con, lv_pct(100), 192);
    base_screen_style(message_con, 0x00C795);
    lv_obj_set_style_pad_ver(message_con, 5, 0);

    lv_obj_t *user_row = new_msg_row_v2(message_con, true, "");
    lv_obj_t *assistant_row = new_msg_row_v2(message_con, false,"");
    
    update_msg_text(user_row, "Set the current maximum.");
    update_msg_text(assistant_row, "A 5A current parameter has been written to the MP305; the output status is normal.Set the current maximum.A 5A current parameter has been written to the MP305,too long update_msg_text(assistant_row");
    // update_msg_text(user_row, "唤醒，设置电流最大值 5A.");
    // update_msg_text(assistant_row, "唤醒，设置电流最大值 5A.已向MP305写入5A电流参数，输出状态正常.已向MP305写入5A电流参数，输出状态正常");
    
    /* bottom equalizer bars (bell-shaped spectrum, orange in the middle) */
    lv_obj_t *sound_row = lv_obj_create(con);
    lv_obj_set_size(sound_row, 320, 22); //自身高度21+边框1
    base_screen_style(sound_row, 0x000000);
    lv_obj_set_style_border_width(sound_row, 1, 0);
    lv_obj_set_style_border_color(sound_row, lv_color_hex(0xcccccc), 0);
    lv_obj_set_style_border_opa(sound_row, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(sound_row, LV_BORDER_SIDE_TOP, 0);
    lv_obj_align(sound_row, LV_ALIGN_BOTTOM_MID, 0, 0);

    int32_t cx = 175;
    for (int32_t x = 19, i = 0; x <= 298; x += 7, i++) {
        double env = exp(-pow((x - cx) / 95.0, 2));          /* center emphasis */
        double osc = 0.5 + 0.5 * fabs(sin(i * 1.7));          /* per-bar height */
        int32_t h = 2 + (int32_t)(6.0 * env * osc);
        if (h < 2) h = 2;
        uint32_t c = (x >= 82 && x <= 268) ? C_LABEL_ORANGE : C_DOT_GRAY;
        make_rect(sound_row, x - 1, 10 - h / 2, 3, h, c, 1);
    }

}


/* ---------- Screen 1: standby clock ---------- */
/* 动画回调：把动画当前值写进对象的 bg_opa 本地样式 */
static void anim_opa_cb(void *var, int32_t v)
{
    lv_obj_set_style_bg_opa((lv_obj_t *)var, (lv_opa_t)v, 0);
}

/* 对象销毁时自动清理挂在其上的动画，避免悬空回调 */
static void dot_delete_cb(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target(e);
    lv_anim_del(o, NULL);          /* 删除所有 var == o 的动画 */
}

/* 给圆点加呼吸动画：period_ms 一个完整"亮→暗"周期，delay_ms 相位偏移 */
static void dot_breathing(lv_obj_t *o, uint32_t period_ms, int32_t delay_ms)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_values(&a, LV_OPA_20, LV_OPA_COVER);   /* 20% ↔ 100% 不透明度 */
    lv_anim_set_time(&a, period_ms / 2);               /* 渐亮 */
    lv_anim_set_playback_time(&a, period_ms / 2);      /* 渐暗 */
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_delay(&a, delay_ms);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out); /* 缓入缓出，呼吸更自然 */
    lv_anim_set_exec_cb(&a, anim_opa_cb);
    lv_anim_start(&a);

    lv_obj_add_event_cb(o, dot_delete_cb, LV_EVENT_DELETE, NULL);
}

static lv_obj_t *make_dot(lv_obj_t *parent, int32_t cx, int32_t cy,
                          int32_t r, uint32_t color, bool breathing)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_set_size(o, r * 2, r * 2);
    lv_obj_set_pos(o, cx - r, cy - r);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(o, 0, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);

    if (breathing) dot_breathing(o, 1600, 0);   /* 1.6s 一个完整呼吸周期 */
    return o;
}
/**
 * 时钟内容块
 */
static void clock_cont_create(lv_obj_t *con){

    // /* 清除子对象 */
    // lv_obj_clean(con);

    /* date row */
    lv_obj_t *date_row = lv_obj_create(con);
    lv_obj_set_size(date_row, lv_pct(100), 44);
    base_screen_style(date_row, 0x9955ff);
    lv_obj_align(date_row, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *date_l = lv_label_create(date_row);
    lv_label_set_text(date_l, "2026.12.03");
    lv_obj_set_style_text_color(date_l, lv_color_hex(0x929298), 0);
    lv_obj_align(date_l, LV_ALIGN_LEFT_MID, 20, 0);

    lv_obj_t *weekday_l = lv_label_create(date_row);
    lv_label_set_text(weekday_l, "Thursday");
    lv_obj_set_style_text_color(weekday_l, lv_color_hex(0x929298), 0);
    lv_obj_align(weekday_l, LV_ALIGN_RIGHT_MID, -20, 0);


    /* clock row */
    lv_obj_t *clock_row = lv_obj_create(con);
    lv_obj_set_size(clock_row, lv_pct(100), 126);
    base_screen_style(clock_row, 0x9955ff);
    lv_obj_align_to(clock_row, date_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);

    lv_obj_t *hour_l = lv_label_create(clock_row);
    lv_label_set_text(hour_l, "00");
    lv_obj_set_style_text_color(hour_l, lv_color_hex(0xffffff), 0);
    lv_obj_align(hour_l, LV_ALIGN_LEFT_MID, 20, 0);

    lv_obj_t *minute_l = lv_label_create(clock_row);
    lv_label_set_text(minute_l, "00");
    lv_obj_set_style_text_color(minute_l, lv_color_hex(0xffffff), 0);
    lv_obj_align(minute_l, LV_ALIGN_RIGHT_MID, -20, 0);

    // make_dot(con, 160, 96, 5, C_COLON);
    // make_dot(con, 160, 118, 5, C_COLON);
    make_dot(con, 160, 96,  5, C_COLON, true);
    make_dot(con, 160, 118, 5, C_COLON, true);

    /* bottom hint */
    lv_obj_t *bottom_hint_l = lv_label_create(con);
    lv_label_set_text(bottom_hint_l, "Stanbying....");
    lv_obj_set_style_text_color(bottom_hint_l, lv_color_hex(0x65656E), 0);
    lv_obj_align(bottom_hint_l, LV_ALIGN_BOTTOM_LEFT, 20, -17);
}

/* ---------- Screen 1: status bar ---------- */
/**
 * 设置电池电量 per: 0-100%
 */
int get_per(int per){
    int total_w = 10;
    return total_w*per*0.01;
}

/**
 * 创建状态栏
 */
static void status_bar_create(lv_obj_t *parent){
    lv_obj_t *title_row = lv_obj_create(parent);
    lv_obj_set_size(title_row, 320, 26); //自身高度25+边框1
    base_screen_style(title_row, 0x000000);
    lv_obj_set_style_border_width(title_row, 1, 0);
    lv_obj_set_style_border_color(title_row, lv_color_hex(0xcccccc), 0);
    lv_obj_set_style_border_opa(title_row, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(title_row, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_align(title_row, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *connect_device_bg = lv_obj_create(title_row);
    lv_obj_set_size(connect_device_bg, LV_SIZE_CONTENT, lv_pct(100));
    base_screen_style(connect_device_bg, 0x00000000);
    lv_obj_align(connect_device_bg, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_add_event(connect_device_bg, switch_cb, LV_EVENT_CLICKED, NULL);


    lv_obj_t *connect_img = lv_obj_create(connect_device_bg);
    lv_obj_set_size(connect_img, 12, 12);
    base_screen_style(connect_img, 0x777c80);
    lv_obj_set_style_bg_opa(connect_img, LV_OPA_COVER, 0);
    lv_obj_align(connect_img, LV_ALIGN_LEFT_MID, 9, 0);

    lv_obj_t *connect_device_l = lv_label_create(connect_device_bg);
    lv_label_set_text(connect_device_l, "MP305");
    lv_obj_set_style_text_color(connect_device_l, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(connect_device_l, connect_img, LV_ALIGN_OUT_RIGHT_MID, 5, 0);


    lv_obj_t *insert_batt_img = lv_obj_create(title_row);
    lv_obj_set_size(insert_batt_img, 16, 8);
    base_screen_style(insert_batt_img, 0x777c80);
    lv_obj_set_style_bg_opa(insert_batt_img, LV_OPA_COVER, 0);
    lv_obj_align(insert_batt_img, LV_ALIGN_RIGHT_MID, -12, 0);

    lv_obj_t *insert_batt_per = lv_obj_create(insert_batt_img);
    lv_obj_set_size(insert_batt_per, get_per(100), 4);
    base_screen_style(insert_batt_per, 0x00c795);
    lv_obj_set_style_bg_opa(insert_batt_per, LV_OPA_COVER, 0);
    lv_obj_align(insert_batt_per, LV_ALIGN_LEFT_MID, 2, 0);

    lv_obj_t *batt_per = lv_label_create(title_row);
    lv_label_set_text(batt_per, "69%");
    lv_obj_set_style_text_color(batt_per, lv_color_hex(0xffffff), 0);
    lv_obj_align_to(batt_per, insert_batt_img, LV_ALIGN_OUT_LEFT_MID, -7, 0);
}


/* ------------------------------------------------------------------ */
/*  Public API                                                        */
/* ------------------------------------------------------------------ */


lv_obj_t * ui_clock_screen(lv_obj_t *scr) {
    lv_obj_t *s_root = lv_obj_create(scr);
    lv_obj_set_size(s_root, lv_pct(100), lv_pct(100));
    base_screen_style(s_root, C_SCR1_BG);
    lv_obj_center(s_root);

    clock_cont_create(s_root);

    return s_root; 
}

lv_obj_t * ui_chat_screen(lv_obj_t *scr)  {
    lv_obj_t *s_root = lv_obj_create(scr);
    lv_obj_set_size(s_root, lv_pct(100), lv_pct(100));
    base_screen_style(s_root, C_SCR1_BG);
    lv_obj_center(s_root);

    chat_cont_create_v2(s_root);

    return s_root; 
}

lv_obj_t *ui_screen_create(lv_obj_t *parent)
{
    if (!parent) parent = lv_scr_act();

    lv_obj_t *scr = lv_obj_create(parent);
    lv_obj_set_size(scr, lv_pct(100), lv_pct(100));
    base_screen_style(scr, C_SCR1_BG);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_center(scr);

    /* status bar */
    status_bar_create(scr);

    /* content  */
    con_bg = lv_obj_create(scr);
    lv_obj_set_size(con_bg, lv_pct(100), 214);
    base_screen_style(con_bg, 0xff5555);
    lv_obj_align(con_bg, LV_ALIGN_BOTTOM_MID, 0, 0);

    g_clock = ui_clock_screen(con_bg);

    return scr;
}

void ui_init(void)
{
    ui_screen_create(NULL);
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
    ui_init(); 
}
#endif