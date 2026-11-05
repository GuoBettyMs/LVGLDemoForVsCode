/* custom_types.h */
#ifndef CUSTOM_TYPES_H
#define CUSTOM_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif


// typedef enum layout_type_t {
//     LAYOUT_VER = 0,
//     LAYOUT_HOR = 1,
//     LAYOUT_COUNT
// } layout_type_t;


// static const lv_coord_t *get_batt_comp_col_dsc(uint8_t slave_device_count)
// {
//     static const lv_coord_t one_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; // 1行/列等高
//     static const lv_coord_t three_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
//     static const lv_coord_t two_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; // 2行/列等高
//     static const lv_coord_t four_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; // 4行/列等宽
//     static const lv_coord_t five_grid_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),  LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};

//     static const lv_coord_t *const tbl[] = {
//         one_grid_dsc,     // 1
//         two_grid_dsc,     // 2
//         three_grid_dsc,   // 3
//         four_grid_dsc,    // 4
//         five_grid_dsc,
//     };

//     if (slave_device_count >= 1 && slave_device_count <= 5)
//         return tbl[slave_device_count - 1];

//     return tbl[0];   // 默认/越界
// }


#ifdef __cplusplus
}
#endif

#endif /* CUSTOM_TYPES_H */