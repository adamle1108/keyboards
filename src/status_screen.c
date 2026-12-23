/*
 * Màn hình OLED 128x32 cho Corne.
 *
 * - Nửa trái (central): hoạt hình bàn tay giơ ngón giữa (khung hình trong
 *   src/finger_img.c, sinh bởi tools/gen_finger.py). Cột trạng thái bên trái:
 *     dòng 1: đang gõ qua đâu (biểu tượng USB, hoặc trạng thái BT: dấu tích = đã nối,
 *             dấu x = mất nối, bánh răng = chờ ghép đôi), biểu tượng sạc, % pin bằng số
 *     dòng 2: ô CAPS sáng khi Caps Lock bật, "B1".."B5" = profile Bluetooth đang chọn
 *     dòng 3: tên layer
 *   Khi giữ layer có phím &bt BT_SEL, bấm phím Bluetooth, hoặc kết nối thay đổi, bảng
 *   Bluetooth tạm thay bàn tay: 5 ô profile, thao tác vừa làm và trạng thái kết nối.
 *   Khi bàn phím rảnh, hoạt hình dừng ở khung giơ thẳng để đỡ tốn pin.
 * - Nửa phải (peripheral): kết nối với nửa trái, % pin bằng số, tên "Duc Le" vẽ bằng
 *   font pixel (src/name_img.c, sinh bởi tools/gen_name.py) và ô CAPS.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>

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
#include <dt-bindings/zmk/bt.h>
#include <zmk/behavior.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/hid_indicators.h>
#include <zmk/matrix.h>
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

#define SIDE_COLUMN_W 52 /* phần màn bên trái bàn tay */

