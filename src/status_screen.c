/*
 * Màn hình OLED 128x32 cho Corne.
 *
 * - Nửa trái (central): hoạt hình bàn tay giơ ngón giữa (khung hình trong
 *   src/finger_img.c, sinh bởi tools/gen_finger.py). Cột trạng thái bên trái:
 *     dòng 1: kết nối (USB/BT), biểu tượng sạc, % pin bằng số
 *     dòng 2: ô CAPS sáng khi Caps Lock bật
 *     dòng 3: tên layer
 *   Khi bàn phím rảnh, hoạt hình dừng ở khung giơ thẳng để đỡ tốn pin.
 * - Nửa phải (peripheral): kết nối với nửa trái, % pin bằng số, tên "Duc Le" vẽ bằng
 *   font pixel (src/name_img.c, sinh bởi tools/gen_name.py) và ô CAPS.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include <zephyr/kernel.h>

#include <zmk/display/widgets/output_status.h>
#include <zmk/display/widgets/peripheral_status.h>
#include <zmk/display/status_screen.h>
#include <zmk/display.h>
#include <zmk/activity.h>
#include <zmk/battery.h>
#include <zmk/usb.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define IS_CENTRAL_HALF (!IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL))

#if IS_CENTRAL_HALF
#include <zmk/hid_indicators.h>
#endif

/* Bit Caps Lock trong báo cáo LED của HID (bit 0 = Num Lock, bit 1 = Caps Lock). */
#define HID_LED_CAPS_LOCK BIT(1)

/* ------------------------------------------------------------------------- */
/* Phần dùng chung cho hai nửa: % pin và ô CAPS                               */
/* ------------------------------------------------------------------------- */

static lv_obj_t *battery_label; /* "87%" */
static lv_obj_t *charge_label;  /* biểu tượng sạc, chỉ hiện khi cắm USB */
static lv_obj_t *caps_box;

static void layout_battery(bool charging);

struct battery_text_state {
    uint8_t level;
    bool charging;
};

