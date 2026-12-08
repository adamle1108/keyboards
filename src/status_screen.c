/*
 * Màn hình OLED 128x32 cho Corne.
 *
 * - Nửa trái (central): các widget trạng thái mặc định của ZMK (kết nối, pin, layer),
 *   thêm tên (CONFIG_CUSTOM_OLED_NAME, mặc định "duclv") ở giữa dòng trên.
 * - Nửa phải (peripheral): hình bàn tay giơ ngón giữa (src/finger_img.c, sinh bởi
 *   tools/gen_finger.py) chiếm phần lớn màn; kết nối và pin thu nhỏ ở mép trái.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zmk/display/widgets/output_status.h>
#include <zmk/display/widgets/peripheral_status.h>
#include <zmk/display/widgets/battery_status.h>
#include <zmk/display/widgets/layer_status.h>
#include <zmk/display/status_screen.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define IS_CENTRAL_HALF (!IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL))

#if IS_ENABLED(CONFIG_ZMK_WIDGET_BATTERY_STATUS)
static struct zmk_widget_battery_status battery_status_widget;
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_OUTPUT_STATUS)
static struct zmk_widget_output_status output_status_widget;
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_PERIPHERAL_STATUS)
static struct zmk_widget_peripheral_status peripheral_status_widget;
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_LAYER_STATUS)
static struct zmk_widget_layer_status layer_status_widget;
#endif

#if IS_CENTRAL_HALF

static void create_central_screen(lv_obj_t *screen) {
#if IS_ENABLED(CONFIG_ZMK_WIDGET_BATTERY_STATUS)
    zmk_widget_battery_status_init(&battery_status_widget, screen);
    lv_obj_align(zmk_widget_battery_status_obj(&battery_status_widget), LV_ALIGN_TOP_RIGHT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_OUTPUT_STATUS)
    zmk_widget_output_status_init(&output_status_widget, screen);
    lv_obj_align(zmk_widget_output_status_obj(&output_status_widget), LV_ALIGN_TOP_LEFT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_LAYER_STATUS)
    zmk_widget_layer_status_init(&layer_status_widget, screen);
    lv_obj_set_style_text_font(zmk_widget_layer_status_obj(&layer_status_widget),
                               lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_obj_align(zmk_widget_layer_status_obj(&layer_status_widget), LV_ALIGN_BOTTOM_LEFT, 0, 0);
#endif

    lv_obj_t *name_label = lv_label_create(screen);
    lv_label_set_text(name_label, CONFIG_CUSTOM_OLED_NAME);
    lv_obj_align(name_label, LV_ALIGN_TOP_MID, 0, 0);
}

#else /* nửa phải */

LV_IMG_DECLARE(finger_img);

static void create_peripheral_screen(lv_obj_t *screen) {
    /* Bàn tay sát mép phải (đầu ngón tay hướng về phía đầu cắm cáp). */
    lv_obj_t *finger = lv_img_create(screen);
    lv_img_set_src(finger, &finger_img);
    lv_obj_align(finger, LV_ALIGN_RIGHT_MID, 0, 0);

#if IS_ENABLED(CONFIG_ZMK_WIDGET_PERIPHERAL_STATUS)
    zmk_widget_peripheral_status_init(&peripheral_status_widget, screen);
    lv_obj_set_style_text_font(zmk_widget_peripheral_status_obj(&peripheral_status_widget),
                               lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_obj_align(zmk_widget_peripheral_status_obj(&peripheral_status_widget), LV_ALIGN_TOP_LEFT, 0,
                 0);
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_BATTERY_STATUS)
    zmk_widget_battery_status_init(&battery_status_widget, screen);
    lv_obj_set_style_text_font(zmk_widget_battery_status_obj(&battery_status_widget),
                               lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_obj_align(zmk_widget_battery_status_obj(&battery_status_widget), LV_ALIGN_BOTTOM_LEFT, 0, 0);
#endif
}

#endif /* IS_CENTRAL_HALF */

lv_obj_t *zmk_display_status_screen() {
    lv_obj_t *screen = lv_obj_create(NULL);

#if IS_CENTRAL_HALF
    create_central_screen(screen);
#else
    create_peripheral_screen(screen);
#endif

    return screen;
}
