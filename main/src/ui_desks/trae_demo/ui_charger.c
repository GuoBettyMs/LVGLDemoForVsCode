/*
* ui_charger.c - see ui_charger.h
* All coordinates below are pixels of the 320 x 240 target screen and were
* measured directly from the supplied SVG mock-up.
*/
 
#include "demo_main.h"
#include "ui_charger.h"
#include "../../common.h"
#include <stdbool.h>
#include <stddef.h>
 
/* ------------------------------------------------------------------ */
/* palette (RGB values taken from the SVG)                            */
/* Kept as plain integers so they can be used in constant initialisers;*/
/* wrap them with RGB() when a lv_color_t is required.                */
/* ------------------------------------------------------------------ */
#define RGB(v)            lv_color_hex(v)
 
#define C_SCREEN          0x000000u
#define C_PEACH           0xffc299u
#define C_CYAN            0x80e5ffu
#define C_RED             0xff0000u
#define C_GRAY40          0x404040u
#define C_WHITE           0xffffffu
#define C_GRAY_BF         0xbfbfbfu
#define C_GRAY_CC         0xccccccu
#define C_GRAY_99         0x999999u
#define C_GRAY_4C         0x4c4c4cu
#define C_BTN_BG          0x1a1a1au
#define C_YELLOW          0xffff00u
#define C_WIFI_ICON       0x4d4d4du
#define C_BROWN           0x7f614cu
 
/* per-slot definition
* index        0        1        2        3
* bar        peach    cyan     red      gray40
* fill       #4d1e00  #003d4d  #4d0000  #262626
* outline    peach    cyan     red      gray40
* ring       #1a0a00  #00141a  -        -
* arc        #ff6600  #00b7e5  -        -
* gear       peach    cyan     #bfbfbf  #404040
*/
typedef struct {
uint32_t bar;
uint32_t fill;
uint32_t outline;
uint32_t ring;      /* dark track of the progress circle      */
uint32_t arc;       /* coloured progress part                 */
uint32_t gear;      /* gear + bay number colour               */
uint32_t dash;      /* colour of the "-- --" placeholder rows */
} slot_style_t;
 
static const slot_style_t s_style[4] = {
{ C_PEACH,  0x4d1e00u, C_PEACH,  0x1a0a00u, 0xff6600u, C_PEACH,  C_WHITE   },
{ C_CYAN,   0x003d4du, C_CYAN,   0x00141au, 0x00b7e5u, C_CYAN,   C_WHITE   },
{ C_RED,    0x4d0000u, C_RED,    C_GRAY40,  C_RED,     C_GRAY_BF, C_WHITE   },
{ C_GRAY40, 0x262626u, C_GRAY40, C_GRAY40,  C_GRAY40,  C_GRAY40, C_GRAY_BF },
};
 
/* ------------------------------------------------------------------ */
/* geometry (px)                                                      */
/* ------------------------------------------------------------------ */
#define SCREEN_W        320
#define SCREEN_H        240
 
#define SLOT_X0         3      /* left edge of the first bay            */
#define SLOT_W          75
#define SLOT_Y          17
#define SLOT_H          167
#define SLOT_PITCH      80
#define SLOT_CX_OFF     (SLOT_W / 2)      /* ring/gear centre inside a bay */
 
#define BAR_Y           2
#define BAR_W           40
#define BAR_H           10
 
#define RING_CY         48
#define RING_D          40
#define RING_W          4
 
#define TEXT_Y0         82      /* first data row (top edge)  */
#define TEXT_DY         18      /* row pitch                  */
 
#define GEAR_CY         158
#define GEAR_D          29
#define GEAR_BORDER     5
 
#define DASH_W          6
#define DASH_H          3
#define DASH_DX         8       /* dash centre offset from bay centre */
#define DASH_Y0         87
#define DASH_DY         18
 
#define BTN_Y           200
#define BTN_H           25
#define BTN_R           4
 
/* ------------------------------------------------------------------ */
/* runtime handles                                                    */
/* ------------------------------------------------------------------ */
typedef struct {
lv_obj_t *arc;
lv_obj_t *icon;
lv_obj_t *mode;
lv_obj_t *power;
lv_obj_t *time;
lv_obj_t *dash[3][2];
} slot_ui_t;
 
static lv_obj_t *s_root;
static slot_ui_t s_slots[4];
 