static void battery_text_update_cb(struct battery_text_state state) {
    if (battery_label == NULL) {
        return;
    }
    char text[6];
    snprintf(text, sizeof(text), "%u%%", (unsigned int)MIN(state.level, 100));
    lv_label_set_text(battery_label, text);

    if (state.charging) {
        lv_obj_clear_flag(charge_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(charge_label, LV_OBJ_FLAG_HIDDEN);
    }
    layout_battery(state.charging);
}

static struct battery_text_state battery_text_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev =
        (eh != NULL) ? as_zmk_battery_state_changed(eh) : NULL;
    return (struct battery_text_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .charging = zmk_usb_is_powered(),
#else
        .charging = false,
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_text, struct battery_text_state, battery_text_update_cb,
                            battery_text_get_state)
ZMK_SUBSCRIPTION(widget_battery_text, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_text, zmk_usb_conn_state_changed);
#endif

struct caps_state {
    bool on;
};

static void caps_update_cb(struct caps_state state) {
    if (caps_box == NULL) {
        return;
    }
    if (state.on) {
        lv_obj_clear_flag(caps_box, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(caps_box, LV_OBJ_FLAG_HIDDEN);
    }
}

static struct caps_state caps_get_state(const zmk_event_t *eh) {
    static zmk_hid_indicators_t last;
    const struct zmk_hid_indicators_changed *ev =
        (eh != NULL) ? as_zmk_hid_indicators_changed(eh) : NULL;
    if (ev != NULL) {
        last = ev->indicators;
    }
#if IS_CENTRAL_HALF
    else {
        last = zmk_hid_indicators_get_current_profile();
    }
#endif
    return (struct caps_state){.on = (last & HID_LED_CAPS_LOCK) != 0};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_caps, struct caps_state, caps_update_cb, caps_get_state)
ZMK_SUBSCRIPTION(widget_caps, zmk_hid_indicators_changed);

static lv_obj_t *create_caps_box(lv_obj_t *screen, lv_coord_t x, lv_coord_t y) {
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, 34, 10);
    lv_obj_set_style_bg_color(box, lv_color_black(), LV_PART_MAIN); /* "đen" LVGL = sáng trên OLED */
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_pos(box, x, y);

    lv_obj_t *text = lv_label_create(box);
    lv_obj_set_style_text_font(text, &lv_font_unscii_8, LV_PART_MAIN);
    lv_obj_set_style_text_color(text, lv_color_white(), LV_PART_MAIN); /* chữ tối trên ô sáng */
    lv_label_set_text(text, "CAPS");
    lv_obj_align(text, LV_ALIGN_CENTER, 0, 0);

    lv_obj_add_flag(box, LV_OBJ_FLAG_HIDDEN);
    return box;
}

static void create_battery_labels(lv_obj_t *screen) {
    charge_label = lv_label_create(screen);
    lv_obj_set_style_text_font(charge_label, lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_label_set_text(charge_label, LV_SYMBOL_CHARGE);
    lv_obj_add_flag(charge_label, LV_OBJ_FLAG_HIDDEN);

    battery_label = lv_label_create(screen);
    lv_obj_set_style_text_font(battery_label, &lv_font_unscii_8, LV_PART_MAIN);
    lv_label_set_text(battery_label, "");
}

#if IS_CENTRAL_HALF
/* ------------------------------------------------------------------------- */
/* Nửa trái                                                                    */
/* ------------------------------------------------------------------------- */

#if IS_ENABLED(CONFIG_ZMK_WIDGET_OUTPUT_STATUS)
static struct zmk_widget_output_status output_status_widget;
#endif

#define SIDE_COLUMN_W 52 /* phần màn bên trái bàn tay */

static void layout_battery(bool charging) {
    /* Dòng 1: [USB/BT] [sạc] 87% */
    lv_obj_set_pos(charge_label, 13, 0);
    lv_obj_set_pos(battery_label, charging ? 22 : 14, 2);
}

/* --- Tên layer gọn --- */

static lv_obj_t *layer_label;

struct short_layer_state {
    zmk_keymap_layer_index_t index;
    const char *name;
};

static void short_layer_update_cb(struct short_layer_state state) {
    if (layer_label == NULL) {
        return;
    }
    if (state.name != NULL && state.name[0] != '\0') {
        lv_label_set_text(layer_label, state.name);
    } else {
        char text[12];
        snprintf(text, sizeof(text), "Layer %d", (int)state.index);
        lv_label_set_text(layer_label, text);
    }
}

static struct short_layer_state short_layer_get_state(const zmk_event_t *eh) {
    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    return (struct short_layer_state){
        .index = index,
        .name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index)),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_short_layer, struct short_layer_state, short_layer_update_cb,
                            short_layer_get_state)
ZMK_SUBSCRIPTION(widget_short_layer, zmk_layer_state_changed);

/* --- Hoạt hình bàn tay --- */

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

static void create_central_screen(lv_obj_t *screen) {
    /* Bàn tay sát mép phải (đầu ngón tay hướng về phía đầu cắm cáp). */
    finger_obj = lv_img_create(screen);
    lv_img_set_src(finger_obj, &finger_fist);
    lv_obj_align(finger_obj, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_timer_create(finger_tick_cb, finger_steps[0].ms, NULL);

#if IS_ENABLED(CONFIG_ZMK_WIDGET_OUTPUT_STATUS)
    zmk_widget_output_status_init(&output_status_widget, screen);
    lv_obj_set_style_text_font(zmk_widget_output_status_obj(&output_status_widget),
                               lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_obj_set_pos(zmk_widget_output_status_obj(&output_status_widget), 0, 0);
#endif

    create_battery_labels(screen);
    caps_box = create_caps_box(screen, 0, 12);

    layer_label = lv_label_create(screen);
    lv_obj_set_style_text_font(layer_label, &lv_font_unscii_8, LV_PART_MAIN);
    lv_label_set_long_mode(layer_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(layer_label, SIDE_COLUMN_W - 2);
    lv_obj_set_pos(layer_label, 0, 24);

    widget_battery_text_init();
    widget_caps_init();
    widget_short_layer_init();
}

#else
/* ------------------------------------------------------------------------- */
/* Nửa phải                                                                    */
/* ------------------------------------------------------------------------- */

#if IS_ENABLED(CONFIG_ZMK_WIDGET_PERIPHERAL_STATUS)
static struct zmk_widget_peripheral_status peripheral_status_widget;
#endif

LV_IMG_DECLARE(name_img);

static void layout_battery(bool charging) {
    /* Góc trên phải: [sạc] 76% */
    lv_obj_align(battery_label, LV_ALIGN_TOP_RIGHT, 0, 2);
    lv_obj_align_to(charge_label, battery_label, LV_ALIGN_OUT_LEFT_MID, -1, -1);
}

static void create_peripheral_screen(lv_obj_t *screen) {
#if IS_ENABLED(CONFIG_ZMK_WIDGET_PERIPHERAL_STATUS)
    zmk_widget_peripheral_status_init(&peripheral_status_widget, screen);
    lv_obj_align(zmk_widget_peripheral_status_obj(&peripheral_status_widget), LV_ALIGN_TOP_LEFT, 0,
                 0);
#endif

    create_battery_labels(screen);

    /* Tên vẽ bằng font pixel tự thiết kế (src/name_img.c, sinh bởi tools/gen_name.py). */
    lv_obj_t *name = lv_img_create(screen);
    lv_img_set_src(name, &name_img);
    lv_obj_align(name, LV_ALIGN_CENTER, 0, 0);

    caps_box = create_caps_box(screen, 128 - 34, 32 - 10);

    widget_battery_text_init();
    widget_caps_init();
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
