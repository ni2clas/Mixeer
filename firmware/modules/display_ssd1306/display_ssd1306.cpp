/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   128x64 OLED with SSD1306 (or SH1106) controller on I2C
 *
 * The common 0.96" (SSD1306) and 1.3" (SH1106) modules: VCC 3.3 V, GND,
 * SCL, SDA. The picture goes out page by page (8 transfers of 129 bytes),
 * which every I2C driver can do.
 */

#include <cerrno>
#include <cstdio>
#include <cstring>

#include "periph/i2c.h"

#include "display_ssd1306.hpp"
#include "mixeer/display.hpp"

#if __has_include("display_ssd1306_params.hpp")
#  include "display_ssd1306_params.hpp"
#else
namespace mixeer::display_ssd1306 {
inline constexpr Params kParams = { I2C_DEV(0), 0x3C, false, 0xCF, false };
}
#endif

namespace mixeer::display {

namespace {

using display_ssd1306::kParams;

/** Address in use: kParams.addr, or the other one the modules can be set to */
uint8_t addr = kParams.addr;

int command(const uint8_t *cmds, size_t len)
{
    uint8_t buf[32];
    buf[0] = 0x00;                  /* control byte: commands follow */
    memcpy(buf + 1, cmds, len);
    return i2c_write_bytes(kParams.dev, addr, buf, len + 1, 0);
}

/** Prints which addresses answer on the bus, to help find wiring faults */
void scan()
{
    printf("display: I2C_DEV(%u) scan:", unsigned(kParams.dev));
    unsigned found = 0;
    i2c_acquire(kParams.dev);
    for (uint16_t a = 0x08; a < 0x78; a++) {
        uint8_t b;
        if (i2c_read_byte(kParams.dev, a, &b, 0) == 0) {
            printf(" 0x%02x", a);
            found++;
        }
    }
    i2c_release(kParams.dev);
    puts(found ? "" : " nothing answers (check VCC, GND, and SDA/SCL not swapped)");
}

} // namespace

const char *name() { return kParams.sh1106 ? "sh1106" : "ssd1306"; }

int init()
{
    const uint8_t seq[] = {
        0xAE,                           /* display off */
        0xD5, 0x80,                     /* clock divider */
        0xA8, 0x3F,                     /* multiplex: 64 rows */
        0xD3, 0x00,                     /* display offset */
        0x40,                           /* start line 0 */
        0x8D, 0x14,                     /* charge pump on (SSD1306) */
        0x20, 0x02,                     /* page addressing */
        uint8_t(kParams.rotate ? 0xA0 : 0xA1),  /* segment remap */
        uint8_t(kParams.rotate ? 0xC0 : 0xC8),  /* COM scan direction */
        0xDA, 0x12,                     /* COM pins */
        0x81, kParams.contrast,
        0xD9, 0xF1,                     /* pre-charge */
        0xDB, 0x40,                     /* VCOMH */
        0x2E,                           /* no scrolling */
        0xA4,                           /* show RAM */
        0xA6,                           /* not inverted */
    };
    i2c_acquire(kParams.dev);
    int res = command(seq, sizeof(seq));
    if (res != 0) {
        /* 0x3C and 0x3D are the two addresses these modules come with */
        addr = kParams.addr ^ 0x01;
        res = command(seq, sizeof(seq));
        if (res == 0) {
            printf("display: found at 0x%02x instead of 0x%02x\n", addr,
                   kParams.addr);
        }
    }
    if (res == 0) {
        static uint8_t blank[kFrameBytes];
        i2c_release(kParams.dev);
        show(blank);                    /* clear RAM before switching on */
        i2c_acquire(kParams.dev);
        const uint8_t on = 0xAF;
        res = command(&on, 1);
    }
    i2c_release(kParams.dev);
    if (res != 0) {
        printf("display: no %s at 0x%02x or 0x%02x on I2C_DEV(%u) (%d)\n",
               name(), kParams.addr, kParams.addr ^ 0x01,
               unsigned(kParams.dev), res);
        scan();
        return -ENODEV;
    }
    return 0;
}

void show(const uint8_t *frame)
{
    static uint8_t page[1 + kWidth];
    /* the SH1106 has 132 columns, the 128 visible ones start at 2 */
    const uint8_t col = kParams.sh1106 ? 2 : 0;

    i2c_acquire(kParams.dev);
    for (unsigned p = 0; p < kHeight / 8; p++) {
        const uint8_t pos[] = { uint8_t(0xB0 | p), uint8_t(col & 0x0F),
                                uint8_t(0x10 | (col >> 4)) };
        if (command(pos, sizeof(pos)) != 0) {
            break;
        }
        page[0] = 0x40;                 /* control byte: data follows */
        memcpy(page + 1, frame + p * kWidth, kWidth);
        i2c_write_bytes(kParams.dev, addr, page, sizeof(page), 0);
    }
    i2c_release(kParams.dev);
}

} // namespace mixeer::display
