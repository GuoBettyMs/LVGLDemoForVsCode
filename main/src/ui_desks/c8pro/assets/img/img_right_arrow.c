#ifdef __has_include
    #if __has_include("lvgl.h")
        #ifndef LV_LVGL_H_INCLUDE_SIMPLE
            #define LV_LVGL_H_INCLUDE_SIMPLE
        #endif
    #endif
#endif

#if defined(LV_LVGL_H_INCLUDE_SIMPLE)
    #include "lvgl.h"
#else
    #include "lvgl/lvgl.h"
#endif


#ifndef LV_ATTRIBUTE_MEM_ALIGN
#define LV_ATTRIBUTE_MEM_ALIGN
#endif

#ifndef LV_ATTRIBUTE_IMG_IMG_RIGHT_ARROW
#define LV_ATTRIBUTE_IMG_IMG_RIGHT_ARROW
#endif

const LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST LV_ATTRIBUTE_IMG_IMG_RIGHT_ARROW uint8_t img_right_arrow_map[] = {
  0xad, 0x40, 0x00, 0x00, 
  0xff, 0xfa, 0x10, 0x00, 
  0xff, 0xff, 0xe5, 0x00, 
  0xff, 0xff, 0xff, 0xb1, 
  0xff, 0xff, 0xff, 0xfd, 
  0xff, 0xff, 0xff, 0xfd, 
  0xff, 0xff, 0xff, 0xb1, 
  0xff, 0xff, 0xe5, 0x00, 
  0xff, 0xfa, 0x10, 0x00, 
  0xad, 0x40, 0x00, 0x00, 
};

const lv_img_dsc_t img_right_arrow = {
  .header.cf = LV_COLOR_FORMAT_A4,
//   .header.always_zero = 0,
//   .header.reserved = 0,
  .header.w = 8,
  .header.h = 10,
  .data_size = 40,
  .data = img_right_arrow_map,
};