typedef struct {
    lv_obj_t* cont;                     // 电池整体对象
    lv_obj_t* batt_terminal;            // 电池头
    lv_obj_t* batt_body;                // 电池身体
    lv_obj_t* arc;                      // 进度条控件
    lv_obj_t* batt_idx_img;             // 电池索引图像
    lv_obj_t* workstatus_img;           // 工作状态图像
    lv_obj_t* type_label;               // 类型标签
    lv_obj_t* volcur_label;             // 电压电流标签
    lv_obj_t* time_label;               // 时间标签
    lv_obj_t* setting_img;              // 任务设置图标
} batt_ctx_t;       //电池
 
typedef struct {
    lv_obj_t* cont;                     // 整体对象
    lv_obj_t* light;                    // 电池仓指示灯
    batt_ctx_t batts[6];  // 0-3: 纵向电池，4-5：横向电池
} batt_com_ctx_t;       //电池仓

// typedef enum {
//     LAYOUT_VER = 0,
//     LAYOUT_HOR = 1,
//     LAYOUT_COUNT
// } layout_type_t;                       // 布局类型枚举



// typedef struct {
//     layout_type_t layouts[4];     // 选择的电池仓的布局
//     int selected; //选择的电池仓索引
// } batt_com_cfg_t;

static batt_com_ctx_t batt_coms[4];   //电池仓
static const lv_coord_t one_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; // 1行/列等高
static const lv_coord_t three_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
static const lv_coord_t two_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; // 2行/列等高
static const lv_coord_t four_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; // 4行/列等宽


// static const batt_com_cfg_t com_panel_cfg_1 = {
//     .layouts = {LAYOUT_VER, LAYOUT_HOR, LAYOUT_VER, LAYOUT_VER},
//     .selected = 0
// };

/* ------------------------------------------------------------------ */
/* small builders                                                     */
/* ------------------------------------------------------------------ */
static lv_obj_t *mk_rect(lv_obj_t *parent, int x, int y, int w, int h,
uint32_t rgb, int radius)
{
lv_obj_t *o = lv_obj_create(parent);
lv_obj_set_pos(o, x, y);
lv_obj_set_size(o, w, h);
lv_obj_set_style_radius(o, radius, 0);
lv_obj_set_style_bg_color(o, RGB(rgb), 0);
lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
lv_obj_set_style_border_width(o, 0, 0);
lv_obj_set_style_pad_all(o, 0, 0);
lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
return o;
}
 
/* rectangle with an outline (used for the bay panels) */
static lv_obj_t *mk_panel(lv_obj_t *parent, int x, int y, int w, int h,
uint32_t bg, uint32_t border)
{
lv_obj_t *o = mk_rect(parent, x, y, w, h, bg, 0);
lv_obj_set_style_border_width(o, 2, 0);
lv_obj_set_style_border_color(o, RGB(border), 0);
lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
return o;
}
 
/* centred text label */
static lv_obj_t *mk_label(lv_obj_t *parent, int x, int y, int w,
const char *txt, uint32_t rgb,
const lv_font_t *font)
{
lv_obj_t *l = lv_label_create(parent);
lv_obj_set_pos(l, x, y);
lv_obj_set_width(l, w);
lv_obj_set_style_text_color(l, RGB(rgb), 0);
lv_obj_set_style_text_font(l, font, 0);
lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
lv_label_set_text(l, txt);
return l;
}
 
/* progress ring: dark track + coloured arc + transparent centre */
static lv_obj_t *mk_ring(lv_obj_t *parent, int cx, int cy, int d,
uint32_t track, uint32_t arc, int value)
{
lv_obj_t *a = lv_arc_create(parent);
lv_obj_set_size(a, d, d);
lv_obj_set_pos(a, cx - d / 2, cy - d / 2);
 
lv_arc_set_rotation(a, 270);            /* start at 12 o'clock       */
lv_arc_set_bg_angles(a, 0, 360);
lv_arc_set_range(a, 0, 100);
lv_arc_set_value(a, value);
 
lv_obj_set_style_arc_color(a, RGB(track), LV_PART_MAIN);
lv_obj_set_style_arc_width(a, RING_W, LV_PART_MAIN);
lv_obj_set_style_arc_opa(a, LV_OPA_COVER, LV_PART_MAIN);
lv_obj_set_style_bg_opa(a, LV_OPA_TRANSP, LV_PART_MAIN);
lv_obj_set_style_border_width(a, 0, LV_PART_MAIN);
 
lv_obj_set_style_arc_color(a, RGB(arc), LV_PART_INDICATOR);
lv_obj_set_style_arc_width(a, RING_W, LV_PART_INDICATOR);
lv_obj_set_style_arc_opa(a, LV_OPA_COVER, LV_PART_INDICATOR);
 
lv_obj_remove_style(a, NULL, LV_PART_KNOB);   /* no draggable knob  */
lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE);
return a;
}
 
