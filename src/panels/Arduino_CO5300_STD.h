// SPDX-FileCopyrightText: 2026 bmorcelli
//
// SPDX-License-Identifier: MIT
//
// CO5300 AMOLED (QSPI) with a rotation table that actually rotates.
//
// Arduino_GFX's Arduino_CO5300 rotates by writing MADCTL = 0x02 / 0x05 / 0x07
// for rotations 1 / 3 / 2, none of which are MIPI DCS bits this controller
// defines, and never sets MV. On a glass whose memory scan order is 90 degrees
// off the way the board is held -- the Waveshare ESP32-S3-Touch-AMOLED-2.16 is
// one: its own BSP boots with MADCTL 0xA0 (MY|MV) -- that leaves every rotation
// a no-op or a mirror image, so tft.setRotation() cannot bring the UI upright.
//
// This subclass keeps everything the parent does (init table, address window,
// brightness, sleep) and only replaces the MADCTL write with the standard
// MY/MX/MV table the other AMOLED drivers in Arduino_GFX use (Arduino_RM67162,
// Arduino_RM690B0): rotations 0-3 are the four 90 degree steps based at
// MADCTL=0, rotations 4-7 the same four based at MADCTL=MX -- the mirrored
// family, which is what ROT_OFFSET selects in the Launcher (see
// include/pre_compiler.h).
//
// Selected as TFT_DISPLAY_DRIVER_N=53.

#ifndef _DD_ARDUINO_CO5300_STD_H_
#define _DD_ARDUINO_CO5300_STD_H_

#include <Arduino_GFX_Library.h>

#define CO5300_STD_MADCTL_MY 0x80
#define CO5300_STD_MADCTL_MX 0x40
#define CO5300_STD_MADCTL_MV 0x20
#define CO5300_STD_MADCTL_RGB 0x00
#define CO5300_STD_MADCTL_BGR 0x08

class Arduino_CO5300_STD : public Arduino_CO5300 {
   public:
    Arduino_CO5300_STD(
        Arduino_DataBus *bus, int8_t rst = GFX_NOT_DEFINED, uint8_t r = 0,
#if defined(CO5300_TFTWIDTH)
        int16_t w = CO5300_TFTWIDTH, int16_t h = CO5300_TFTHEIGHT,
#else
        int16_t w = CO5300_MAXWIDTH, int16_t h = CO5300_MAXHEIGHT,
#endif
        uint8_t col_offset1 = 0,
        uint8_t row_offset1 = 0, uint8_t col_offset2 = 0, uint8_t row_offset2 = 0
    );

    void setRotation(uint8_t r) override;
};

#endif // _DD_ARDUINO_CO5300_STD_H_
