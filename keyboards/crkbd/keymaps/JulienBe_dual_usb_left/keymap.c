// Copyright 2026
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

enum layers {
    L_BASE,
    L_1,
    L_2,
};

enum custom_keycodes {
    LOCAL_LAYER_1 = SAFE_RANGE,
    LOCAL_LAYER_2,
};

#define HRM_A LGUI_T(KC_A)
#define HRM_S LALT_T(KC_S)
#define HRM_D LSFT_T(KC_D)
#define HRM_F LCTL_T(KC_F)
#define HRM_J RCTL_T(KC_J)
#define HRM_K RSFT_T(KC_K)
#define HRM_L LALT_T(KC_L)
#define HRM_SCLN RGUI_T(KC_SCLN)

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [L_BASE] = LAYOUT_split_3x6_3(
        KC_TAB,  KC_Q, KC_W, KC_E,    KC_R, KC_T,       KC_Y,   KC_U, KC_I,    KC_O,   KC_P,   KC_BSPC,
        KC_EXLM, HRM_A, HRM_S, HRM_D,  HRM_F, KC_G,      KC_H,   HRM_J, HRM_K,  HRM_L,  HRM_SCLN, KC_QUOT,
        KC_GRV,  KC_Z, KC_X, KC_C,     KC_V, KC_B,       KC_N,   KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_ESC,
                         LOCAL_LAYER_2, LOCAL_LAYER_1, KC_SPC,       KC_ENT, LOCAL_LAYER_1, LOCAL_LAYER_2
    ),

    [L_1] = LAYOUT_split_3x6_3(
        QK_LEAD, KC_1,    KC_2,    KC_3,    KC_4,    KC_5,       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        KC_PSCR, KC_LPRN, KC_RPRN, KC_LCBR, KC_RCBR, KC_AMPR,    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        KC_MINS, KC_EQL,  KC_LBRC, KC_RBRC, KC_BSLS, KC_ASTR,    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                  LOCAL_LAYER_2, LOCAL_LAYER_1, KC_SPC,       XXXXXXX, XXXXXXX, XXXXXXX
    ),

    [L_2] = LAYOUT_split_3x6_3(
        UC(0x00E0), UC(0x00E7), UC(0x00E9), UC(0x00E8), UC(0x00F9), UC(0x0153),    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        MS_WHLL, MS_WHLU, MS_UP,   MS_WHLD, MS_WHLR, MS_BTN1,    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        MS_BTN3, MS_LEFT, MS_DOWN, MS_RGHT, MS_BTN2, KC_ESC,     XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                    LOCAL_LAYER_2, LOCAL_LAYER_1, KC_SPC,       XXXXXXX, XXXXXXX, XXXXXXX
    ),
};

static uint8_t  persistent_layer = L_BASE;
static uint8_t  selector_layer;
static bool     selector_held;
static bool     selector_used;
static char     last_action[6] = "--";
static bool     oled_dirty     = true;
static uint8_t  telemetry_flags;
static uint8_t  telemetry_value;
static uint32_t telemetry_received_at;

enum telemetry_flags {
    TELEMETRY_CPU_VALID  = 1 << 0,
    TELEMETRY_TEMP_VALID = 1 << 1,
    TELEMETRY_RAM_VALID  = 1 << 2,
    TELEMETRY_ALL_VALID  = TELEMETRY_CPU_VALID | TELEMETRY_TEMP_VALID | TELEMETRY_RAM_VALID,
};

#define TELEMETRY_PACKET_SIZE 32

#ifdef OLED_ENABLE
#    define TELEMETRY_GRAPH_TOP 32
#    define TELEMETRY_GRAPH_WIDTH OLED_DISPLAY_HEIGHT
#    define TELEMETRY_HISTORY_SIZE (OLED_DISPLAY_WIDTH - TELEMETRY_GRAPH_TOP)

static uint8_t telemetry_history[TELEMETRY_HISTORY_SIZE];
static uint8_t telemetry_history_count;

static void record_telemetry_sample(uint8_t value) {
    uint8_t last = telemetry_history_count;
    if (last >= TELEMETRY_HISTORY_SIZE) {
        last = TELEMETRY_HISTORY_SIZE - 1;
    }
    for (uint8_t i = last; i > 0; --i) {
        telemetry_history[i] = telemetry_history[i - 1];
    }
    telemetry_history[0] = value;
    if (telemetry_history_count < TELEMETRY_HISTORY_SIZE) {
        ++telemetry_history_count;
    }
}
#endif

