/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Settings of the SSD1306 display module
 *
 * A target overrides the defaults with display_ssd1306_params.hpp in its
 * directory, defining `constexpr display_ssd1306::Params kParams`.
 */

#pragma once

#include <cstdint>

#include "periph/i2c.h"

namespace mixeer::display_ssd1306 {

struct Params {
    i2c_t dev;          /**< I2C bus, pins from the board's periph_conf.h */
    uint8_t addr;       /**< 7 bit address: 0x3C, or 0x3D with SA0 high */
    bool rotate;        /**< turn the picture by 180 degrees */
    uint8_t contrast;   /**< 0..255 */
    bool sh1106;        /**< SH1106 controller (1.3" modules): 132 columns */
};

} // namespace mixeer::display_ssd1306
