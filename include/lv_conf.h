#if 1
#ifndef LV_CONF_H
#define LV_CONF_H

/* ===== Màu sắc ===== */
#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0

/* ===== Bộ nhớ LVGL ===== */
#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (96U * 1024U)

/* ===== Tick (đồng hồ) ===== */
#define LV_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

/* ===== Tốc độ làm mới ===== */
#define LV_DISP_DEF_REFR_PERIOD 30
#define LV_INDEV_DEF_READ_PERIOD 30

/* ===== Font (có kèm biểu tượng LV_SYMBOL_*) ===== */
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* ===== Theme ===== */
#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 1

/* ===== Bố cục + widget đang dùng ===== */
#define LV_USE_FLEX 1
#define LV_USE_GRID 1
#define LV_USE_LABEL 1
#define LV_USE_BAR 1
#define LV_USE_BTN 1
#define LV_USE_SWITCH 1

/* ===== Tắt các thứ không cần (tiết kiệm RAM/flash) ===== */
#define LV_USE_LOG 0
#define LV_USE_PERF_MONITOR 0
#define LV_USE_MEM_MONITOR 0

#endif
#endif
