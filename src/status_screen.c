/*
 * Màn hình OLED 128x32 cho Corne.
 *
 * - Nửa trái (central): các widget trạng thái mặc định của ZMK, thêm tên
 *   (CONFIG_CUSTOM_OLED_NAME, mặc định "duclv") ở giữa dòng trên.
 * - Nửa phải (peripheral): pin, kết nối, tên ở dòng trên, và một con mèo pixel
 *   chạy ở dòng dưới. Gõ càng nhanh mèo chạy càng nhanh; ngừng gõ thì mèo ngồi.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>

#include <zmk/display/widgets/output_status.h>
#include <zmk/display/widgets/peripheral_status.h>
#include <zmk/display/widgets/battery_status.h>
#include <zmk/display/widgets/layer_status.h>
#include <zmk/display/status_screen.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>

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

#if !IS_CENTRAL_HALF
/* ------------------------------------------------------------------------- */
/* Mèo chạy theo tốc độ gõ (chỉ nửa phải)                                     */
/* ------------------------------------------------------------------------- */

#define CAT_W 20
#define CAT_H 11
#define CAT_STRIDE ((CAT_W + 7) / 8)
#define CAT_BUF_SIZE (8 + CAT_STRIDE * CAT_H) /* 2 màu palette x 4 byte + bitmap */

#define CAT_Y (32 - 1 - CAT_H) /* chân mèo chạm vạch đất ở hàng cuối */
#define CAT_MAX_X 92           /* chừa chỗ cho số WPM ở góc dưới phải */
#define CAT_STEP_PX 3

#define SPEED_TICK_MS 250
/* Mỗi lần nhấn trong 1 tick 250 ms = 240 phím/phút = 48 từ/phút (5 ký tự/từ).
 * Nửa phải chỉ thấy khoảng một nửa số phím, nên nhân đôi: 96 WPM mỗi phím/tick. */
#define WPM_PER_PRESS_PER_TICK 96

/* '#' = điểm sáng. Mỗi dòng đúng CAT_W ký tự. */
static const char *const cat_run1_art[CAT_H] = {
    "...............#...#", "...............#####", "#..............#.#.#",
    ".#.............#####", "..#....###########..", "...##############...",
    "...#############....", "...############.....", "..##.........##.....",
    ".##...........##....", "##.............##...",
};

static const char *const cat_run2_art[CAT_H] = {
    "...............#...#", "#..............#####", ".#.............#.#.#",
    "..#............#####", "...#...##########...", "...##############...",
    "...#############....", "....###########.....", "....###....###......",
    "....#.#....#.#......", "...#...#..#...#.....",
};

static const char *const cat_sit_art[CAT_H] = {
    "....#.......#.......", "....##.....##.......", "....#########.......",
    "....#.##.##.#.......", "....#########.......", ".....#######........",
    "....#########.......", "....##########......", "....#########.#.....",
    "....#########.#.....", ".....##...##.##.....",
};

static uint8_t cat_run1_buf[CAT_BUF_SIZE];
static uint8_t cat_run2_buf[CAT_BUF_SIZE];
static uint8_t cat_sit_buf[CAT_BUF_SIZE];
static lv_img_dsc_t cat_run1_img;
static lv_img_dsc_t cat_run2_img;
static lv_img_dsc_t cat_sit_img;

static lv_obj_t *cat_obj;
static lv_obj_t *wpm_label;
static lv_timer_t *cat_timer;

static atomic_t key_presses;
static int32_t wpm_x10;
static int32_t shown_wpm = -1;
static int16_t cat_x;
static bool cat_frame;
static bool cat_sitting;

static void build_sprite(uint8_t *buf, const char *const *rows, lv_img_dsc_t *dsc) {
    memset(buf, 0, CAT_BUF_SIZE);
    /* Palette (lv_color32_t: B, G, R, A): màu 0 = đen, màu 1 = trắng (điểm sáng). */
    buf[3] = 0xFF;
    buf[4] = 0xFF;
    buf[5] = 0xFF;
    buf[6] = 0xFF;
    buf[7] = 0xFF;

    for (int y = 0; y < CAT_H; y++) {
        for (int x = 0; x < CAT_W && rows[y][x] != '\0'; x++) {
            if (rows[y][x] == '#') {
                buf[8 + y * CAT_STRIDE + x / 8] |= 0x80 >> (x % 8);
            }
        }
    }

    dsc->header.cf = LV_IMG_CF_INDEXED_1BIT;
    dsc->header.always_zero = 0;
    dsc->header.reserved = 0;
    dsc->header.w = CAT_W;
    dsc->header.h = CAT_H;
    dsc->data_size = CAT_BUF_SIZE;
    dsc->data = buf;
}