static void set_last_action(const char *label) {
    uint8_t i = 0;
    for (; i < 5 && label[i] != '\0'; ++i) {
        last_action[i] = label[i];
    }
    last_action[i] = '\0';
    oled_dirty     = true;
}

static void record_last_action(uint16_t keycode) {
    if (keycode >= KC_A && keycode <= KC_Z) {
        char label[] = {(char)('A' + keycode - KC_A), '\0'};
        set_last_action(label);
        return;
    }
    if (keycode >= KC_1 && keycode <= KC_9) {
        char label[] = {(char)('1' + keycode - KC_1), '\0'};
        set_last_action(label);
        return;
    }
    switch (keycode) {
        case KC_0: set_last_action("0"); break;
        case KC_TAB: set_last_action("TAB"); break;
        case KC_BSPC: set_last_action("BSPC"); break;
        case KC_ENT: set_last_action("ENTER"); break;
        case KC_ESC: set_last_action("ESC"); break;
        case KC_SPC: set_last_action("SPACE"); break;
        case KC_EXLM: set_last_action("!"); break;
        case QK_LEAD: set_last_action("CMD"); break;
        case HRM_A: set_last_action("A/GUI"); break;
        case HRM_S: set_last_action("S/ALT"); break;
        case HRM_D: set_last_action("D/SFT"); break;
        case HRM_F: set_last_action("F/CTL"); break;
        case HRM_J: set_last_action("J/CTL"); break;
        case HRM_K: set_last_action("K/SFT"); break;
        case HRM_L: set_last_action("L/ALT"); break;
        case HRM_SCLN: set_last_action(";/GUI"); break;
        case KC_DEL: set_last_action("DEL"); break;
        case KC_GRV: set_last_action("`"); break;
        case KC_PSCR: set_last_action("PSCR"); break;
        case KC_LPRN: set_last_action("("); break;
        case KC_RPRN: set_last_action(")"); break;
        case KC_LCBR: set_last_action("{"); break;
        case KC_RCBR: set_last_action("}"); break;
        case KC_AMPR: set_last_action("&"); break;
        case KC_MINS: set_last_action("-"); break;
        case KC_EQL: set_last_action("="); break;
        case KC_LBRC: set_last_action("["); break;
        case KC_RBRC: set_last_action("]"); break;
        case KC_ASTR: set_last_action("*"); break;
        case KC_BSLS: set_last_action("\\"); break;
        case KC_SLSH: set_last_action("/"); break;
        case MS_WHLL: set_last_action("WH-L"); break;
        case MS_WHLU: set_last_action("WH-UP"); break;
        case MS_UP: set_last_action("UP"); break;
        case MS_WHLD: set_last_action("WH-DN"); break;
        case MS_WHLR: set_last_action("WH-R"); break;
        case MS_BTN1: set_last_action("BTN1"); break;
        case MS_BTN2: set_last_action("BTN2"); break;
        case MS_BTN3: set_last_action("BTN3"); break;
        case MS_LEFT: set_last_action("LEFT"); break;
        case MS_DOWN: set_last_action("DOWN"); break;
        case MS_RGHT: set_last_action("RIGHT"); break;
        case UC(0x00E0): set_last_action("A-AC"); break;
        case UC(0x00E7): set_last_action("C-AC"); break;
        case UC(0x00E8): set_last_action("E-GRV"); break;
        case UC(0x00E9): set_last_action("E-AC"); break;
        case UC(0x00F9): set_last_action("U-GRV"); break;
        case UC(0x0153): set_last_action("OE"); break;
        default: set_last_action("KEY"); break;
    }
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (keycode != LOCAL_LAYER_1 && keycode != LOCAL_LAYER_2) {
        if (record->event.pressed) {
            if (selector_held) {
                selector_used = true;
            }
            record_last_action(keycode);
        }
        return true;
    }

    if (record->event.pressed) {
        selector_layer = keycode == LOCAL_LAYER_1 ? L_1 : L_2;
        selector_held  = true;
        selector_used  = false;
        layer_move(selector_layer);
    } else {
        selector_held = false;
        if (selector_used) {
            layer_move(persistent_layer);
        } else {
            persistent_layer = persistent_layer == selector_layer ? L_BASE : selector_layer;
            layer_move(persistent_layer);
            set_last_action(persistent_layer == L_BASE ? "BASE" : persistent_layer == L_1 ? "1" : "2");
        }
    }

    return false;
}