static void layout_battery(bool charging) {
    /* Dòng 1: [kết nối] [sạc] 87% */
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

/* --- Bluetooth: profile đang chọn, trạng thái và thao tác vừa bấm --- */

#define BT_SLOTS MIN(ZMK_BLE_PROFILE_COUNT, 5)
#define BT_PANEL_W (128 - SIDE_COLUMN_W)
#define BT_SLOT_PITCH 15
#define BT_POPUP_MS 2500 /* bảng còn hiện bao lâu sau thao tác hoặc sau khi kết nối đổi */

struct bt_action {
    uint8_t seq; /* tăng mỗi lần bấm, để bấm lại đúng profile đang chọn vẫn có phản hồi */
    uint8_t cmd; /* BT_*_CMD */
    uint8_t profile;
};

struct bt_state {
    struct bt_action action;
    uint8_t profile;
    uint8_t bonded;    /* bitmask: profile đã ghép đôi */
    uint8_t connected; /* bitmask: profile đang kết nối */
    bool usb;          /* đang gõ qua USB */
    bool layer_has_bt; /* layer đang giữ có phím chọn profile */
};

static struct bt_action bt_last_action;

static lv_obj_t *output_label;
static lv_obj_t *profile_label;
static lv_obj_t *bt_panel;
static lv_obj_t *bt_slot[BT_SLOTS];
static lv_obj_t *bt_slot_bar[BT_SLOTS];
static lv_obj_t *bt_action_label;
static lv_obj_t *bt_status_label;
static lv_timer_t *bt_popup_timer;
static struct bt_state bt_shown;
static bool bt_popup;

static bool is_bt_binding(const struct zmk_behavior_binding *binding) {
    return binding != NULL && binding->behavior_dev != NULL &&
           strcmp(binding->behavior_dev, DEVICE_DT_NAME(DT_NODELABEL(bt))) == 0;
}

static bool is_transparent(const struct zmk_behavior_binding *binding) {
    return binding != NULL && binding->behavior_dev != NULL &&
           strcmp(binding->behavior_dev, DEVICE_DT_NAME(DT_NODELABEL(trans))) == 0;
}

static bool top_layer_has_bt_select(void) {
    zmk_keymap_layer_id_t layer = zmk_keymap_layer_index_to_id(zmk_keymap_highest_layer_active());
    for (int i = 0; i < ZMK_KEYMAP_LEN; i++) {
        const struct zmk_behavior_binding *binding = zmk_keymap_get_layer_binding_at_idx(layer, i);
        if (is_bt_binding(binding) && binding->param1 == BT_SEL_CMD) {
            return true;
        }
    }
    return false;
}

static void bt_panel_render(void) {
    const struct bt_state *s = &bt_shown;

    if (!bt_popup && !s->layer_has_bt) {
        lv_obj_add_flag(bt_panel, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(finger_obj, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    for (int i = 0; i < BT_SLOTS; i++) {
        bool active = i == s->profile;
        /* Ô sáng = đang chọn. Vạch dưới: dài = đang nối, chấm = đã ghép, trống = chưa ghép. */
        lv_obj_set_style_bg_opa(bt_slot[i], active ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_text_color(bt_slot[i], active ? lv_color_white() : lv_color_black(),
                                    LV_PART_MAIN);
        lv_coord_t bar_w = (s->connected & BIT(i)) ? 12 : (s->bonded & BIT(i)) ? 2 : 0;
        lv_obj_set_style_bg_opa(bt_slot_bar[i], bar_w > 0 ? LV_OPA_COVER : LV_OPA_TRANSP,
                                LV_PART_MAIN);
        lv_obj_set_size(bt_slot_bar[i], bar_w, 2);
        lv_obj_set_pos(bt_slot_bar[i], 1 + i * BT_SLOT_PITCH + (12 - bar_w) / 2, 11);
    }

    /* Font unscii_8 chỉ có ASCII nên chữ không dấu; tối đa 9 ký tự. */
    char text[12];
    int target = s->action.profile + 1;
    if (!bt_popup || s->action.seq == 0) {
        snprintf(text, sizeof(text), "Kenh BT%d", s->profile + 1);
    } else {
        switch (s->action.cmd) {
        case BT_SEL_CMD:
            snprintf(text, sizeof(text), "Chon BT%d", target);
            break;
        case BT_CLR_CMD:
            snprintf(text, sizeof(text), "Xoa BT%d", target);
            break;
        case BT_CLR_ALL_CMD:
            snprintf(text, sizeof(text), "Xoa het");
            break;
        case BT_DISC_CMD:
            snprintf(text, sizeof(text), "Ngat BT%d", target);
            break;
        default:
            snprintf(text, sizeof(text), "Doi BT%d", s->profile + 1);
            break;
        }
    }
    lv_label_set_text(bt_action_label, text);

    lv_label_set_text(bt_status_label, (s->connected & BIT(s->profile)) ? "Da noi"
                                       : (s->bonded & BIT(s->profile))  ? "Mat noi"
                                                                        : "Cho ghep");

    lv_obj_add_flag(finger_obj, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(bt_panel, LV_OBJ_FLAG_HIDDEN);
}

static void bt_popup_timeout_cb(lv_timer_t *timer) {
    lv_timer_pause(timer);
    bt_popup = false;
    bt_shown.action.seq = 0; /* lần hiện sau do kết nối đổi thì không nhắc lại thao tác cũ */
    bt_panel_render();
}

static void bt_update_cb(struct bt_state state) {
    static uint8_t handled_seq;
    static bool initialized;

    if (bt_panel == NULL) {
        return;
    }

    bool new_action = state.action.seq != handled_seq;
    bool link_changed = state.profile != bt_shown.profile ||
                        ((state.bonded ^ bt_shown.bonded) & BIT(state.profile)) ||
                        ((state.connected ^ bt_shown.connected) & BIT(state.profile));
    uint8_t shown_seq = bt_shown.action.seq;

    bt_shown = state;
    if (new_action) {
        handled_seq = state.action.seq;
    } else {
        bt_shown.action.seq = shown_seq;
    }
    if (initialized && (new_action || link_changed)) {
        bt_popup = true;
        lv_timer_reset(bt_popup_timer);
        lv_timer_resume(bt_popup_timer);
    }
    initialized = true;

    lv_label_set_text(output_label, state.usb                                    ? LV_SYMBOL_USB
                                    : (state.connected & BIT(state.profile)) ? LV_SYMBOL_OK
                                    : (state.bonded & BIT(state.profile))    ? LV_SYMBOL_CLOSE
                                                                             : LV_SYMBOL_SETTINGS);
    lv_label_set_text_fmt(profile_label, "B%d", state.profile + 1);

    bt_panel_render();
}

static struct bt_state bt_get_state(const zmk_event_t *eh) {
    struct bt_state state = {
        .action = bt_last_action,
        .profile = zmk_ble_active_profile_index(),
        .usb = zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB,
        .layer_has_bt = top_layer_has_bt_select(),
    };
    for (int i = 0; i < BT_SLOTS; i++) {
        if (!zmk_ble_profile_is_open(i)) {
            state.bonded |= BIT(i);
        }
        if (zmk_ble_profile_is_connected(i)) {
            state.connected |= BIT(i);
        }
    }
    return state;
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_bt, struct bt_state, bt_update_cb, bt_get_state)
ZMK_SUBSCRIPTION(widget_bt, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(widget_bt, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(widget_bt, zmk_layer_state_changed);

/*
 * ZMK không phát sự kiện khi chọn lại đúng profile đang dùng hoặc xóa profile trống, nên tự
 * tra phím vừa bấm trong keymap để màn hình luôn phản hồi.
 */
static int bt_key_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev == NULL || !ev->state || ev->position >= ZMK_KEYMAP_LEN) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    for (int index = zmk_keymap_highest_layer_active(); index >= 0; index--) {
        zmk_keymap_layer_id_t layer = zmk_keymap_layer_index_to_id(index);
        if (layer == ZMK_KEYMAP_LAYER_ID_INVAL || !zmk_keymap_layer_active(layer)) {
            continue;
        }
        const struct zmk_behavior_binding *binding =
            zmk_keymap_get_layer_binding_at_idx(layer, ev->position);
        if (is_transparent(binding)) {
            continue;
        }
        if (is_bt_binding(binding)) {
            bool has_target = binding->param1 == BT_SEL_CMD || binding->param1 == BT_DISC_CMD;
            uint8_t seq = bt_last_action.seq + 1;
            bt_last_action = (struct bt_action){
                .seq = seq == 0 ? 1 : seq, /* 0 = chưa có thao tác */
                .cmd = binding->param1,
                .profile = has_target ? binding->param2 : zmk_ble_active_profile_index(),
            };
            widget_bt_cb(eh);
        }
        break;
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(bt_key, bt_key_listener);
ZMK_SUBSCRIPTION(bt_key, zmk_position_state_changed);

static lv_obj_t *create_bt_text(lv_obj_t *parent, lv_coord_t y) {
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, &lv_font_unscii_8, LV_PART_MAIN);
    lv_label_set_text(label, "");
    lv_obj_set_pos(label, 5, y);
    return label;
}

static void create_bt_panel(lv_obj_t *screen) {
    bt_panel = lv_obj_create(screen);
    lv_obj_remove_style_all(bt_panel);
    lv_obj_set_size(bt_panel, BT_PANEL_W, 32);
    lv_obj_set_pos(bt_panel, SIDE_COLUMN_W, 0);
    lv_obj_add_flag(bt_panel, LV_OBJ_FLAG_HIDDEN);

    for (int i = 0; i < BT_SLOTS; i++) {
        bt_slot[i] = lv_label_create(bt_panel);
        lv_obj_set_style_text_font(bt_slot[i], &lv_font_unscii_8, LV_PART_MAIN);
        lv_obj_set_style_text_align(bt_slot[i], LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_style_bg_color(bt_slot[i], lv_color_black(), LV_PART_MAIN);
        lv_obj_set_style_pad_top(bt_slot[i], 1, LV_PART_MAIN);
        lv_obj_set_size(bt_slot[i], 12, 10);
        lv_label_set_text_fmt(bt_slot[i], "%d", i + 1);
        lv_obj_set_pos(bt_slot[i], 1 + i * BT_SLOT_PITCH, 0);

        bt_slot_bar[i] = lv_obj_create(bt_panel);
        lv_obj_remove_style_all(bt_slot_bar[i]);
        lv_obj_set_style_bg_color(bt_slot_bar[i], lv_color_black(), LV_PART_MAIN);
    }

    bt_action_label = create_bt_text(bt_panel, 13);
    bt_status_label = create_bt_text(bt_panel, 22);

    bt_popup_timer = lv_timer_create(bt_popup_timeout_cb, BT_POPUP_MS, NULL);
    lv_timer_pause(bt_popup_timer);
}

static void create_central_screen(lv_obj_t *screen) {
    /* Bàn tay sát mép phải (đầu ngón tay hướng về phía đầu cắm cáp). */
    finger_obj = lv_img_create(screen);
    lv_img_set_src(finger_obj, &finger_fist);
    lv_obj_align(finger_obj, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_timer_create(finger_tick_cb, finger_steps[0].ms, NULL);

    output_label = lv_label_create(screen);
    lv_obj_set_style_text_font(output_label, lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_label_set_text(output_label, "");
    lv_obj_set_pos(output_label, 0, 0);

    profile_label = lv_label_create(screen);
    lv_obj_set_style_text_font(profile_label, &lv_font_unscii_8, LV_PART_MAIN);
    lv_label_set_text(profile_label, "");
    lv_obj_set_pos(profile_label, 36, 13);

    create_bt_panel(screen);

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
    widget_bt_init();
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
    /* Dòng cuối cao hơn mép màn 1px, không tắt cuộn thì LVGL vẽ thanh cuộn ở mép phải. */
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

#if IS_CENTRAL_HALF
    create_central_screen(screen);
#else
    create_peripheral_screen(screen);
#endif

    return screen;
}
