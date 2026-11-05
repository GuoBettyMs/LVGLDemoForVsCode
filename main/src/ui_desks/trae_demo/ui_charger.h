/*
* ui_charger.h - LVGL screen for the 4-slot battery charger UI
*                (reproduced from the supplied 320 x 240 SVG mock-up).
*
* The mock-up is an A4 Inkscape document whose screen area measures
* 84.667 x 63.5 mm; at 96 dpi that is exactly 320 x 240 px, so every
* coordinate in ui_charger.c is taken 1:1 from the SVG (in pixels).
*
* Layout
*   ---------------------------------------------------------------
*   | [bar][bar][bar][bar]                          <- slot status bars
*   | [slot1][slot2][slot3][slot4]                  <- 4 charger bays
*   |         (ring + icon + 3 text rows + gear#)
*   | [wifi][lock] [  legend/battery panel  ][menu] <- bottom toolbar
*   ---------------------------------------------------------------
*
* Requires LVGL v8.2 / v8.3 or v9.x, a colour display of at least
* 320x240 and the built-in Montserrat fonts (montserrat_12/16/20, which
* also carry the LV_SYMBOL_* glyphs).
*/
 
#ifndef UI_CHARGER_H
#define UI_CHARGER_H
 
#include "lvgl.h"
 
#ifdef __cplusplus
extern "C" {
#endif
 



/* Icon shown in the middle of a bay. */
typedef enum {
UI_ICON_CHARGE = 0,   /* lightning bolt   */
UI_ICON_REFRESH,      /* circular arrows  */
UI_ICON_NONE          /* no icon          */
} ui_icon_t;
 
/**
* Build the whole screen.
* @param parent  object the UI is created in, pass lv_scr_act() for the
*                full screen, or any 320x240 container.
* @return        the root container (320 x 240).
*/
lv_obj_t *ui_charger_create_1(lv_obj_t *parent);
 
/**
* Update a bay that is charging/discharging.
* @param idx       0..3
* @param icon      icon drawn inside the progress ring
* @param mode      line 1, e.g. "1.5V Li"
* @param power     line 2, e.g. "1.20V/1.0A"
* @param time      line 3, e.g. "01:23:45"
* @param progress  ring fill in percent (0..100)
*/
void ui_charger_set_slot(int idx, ui_icon_t icon,
const char *mode, const char *power,
const char *time, int progress);
 
/** Mark a bay as not charging: shows the X icon and "-- --" rows. */
void ui_charger_set_slot_error(int idx);
 
/** Mark a bay as empty: shows only the "-- --" rows. */
void ui_charger_set_slot_empty(int idx);
 
#ifdef __cplusplus
}
#endif
 
#endif /* UI_CHARGER_H */