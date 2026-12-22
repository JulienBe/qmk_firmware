#pragma once

// Both halves are USB masters. This build must identify its local matrix as
// the left side of LAYOUT_split_3x6_3.
#define MASTER_LEFT

#undef PRODUCT
#define PRODUCT "Corne Dual USB Left"
#define SERIAL_NUMBER "corne-dual-usb-left"

// Avoid a noticeable stream of serial retries while the split link is absent.
#define SPLIT_MAX_CONNECTION_ERRORS 1
#define SPLIT_CONNECTION_CHECK_TIMEOUT 10000

// Keep QMK's default interrupt behavior with a shorter cross-half pre-hold.
#define TAPPING_TERM 120
#define LEADER_TIMEOUT 600

#define UNICODE_SELECTED_MODES UNICODE_MODE_LINUX
#define UNICODE_CYCLE_PERSIST false

#ifdef RGBLIGHT_ENABLE
#    define RGBLIGHT_EFFECT_BREATHING
#    define RGBLIGHT_EFFECT_RAINBOW_MOOD
#    define RGBLIGHT_EFFECT_RAINBOW_SWIRL
#    define RGBLIGHT_EFFECT_SNAKE
#    define RGBLIGHT_EFFECT_KNIGHT
#    define RGBLIGHT_EFFECT_CHRISTMAS
#    define RGBLIGHT_EFFECT_STATIC_GRADIENT
#    define RGBLIGHT_EFFECT_RGB_TEST
#    define RGBLIGHT_EFFECT_ALTERNATING
#    define RGBLIGHT_EFFECT_TWINKLE
#    define RGBLIGHT_LIMIT_VAL 120
#    define RGBLIGHT_HUE_STEP 10
#    define RGBLIGHT_SAT_STEP 17
#    define RGBLIGHT_VAL_STEP 17
#endif
