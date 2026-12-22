MOUSEKEY_ENABLE = yes
UNICODE_ENABLE = yes
OLED_ENABLE = yes
RAW_ENABLE = yes
LEADER_ENABLE = yes
RGB_MATRIX_ENABLE = no

# QMK 0.28.0's send-string source relies on an indirect AVR register include.
OPT_DEFS += -include avr/io.h
# AVR-GCC 16 diagnoses an unused status accumulator inside QMK's LUFA backend.
OPT_DEFS += -Wno-error=unused-but-set-variable
