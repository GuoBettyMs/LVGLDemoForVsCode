/**
 * @file image_defines.h
 *
 */

#ifndef IMAGE_DEFINES_H
#define IMAGE_DEFINES_H


#ifdef __cplusplus
extern "C" {
#endif


/*********************
 *      INCLUDES
 *********************/



/*********************
 *      DEFINES
 *********************/

// 兼容v8的过渡宏（可选）
#if LVGL_VERSION_MAJOR < 9
    #define LV_IMAGE_DECLARE(img) LV_IMG_DECLARE(img)
#endif


// 声明图像描述符


//batt panel
LV_IMAGE_DECLARE(img_small_charge);
LV_IMAGE_DECLARE(img_small_cycle);
LV_IMAGE_DECLARE(img_small_analyse);
LV_IMAGE_DECLARE(img_small_activate);
LV_IMAGE_DECLARE(img_small_storage);
LV_IMAGE_DECLARE(img_small_destroy);
LV_IMAGE_DECLARE(img_small_discharge);
LV_IMAGE_DECLARE(img_small_none);
LV_IMAGE_DECLARE(img_setting_1);
LV_IMAGE_DECLARE(img_setting_2);
LV_IMAGE_DECLARE(img_setting_3);
LV_IMAGE_DECLARE(img_setting_4);
LV_IMAGE_DECLARE(img_setting_a);
LV_IMAGE_DECLARE(img_setting_b);
LV_IMAGE_DECLARE(img_system_menu);


//info panel
LV_IMAGE_DECLARE(img_arrow_back);
LV_IMAGE_DECLARE(img_info_setting);
LV_IMAGE_DECLARE(img_info_type);
LV_IMAGE_DECLARE(img_info_per);
LV_IMAGE_DECLARE(img_info_chart);
LV_IMAGE_DECLARE(img_info_mOhm);
LV_IMAGE_DECLARE(img_info_mwh);


//menu tab panel
LV_IMAGE_DECLARE(img_menu_setting);
LV_IMAGE_DECLARE(img_wifi);
LV_IMAGE_DECLARE(img_mobile_con);
LV_IMAGE_DECLARE(img_sound);
LV_IMAGE_DECLARE(img_no_sound);
LV_IMAGE_DECLARE(img_home_lock);
LV_IMAGE_DECLARE(img_home_unlock);
LV_IMAGE_DECLARE(img_pause);
LV_IMAGE_DECLARE(img_start);


//menu panel
LV_IMAGE_DECLARE(img_menu_volume);
LV_IMAGE_DECLARE(img_brightness);
LV_IMAGE_DECLARE(img_capacitylimit);
LV_IMAGE_DECLARE(img_menu_charging);
LV_IMAGE_DECLARE(img_menu_language);
LV_IMAGE_DECLARE(img_menu_selftest);
LV_IMAGE_DECLARE(img_menu_restore);
LV_IMAGE_DECLARE(img_menu_sysinfo);




//任务设置页面
LV_IMAGE_DECLARE(img_right_arrow);
LV_IMAGE_DECLARE(img_chemistry);
LV_IMAGE_DECLARE(img_task_selection);
LV_IMAGE_DECLARE(img_condition);
LV_IMAGE_DECLARE(img_current_setting);
LV_IMAGE_DECLARE(img_charge_current);
LV_IMAGE_DECLARE(img_discharge_current);
LV_IMAGE_DECLARE(img_task_cycle);
LV_IMAGE_DECLARE(img_task_start);



#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /*IMAGE_DEFINES_H*/