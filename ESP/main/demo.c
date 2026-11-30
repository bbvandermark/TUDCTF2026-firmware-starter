#include "demo.h"

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "spi.h"

// note: this file is entirely made by LLMs, don't bother too much with the implementation here
// I just wanted something interesting to look at when you upload the baseline firmware :)
// It's probably better to write your own assembler for soft-CPU programs,
// then you could include the resulting binary files in the same was as the bitstream is included in the project.

// The FPGA CPU uses 16-bit instructions and maps its LEDs to address 0xffff.
// These encoders cover the instructions used by the three-LED sweep below.
#define DEMO_LO(reg, value)   (0x4000u | ((reg) << 8) | (value))
#define DEMO_HI(reg, value)   (0x5000u | ((reg) << 8) | (value))
#define DEMO_MOV(dst, src)    (0x9000u | ((dst) << 4) | (src))
#define DEMO_STORE(src, addr) (0x8800u | ((src) << 4) | (addr))
#define DEMO_SUB(dst, src)    (0x0100u | ((dst) << 4) | (src))
#define DEMO_AND(dst, src)    (0x0500u | ((dst) << 4) | (src))
#define DEMO_SHL(reg, bits)   (0x0800u | ((reg) << 4) | (bits))
#define DEMO_SHR(reg, bits)   (0x0900u | ((reg) << 4) | (bits))
#define DEMO_BZ(target)       (0xe000u | (target))
#define DEMO_BNZ(target)      (0xe800u | (target))
#define DEMO_JMP(target)      (0xd800u | (target))

enum {
    DEMO_LOOP = 14,
    DEMO_OUTER = 16,
    DEMO_INNER = 17,
    DEMO_RIGHT = 29,
    DEMO_TURN_LEFT = 34,
    DEMO_TURN_RIGHT = 37,
};

static const uint16_t led_demo[] = {
    DEMO_LO(1, 0xff),           // r1 = LED register address (0xffff)
    DEMO_HI(1, 0xff),
    DEMO_LO(2, 1),              // r2 = 1
    DEMO_LO(0, 7),              // r0 = three adjacent LEDs
    DEMO_LO(5, 0xff),           // r5 = inner delay count (0xffff)
    DEMO_HI(5, 0xff),
    DEMO_HI(9, 2),              // r9 = 0x0200, the last row LED; bit 10 is status
    DEMO_LO(11, 0),             // r11 = direction: 0 right, 1 left
    DEMO_LO(6, DEMO_LOOP),     // branch target registers
    DEMO_LO(7, DEMO_INNER),
    DEMO_LO(8, DEMO_OUTER),
    DEMO_LO(12, DEMO_RIGHT),
    DEMO_LO(13, DEMO_TURN_LEFT),
    DEMO_LO(14, DEMO_TURN_RIGHT),

    // DEMO_LOOP: show the bar, then wait before moving it.
    DEMO_STORE(0, 1),
    DEMO_LO(3, 8),
    // DEMO_OUTER:
    DEMO_MOV(4, 5),
    // DEMO_INNER:
    DEMO_SUB(4, 2),
    DEMO_BNZ(7),
    DEMO_SUB(3, 2),
    DEMO_BNZ(8),

    DEMO_MOV(10, 11),          // Check which way the bar is moving.
    DEMO_AND(10, 2),
    DEMO_BZ(12),               // Moving right.

    DEMO_MOV(10, 0),           // Moving left: reverse at the first LED.
    DEMO_AND(10, 2),
    DEMO_BNZ(14),
    DEMO_SHR(0, 1),
    DEMO_JMP(6),

    // DEMO_RIGHT:
    DEMO_MOV(10, 0),           // Reverse before shifting past the last LED.
    DEMO_AND(10, 9),
    DEMO_BNZ(13),
    DEMO_SHL(0, 1),
    DEMO_JMP(6),

    // DEMO_TURN_LEFT:
    DEMO_LO(11, 1),
    DEMO_SHR(0, 1),
    DEMO_JMP(6),

    // DEMO_TURN_RIGHT:
    DEMO_LO(11, 0),
    DEMO_SHL(0, 1),
    DEMO_JMP(6),
};

void run_led_demo(void) {
    for (size_t address = 0; address < sizeof(led_demo) / sizeof(led_demo[0]); address++) {
        ESP_ERROR_CHECK(write_ram((uint16_t)address, led_demo[address]));
    }
    ESP_ERROR_CHECK(write_register(REG_PC, 0));
    ESP_ERROR_CHECK(start());
}

