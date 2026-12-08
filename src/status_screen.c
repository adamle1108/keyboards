/*
 * Màn hình OLED 128x32 cho Corne.
 *
 * - Nửa trái (central): các widget trạng thái mặc định của ZMK (kết nối, pin, layer),
 *   thêm tên (CONFIG_CUSTOM_OLED_NAME, mặc định "duclv") ở giữa dòng trên.
 * - Nửa phải (peripheral): hoạt hình bàn tay giơ ngón giữa (khung hình trong
 *   src/finger_img.c, sinh bởi tools/gen_finger.py): nắm tay -> ngón giữa bật lên ->
 *   tia sáng nhấp nháy -> giữ -> gập xuống, lặp lại. Kết nối và pin thu nhỏ ở mép trái.
 *   Khi bàn phím rảnh (màn tắt) hoạt hình dừng ở khung giơ thẳng để đỡ tốn pin.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zmk/display/widgets/output_status.h>
#include <zmk/display/widgets/peripheral_status.h>
#include <zmk/display/widgets/battery_status.h>
#include <zmk/display/widgets/layer_status.h>
#include <zmk/display/status_screen.h>

#include <zephyr/kernel.h>
#include <zmk/activity.h>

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

LV_IMG_DECLARE(finger_fist);
LV_IMG_DECLARE(finger_half);
LV_IMG_DECLARE(finger_full);
LV_IMG_DECLARE(finger_flash);

struct finger_step {
    const lv_img_dsc_t *img;
    uint16_t ms;
};

/* Một chu kỳ hoạt hình. */
static const struct finger_step finger_steps[] = {
    {&finger_fist, 900},  /* nắm tay */
    {&finger_half, 70},   /* ngón giữa bật lên */
    {&finger_full, 70},   /* giơ thẳng */
    {&finger_flash, 200}, /* tia sáng nhấp nháy 3 lần */
    {&finger_full, 200},  {&finger_flash, 200}, {&finger_full, 200},
    {&finger_flash, 200}, {&finger_full, 900}, /* giữ */
    {&finger_half, 70},                       /* gập xuống */
};

#define IDLE_POLL_MS 1000

static lv_obj_t *finger_obj;
static uint8_t finger_index;
static bool finger_paused;

static void finger_tick_cb(lv_timer_t *timer) {
    if (zmk_activity_get_state() != ZMK_ACTIVITY_ACTIVE) {
        /* Màn sắp tắt hoặc đã tắt: đứng yên ở khung giơ thẳng, kiểm tra thưa hơn. */
        if (!finger_paused) {
            finger_paused = true;
            lv_img_set_src(finger_obj, &finger_full);
        }
        lv_timer_set_period(timer, IDLE_POLL_MS);
        return;
    }

    if (finger_paused) {
        finger_paused = false;
        finger_index = 0;
    }

    const struct finger_step *step = &finger_steps[finger_index];
    lv_img_set_src(finger_obj, step->img);
    lv_timer_set_period(timer, step->ms);
    finger_index = (finger_index + 1) % ARRAY_SIZE(finger_steps);
}

static void create_peripheral_screen(lv_obj_t *screen) {
    /* Bàn tay sát mép phải (đầu ngón tay hướng về phía đầu cắm cáp). */
    finger_obj = lv_img_create(screen);
    lv_img_set_src(finger_obj, &finger_fist);
    lv_obj_align(finger_obj, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_timer_create(finger_tick_cb, finger_steps[0].ms, NULL);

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