/* gear shaped ring with the bay number inside (approximated by a circle) */
static lv_obj_t *mk_gear(lv_obj_t *parent, int cx, int cy, int d,
uint32_t rgb, const char *num)
{
lv_obj_t *g = lv_obj_create(parent);
lv_obj_set_size(g, d, d);
lv_obj_set_pos(g, cx - d / 2, cy - d / 2);
lv_obj_set_style_radius(g, LV_RADIUS_CIRCLE, 0);
lv_obj_set_style_bg_opa(g, LV_OPA_TRANSP, 0);
lv_obj_set_style_border_color(g, RGB(rgb), 0);
lv_obj_set_style_border_width(g, GEAR_BORDER, 0);
lv_obj_set_style_border_opa(g, LV_OPA_COVER, 0);
lv_obj_set_style_pad_all(g, 0, 0);
lv_obj_clear_flag(g, LV_OBJ_FLAG_SCROLLABLE);
lv_obj_clear_flag(g, LV_OBJ_FLAG_CLICKABLE);
 
lv_obj_t *l = lv_label_create(g);
lv_label_set_text(l, num);
lv_obj_set_style_text_color(l, RGB(rgb), 0);
lv_obj_set_style_text_font(l, &lv_font_montserrat_12, 0);
lv_obj_center(l);
return g;
}
 

