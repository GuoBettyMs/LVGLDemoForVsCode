/**
* @file    task_panel.h
* @brief   "Task" settings panel (LVGL v9) reproduced from test.svg.
*
* The panel is a 4-row list (Chemistry / Task / Current / Condition).  Every
* row carries an icon, a caption and the current value.  Tapping a row opens a
* child list on the right-hand side showing all options of that row; the option
* that is currently selected is highlighted.  Picking another option closes the
* list and updates the value shown in the parent row.
*/
#ifndef TASK_PANEL_H
#define TASK_PANEL_H
 
#ifdef __cplusplus
extern "C" {
#endif
 
#include "lvgl.h"
 
#define TASK_PANEL_ROWS 8
 

/** One configurable row of the panel. */
typedef struct {
    const char            *label;         /* row caption, e.g. "Chemistry"              */
    const lv_image_dsc_t  *icon;          /* A8 sprite drawn at the left                */
    const char *const     *options;       /* option strings                             */
    uint8_t                option_count;  /* number of options                          */
    uint8_t                selected;      /* index of the current value(init value)     */
} task_row_cfg_t;
// typedef struct {
//     const char            *label;         /* row caption, e.g. "Chemistry"              */
//     const lv_image_dsc_t  *icon;          /* A8 sprite drawn at the left                */
//     int32_t                 *options;       /* option strings                             */
//     uint8_t                option_count;  /* number of options                          */
//     uint8_t                selected;      /* index of the current value(init value)     */
// } task_row_cfg_t;
  
/** Whole panel description. */
typedef struct {
    const char     *title;                 /* header caption, e.g. "Task"    */
    task_row_cfg_t  rows[TASK_PANEL_ROWS];
    void          (*on_back)(void);        /* back button pressed (may be NULL) */
} task_panel_cfg_t;
 
/**
* Build the panel as a child of @p parent.
*
* @return the panel root object; keep it if you want to change values later.
*/
static lv_obj_t *task_panel_create(lv_obj_t *parent, const task_panel_cfg_t *cfg);
 
/**
* Programmatically select an option of a row.  Updates both the parent value
* label and the highlight inside the child list (if it is open).
*/
void task_panel_set_option(lv_obj_t *panel, uint8_t row, uint8_t option);
 
#ifdef __cplusplus
}
#endif
#endif /* TASK_PANEL_H */