bool leader_add_user(uint16_t keycode) {
    (void)keycode;
    return true;
}

void leader_end_user(void) {
    if (leader_sequence_one_key(KC_D)) {
        SEND_STRING("../");
        set_last_action("../");
    } else if (leader_sequence_one_key(KC_T)) {
        SEND_STRING("~/");
        set_last_action("~/");
    } else if (leader_sequence_one_key(KC_A)) {
        SEND_STRING(" && ");
        set_last_action("&&");
    } else if (leader_sequence_one_key(KC_B)) {
        SEND_STRING(" || ");
        set_last_action("||");
    } else if (leader_sequence_one_key(KC_C)) {
        SEND_STRING("```");
        set_last_action("FENCE");
    } else if (leader_sequence_one_key(KC_E)) {
        tap_code16(S(KC_ENT));
        set_last_action("S-ENT");
    } else {
        set_last_action("CANCEL");
    }
}

void raw_hid_receive(uint8_t *data, uint8_t length) {
    if (length != TELEMETRY_PACKET_SIZE || data[0] != 1 || (data[1] & ~TELEMETRY_ALL_VALID) != 0) {
        return;
    }
    if (((data[1] & TELEMETRY_CPU_VALID) && data[2] > 100) ||
        ((data[1] & TELEMETRY_RAM_VALID) && data[4] > 100)) {
        return;
    }

    int8_t temperature = (int8_t)data[3];
    if ((data[1] & TELEMETRY_TEMP_VALID) && (temperature < -40 || temperature > 125)) {
        return;
    }
    for (uint8_t i = 5; i < TELEMETRY_PACKET_SIZE; ++i) {
        if (data[i] != 0) {
            return;
        }
    }

    telemetry_flags = data[1];
    if (telemetry_flags & TELEMETRY_CPU_VALID) {
        telemetry_value = data[2];
#ifdef OLED_ENABLE
        record_telemetry_sample(telemetry_value);
#endif
    }
    telemetry_received_at = timer_read32();
    oled_dirty            = true;
}

#ifdef OLED_ENABLE
static void format_percent(char output[5], bool valid, uint8_t value) {
    if (!valid) {
        output[0] = '-';
        output[1] = '-';
        output[2] = '\0';
        return;
    }

    uint8_t i = 0;
    if (value == 100) {
        output[i++] = '1';
        output[i++] = '0';
        output[i++] = '0';
    } else {
        if (value >= 10) {
            output[i++] = (char)('0' + value / 10);
        }
        output[i++] = (char)('0' + value % 10);
    }
    output[i++] = '%';
    output[i]   = '\0';
}

static void draw_telemetry_history(void) {
    for (uint8_t age = 0; age < telemetry_history_count; ++age) {
        uint8_t width = ((uint16_t)telemetry_history[age] * TELEMETRY_GRAPH_WIDTH + 99) / 100;
        for (uint8_t x = 0; x < width; ++x) {
            oled_write_pixel(x, TELEMETRY_GRAPH_TOP + age, true);
        }
    }
}

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    (void)rotation;
    return OLED_ROTATION_270;
}

bool oled_task_user(void) {
    static uint8_t last_layer = 0xFF;
    uint8_t        layer      = get_highest_layer(layer_state);

    if (telemetry_flags != 0 && timer_elapsed32(telemetry_received_at) >= 3000) {
        telemetry_flags = 0;
        oled_dirty      = true;
    }
    if (!oled_dirty && layer == last_layer) {
        return false;
    }

    char value_text[5];
    format_percent(value_text, telemetry_flags & TELEMETRY_CPU_VALID, telemetry_value);

    oled_clear();
    oled_set_cursor(0, 0);
    switch (layer) {
        case L_1: oled_write_P(PSTR("1"), false); break;
        case L_2: oled_write_P(PSTR("2"), false); break;
        default: oled_write_P(PSTR("BASE"), false); break;
    }

    oled_set_cursor(0, 1);
    oled_write(last_action, false);

    oled_set_cursor(0, 2);
    oled_write_P(PSTR("CPU"), false);
    oled_set_cursor(0, 3);
    oled_write(value_text, false);
    draw_telemetry_history();

    last_layer = layer;
    oled_dirty = false;
    return false;
}
#endif