/* ------------------------------------------------------------------ */
/* toolbar                                                            */
/* ------------------------------------------------------------------ */
static void build_toolbar(lv_obj_t *root)
{

    lv_obj_t *bottom_pannel = lv_obj_create(s_root);
    lv_obj_set_size(bottom_pannel, lv_pct(100), 48);
    lv_obj_add_style(bottom_pannel, get_bg_style_1(), 0);
    lv_obj_set_style_bg_color(bottom_pannel, COLOR_00C195, 0);
    lv_obj_align(bottom_pannel, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_border_width(bottom_pannel, 2, 0);
    lv_obj_set_style_border_color(bottom_pannel, COLOR_CCCCCC, 0);
    lv_obj_set_style_border_opa(bottom_pannel, LV_OPA_COVER, 0);
    
    lv_obj_t *menu_btn = lv_obj_create(bottom_pannel);
    lv_obj_set_size(menu_btn, 49, 44);
    lv_obj_add_style(menu_btn, get_bg_style_1(), 0);
    lv_obj_set_style_bg_color(menu_btn, COLOR_CCCCCC, 0);
    lv_obj_align(menu_btn, LV_ALIGN_RIGHT_MID, 0, 0);

    lv_obj_t *batt_com_pannel = lv_obj_create(bottom_pannel);
    lv_obj_set_size(batt_com_pannel, 262, 44);
    lv_obj_add_style(batt_com_pannel, get_bg_style_1(), 0);
    lv_obj_set_style_bg_color(batt_com_pannel, COLOR_000000, 0);
    lv_obj_align(batt_com_pannel, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_set_style_pad_all(batt_com_pannel, 3, 0);
    lv_obj_set_grid_dsc_array(batt_com_pannel, four_grid_dsc, one_grid_dsc);
    lv_obj_set_style_pad_column(batt_com_pannel, 4, 0);


    for(int com_i=0; com_i<4; com_i++)
    {
        // build_batt_com();
        lv_obj_t *item = lv_obj_create(batt_com_pannel);
        lv_obj_set_height(item, lv_pct(100));
            lv_obj_add_style(item, get_bg_style_1(), 0);
        lv_obj_set_style_bg_color(item, COLOR_F2F2F2, 0);
        lv_obj_set_grid_cell(item, 
                LV_GRID_ALIGN_STRETCH, com_i, 1, 
                LV_GRID_ALIGN_STRETCH, 0, 1);

    }
}
 
/* ------------------------------------------------------------------ */
/* bay                                                                */
/* ------------------------------------------------------------------ */


static void build_batt(lv_obj_t *parent, int bar_i, layout_type_t g_current_layout)
{

    batt_ctx_t item;
    item.cont = lv_obj_create(parent);
    lv_obj_add_style(item.cont, get_bg_style_1(), 0);
    lv_obj_set_style_bg_color(item.cont, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(item.cont, LV_OPA_TRANSP, 0);
    lv_obj_set_grid_cell(item.cont, 
            LV_GRID_ALIGN_STRETCH, g_current_layout == LAYOUT_VER ? bar_i : 0, 1, 
            LV_GRID_ALIGN_STRETCH, g_current_layout == LAYOUT_VER ? 0 : bar_i, 1);

    item.batt_terminal = lv_obj_create(item.cont);
    lv_obj_add_style(item.batt_terminal, get_bg_style_1(), 0);
    lv_obj_set_size(item.batt_terminal, 40, 10);
    lv_obj_set_style_bg_color(item.batt_terminal, COLOR_404040, 0);
    lv_obj_align(item.batt_terminal, LV_ALIGN_TOP_MID, 0, 0);

    item.batt_body = lv_obj_create(item.cont);
    lv_obj_add_style(item.batt_body, get_bg_style_1(), 0);
    lv_obj_set_size(item.batt_body, 76, 168);
    lv_obj_set_style_bg_color(item.batt_body, COLOR_262626, 0);
    lv_obj_align(item.batt_body, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_border_width(item.batt_body, 2, 0);
    lv_obj_set_style_border_color(item.batt_body, COLOR_404040, 0);
    lv_obj_set_style_border_opa(item.batt_body, LV_OPA_COVER, 0);


    //环形进度条
    lv_obj_t *batt_arc_cont  = lv_obj_create(item.batt_body);
    lv_obj_set_size(batt_arc_cont, 74, 40);//76-2
    lv_obj_add_style(batt_arc_cont, get_bg_style_1(), 0);
            lv_obj_set_style_bg_color(batt_arc_cont, COLOR_CLEAR, 0);
        lv_obj_set_style_bg_opa(batt_arc_cont, LV_OPA_TRANSP, 0);
    lv_obj_align(batt_arc_cont, LV_ALIGN_TOP_RIGHT, 0, 10);

    item.arc  = lv_arc_create(batt_arc_cont);
    lv_obj_remove_style(item.arc, NULL, LV_PART_KNOB);
    lv_obj_add_style(item.arc, get_bg_style_1(), 0);
    lv_obj_set_size(item.arc, 40, 40);
    lv_obj_center(item.arc);

    // 1. 设置背景弧（底层的灰色圆环）
    lv_arc_set_bg_angles(item.arc, 0, 360); // 0到360度，画一个完整的圆环
    lv_obj_set_style_arc_width(item.arc, 4, LV_PART_MAIN); // 确保背景弧线有宽度
    lv_obj_set_style_arc_color(item.arc, COLOR_0D0D0D, LV_PART_MAIN); // 设置背景颜色（深灰色）
    lv_obj_set_style_arc_opa(item.arc, LV_OPA_COVER, LV_PART_MAIN); //背景设为不透明

    // 2. 设置前景弧（进度指示器）
    lv_obj_set_style_arc_width(item.arc, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(item.arc, COLOR_808080, LV_PART_INDICATOR); // 进度条设为红色

    lv_obj_remove_flag(item.arc, LV_OBJ_FLAG_CLICKABLE);
    // 默认情况下，LVGL 的 Arc 进度是从 0度（3点钟）开始顺时针绘制的。
    lv_arc_set_rotation(item.arc, 270); // 将整个坐标系逆时针旋转 270度（即把起点从3点钟挪到12点钟）
    lv_arc_set_value(item.arc, 50);  
    

    item.workstatus_img = lv_image_create(batt_arc_cont);
    lv_image_set_src(item.workstatus_img, LV_SYMBOL_BARS);
    lv_obj_set_style_image_recolor(item.workstatus_img, COLOR_FFFFFF, 0);
    lv_obj_set_style_image_recolor_opa(item.workstatus_img, LV_OPA_COVER, 0);
    lv_obj_center(item.workstatus_img);

    lv_obj_t* text_bg = lv_obj_create(item.batt_body);
    lv_obj_set_size(text_bg, 
        g_current_layout == LAYOUT_VER ? lv_pct(100) : 70, 
        g_current_layout == LAYOUT_VER ? 50 : 60);
    lv_obj_add_style(text_bg, get_bg_style_1(), 0);
    // lv_obj_set_style_bg_color(text_bg, COLOR_CLEAR, 0);
    // lv_obj_set_style_bg_opa(text_bg, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_color(text_bg, COLOR_0066FF, 0);
    lv_obj_align(text_bg, 
        g_current_layout == LAYOUT_VER ? LV_ALIGN_TOP_MID : LV_ALIGN_LEFT_MID, 
        g_current_layout == LAYOUT_VER ? 0 : 65, 
        g_current_layout == LAYOUT_VER ? 66 : 0);
    lv_obj_set_style_pad_row(text_bg, 0, 0);
    lv_obj_set_grid_dsc_array(text_bg, one_grid_dsc, three_grid_dsc);
    lv_obj_remove_flag(text_bg, LV_OBJ_FLAG_CLICKABLE); //text_bg 以及它的任何子对象都不会响应点击事件,直接响应父级事件

    item.type_label = lv_label_create(text_bg);  
    item.volcur_label = lv_label_create(text_bg);
    item.time_label = lv_label_create(text_bg);
    
    lv_obj_set_style_text_color(item.type_label, COLOR_4D4D4D, 0);
    lv_label_set_text(item.type_label, "1.5VLi");
    // lv_obj_set_style_text_font(item.type_label, &font_FUSION_PIXEL_PROPORTIONAL_12_2, 0); //font_FUSION_PIXEL_PROPORTIONAL_12_2

    lv_obj_set_style_text_color(item.volcur_label, COLOR_4D4D4D, 0);
    lv_label_set_text(item.volcur_label, "12V/10A");
    // lv_obj_set_style_text_font(item.volcur_label, &font_FUSION_PIXEL_PROPORTIONAL_12_2, 0);

    lv_obj_set_style_text_color(item.time_label, COLOR_4D4D4D, 0);
    lv_label_set_text(item.time_label, "01:23:45");
    // lv_obj_set_style_text_font(item.time_label, &font_FUSION_PIXEL_PROPORTIONAL_12_2, 0);


    // item.type_label = lv_img_create(text_bg);  
    // lv_image_set_src(item.type_label, &img_type_1_5vli);
    // lv_obj_set_style_image_recolor_opa(item.type_label, LV_OPA_COVER, 0);
    // lv_obj_set_style_image_recolor(item.type_label, COLOR_FFFFFF, 0);


    // // 图像字符串容器，替换原 label
    // item.volcur_label = lv_obj_create(text_bg);
    // lv_obj_remove_style_all(item.volcur_label);                 // 去掉默认背景/边框/pad
    // lv_obj_set_style_bg_opa(item.volcur_label, LV_OPA_TRANSP, 0);
    // lv_obj_set_style_pad_all(item.volcur_label, 0, 0);
    // lv_obj_set_style_pad_column(item.volcur_label, 2, 0);       // 字距，可按需调
    // lv_obj_set_flex_flow(item.volcur_label, LV_FLEX_FLOW_ROW);
    // lv_obj_set_flex_align(item.volcur_label,
    //                     LV_FLEX_ALIGN_CENTER,                 // 主轴：水平居中
    //                     LV_FLEX_ALIGN_CENTER,                 // 交叉轴：垂直居中
    //                     LV_FLEX_ALIGN_CENTER);
    // lv_obj_remove_flag(item.volcur_label, LV_OBJ_FLAG_SCROLLABLE);
    // lv_obj_remove_flag(item.volcur_label, LV_OBJ_FLAG_CLICKABLE);
    // lv_obj_set_width(item.volcur_label, LV_SIZE_CONTENT);
    // lv_obj_set_height(item.volcur_label, LV_SIZE_CONTENT);


    // item.time_label = lv_obj_create(text_bg);
    // lv_obj_remove_style_all(item.time_label);                 // 去掉默认背景/边框/pad
    // lv_obj_set_style_bg_opa(item.time_label, LV_OPA_TRANSP, 0);
    // lv_obj_set_style_pad_all(item.time_label, 0, 0);
    // lv_obj_set_style_pad_column(item.time_label, 2, 0);       // 字距，可按需调
    // lv_obj_set_flex_flow(item.time_label, LV_FLEX_FLOW_ROW);
    // lv_obj_set_flex_align(item.time_label,
    //                     LV_FLEX_ALIGN_CENTER,                 // 主轴：水平居中
    //                     LV_FLEX_ALIGN_CENTER,                 // 交叉轴：垂直居中
    //                     LV_FLEX_ALIGN_CENTER);
    // lv_obj_remove_flag(item.time_label, LV_OBJ_FLAG_SCROLLABLE);
    // lv_obj_remove_flag(item.time_label, LV_OBJ_FLAG_CLICKABLE);
    // lv_obj_set_width(item.time_label, LV_SIZE_CONTENT);
    // lv_obj_set_height(item.time_label, LV_SIZE_CONTENT);

    // // 初始文案
    // set_volcur_image_text(item.volcur_label, "1.0V/1.2A");
    // char buf2[32];
    // format_time(buf2, 3665);
    // set_volcur_image_text(item.time_label, "-");

    // 设置它们在 Grid 中的位置（行索引 0,1,2）
    lv_obj_set_grid_cell(item.type_label, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 0, 1);
    lv_obj_set_grid_cell(item.volcur_label, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 1, 1);
    lv_obj_set_grid_cell(item.time_label, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 2, 1);


    lv_obj_t* setting_bg = lv_obj_create(item.batt_body);
    lv_obj_set_size(setting_bg, 
        g_current_layout == LAYOUT_VER ? 70 : 39, 
        g_current_layout == LAYOUT_VER ? 30 : 84); //76-2
    lv_obj_add_style(setting_bg, get_bg_style_1(), 0);
    lv_obj_set_style_bg_color(setting_bg, COLOR_003D4D, LV_PART_MAIN);
    // lv_obj_set_style_radius(setting_bg, g_current_layout == LAYOUT_VER ? 11 : 12, 0);
    lv_obj_align(setting_bg, 
        g_current_layout == LAYOUT_VER ? LV_ALIGN_BOTTOM_MID : LV_ALIGN_LEFT_MID, 
        g_current_layout == LAYOUT_VER ? 0 : 2,
        g_current_layout == LAYOUT_VER ? -9 : 0);
    lv_obj_set_style_bg_color(setting_bg, COLOR_404040, LV_STATE_PRESSED);

    item.setting_img = lv_image_create(setting_bg);
    lv_image_set_src(item.setting_img, LV_SYMBOL_CHARGE);
    lv_obj_set_style_image_recolor_opa(item.setting_img, LV_OPA_COVER, 0);
    lv_obj_set_style_image_recolor(item.setting_img, COLOR_CCCCCC, 0);
    lv_obj_set_style_image_recolor(item.setting_img, COLOR_FFFFFF, LV_STATE_PRESSED);
    lv_obj_center(item.setting_img);

}

static void build_bar_pannel(lv_obj_t *parent){
    layout_type_t g_current_layout = com_panel_cfg_1.layouts[com_panel_cfg_1.selected];
    int bar_cnt = g_current_layout == LAYOUT_VER ? 4 : 2;

    lv_obj_t *bar_pannel = lv_obj_create(parent);
    lv_obj_set_size(bar_pannel, lv_pct(100), 184);
    lv_obj_add_style(bar_pannel, get_bg_style_1(), 0);
    lv_obj_set_style_bg_color(bar_pannel, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(bar_pannel, LV_OPA_TRANSP, 0);
    lv_obj_align(bar_pannel, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_grid_dsc_array(bar_pannel, 
        g_current_layout == LAYOUT_VER ? four_grid_dsc : one_grid_dsc, 
        g_current_layout == LAYOUT_VER ? one_grid_dsc : two_grid_dsc);
    lv_obj_set_style_pad_column(bar_pannel, g_current_layout == LAYOUT_VER ? 4 : 0, 0);
    lv_obj_set_style_pad_row(bar_pannel, g_current_layout == LAYOUT_VER ? 0 : 4, 0);

    for (int bar_i = 0; bar_i < bar_cnt; bar_i++) {
        build_batt(bar_pannel, bar_i, g_current_layout);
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

lv_obj_t *ui_charger_create_1(lv_obj_t *parent)
{
    if (!parent) parent = lv_scr_act();
    
    s_root = lv_obj_create(parent);
    lv_obj_set_size(s_root, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(s_root, COLOR_CLEAR, 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_root, 0, 0);
    lv_obj_set_style_radius(s_root, 0, 0);
    lv_obj_set_style_pad_all(s_root, 2, 0);
    lv_obj_clear_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(s_root, 0, 0);


    build_bar_pannel(s_root);
    build_toolbar(s_root);
    
    return s_root;
}