static int oled_cat_key_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev != NULL && ev->state) {
        atomic_inc(&key_presses);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(oled_cat, oled_cat_key_listener);
ZMK_SUBSCRIPTION(oled_cat, zmk_position_state_changed);

static uint32_t cat_period_ms(int32_t wpm) {
    if (wpm <= 0) {
        return 500;
    }
    int32_t period = 320 - wpm * 3;
    return CLAMP(period, 60, 320);
}

static void speed_tick_cb(lv_timer_t *timer) {
    ARG_UNUSED(timer);

    int32_t presses = atomic_set(&key_presses, 0);
    int32_t instant_x10 = presses * WPM_PER_PRESS_PER_TICK * 10;

    /* Làm mượt: hằng số thời gian khoảng 2,5 giây. */
    wpm_x10 = (wpm_x10 * 9 + instant_x10) / 10;
    if (wpm_x10 < 5) {
        wpm_x10 = 0;
    }

    int32_t wpm = wpm_x10 / 10;
    if (wpm != shown_wpm) {
        shown_wpm = wpm;
        if (wpm > 0) {
            char text[12];
            snprintf(text, sizeof(text), "%d wpm", (int)wpm);
            lv_label_set_text(wpm_label, text);
        } else {
            lv_label_set_text(wpm_label, "zz");
        }
        lv_obj_align(wpm_label, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
        lv_timer_set_period(cat_timer, cat_period_ms(wpm));
    }
}

static void cat_tick_cb(lv_timer_t *timer) {
    ARG_UNUSED(timer);

    if (shown_wpm <= 0) {
        if (!cat_sitting) {
            cat_sitting = true;
            if (cat_x < 0) {
                cat_x = 0;
                lv_obj_set_x(cat_obj, cat_x);
            }
            lv_img_set_src(cat_obj, &cat_sit_img);
        }
        return;
    }

    cat_sitting = false;
    cat_frame = !cat_frame;
    lv_img_set_src(cat_obj, cat_frame ? &cat_run1_img : &cat_run2_img);

    cat_x += CAT_STEP_PX;
    if (cat_x > CAT_MAX_X) {
        cat_x = -CAT_W;
    }
    lv_obj_set_x(cat_obj, cat_x);
}

static void create_running_cat(lv_obj_t *screen) {
    build_sprite(cat_run1_buf, cat_run1_art, &cat_run1_img);
    build_sprite(cat_run2_buf, cat_run2_art, &cat_run2_img);
    build_sprite(cat_sit_buf, cat_sit_art, &cat_sit_img);

    /* Vạch đất ở hàng dưới cùng, dài tới chỗ số WPM. */
    lv_obj_t *ground = lv_obj_create(screen);
    lv_obj_remove_style_all(ground);
    lv_obj_set_size(ground, CAT_MAX_X + CAT_W - 6, 1);
    lv_obj_set_style_bg_color(ground, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ground, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_pos(ground, 0, 31);

    cat_obj = lv_img_create(screen);
    lv_img_set_src(cat_obj, &cat_sit_img);
    cat_x = 0;
    cat_sitting = true;
    lv_obj_set_pos(cat_obj, cat_x, CAT_Y);

    wpm_label = lv_label_create(screen);
    lv_obj_set_style_text_font(wpm_label, lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_label_set_text(wpm_label, "zz");
    lv_obj_align(wpm_label, LV_ALIGN_BOTTOM_RIGHT, 0, 0);

    cat_timer = lv_timer_create(cat_tick_cb, cat_period_ms(0), NULL);
    lv_timer_create(speed_tick_cb, SPEED_TICK_MS, NULL);
}
#endif /* !IS_CENTRAL_HALF */

lv_obj_t *zmk_display_status_screen() {
    lv_obj_t *screen = lv_obj_create(NULL);

#if IS_ENABLED(CONFIG_ZMK_WIDGET_BATTERY_STATUS)
    zmk_widget_battery_status_init(&battery_status_widget, screen);
    lv_obj_align(zmk_widget_battery_status_obj(&battery_status_widget), LV_ALIGN_TOP_RIGHT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_OUTPUT_STATUS)
    zmk_widget_output_status_init(&output_status_widget, screen);
    lv_obj_align(zmk_widget_output_status_obj(&output_status_widget), LV_ALIGN_TOP_LEFT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_PERIPHERAL_STATUS)
    zmk_widget_peripheral_status_init(&peripheral_status_widget, screen);
    lv_obj_align(zmk_widget_peripheral_status_obj(&peripheral_status_widget), LV_ALIGN_TOP_LEFT, 0,
                 0);
#endif

#if IS_ENABLED(CONFIG_ZMK_WIDGET_LAYER_STATUS)
    zmk_widget_layer_status_init(&layer_status_widget, screen);
    lv_obj_set_style_text_font(zmk_widget_layer_status_obj(&layer_status_widget),
                               lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_obj_align(zmk_widget_layer_status_obj(&layer_status_widget), LV_ALIGN_BOTTOM_LEFT, 0, 0);
#endif

    /* Tên ở giữa dòng trên, cả hai nửa. */
    lv_obj_t *name_label = lv_label_create(screen);
    lv_label_set_text(name_label, CONFIG_CUSTOM_OLED_NAME);
    lv_obj_align(name_label, LV_ALIGN_TOP_MID, 0, 0);

#if !IS_CENTRAL_HALF
    create_running_cat(screen);
#endif

    return screen;
}
