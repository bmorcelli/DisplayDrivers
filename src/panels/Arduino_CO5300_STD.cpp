// SPDX-FileCopyrightText: 2026 bmorcelli
//
// SPDX-License-Identifier: MIT
//
// See Arduino_CO5300_STD.h for why this exists.

// Library sources are compiled for every board that links DisplayDrivers, and
// most of them have no Arduino_GFX available: same guard as Arduino_NV3031B.
#include "../DisplayDrivers.h"

#if defined(USE_ARDUINO_GFX)

#include "Arduino_CO5300_STD.h"

Arduino_CO5300_STD::Arduino_CO5300_STD(
    Arduino_DataBus *bus, int8_t rst, uint8_t r, int16_t w, int16_t h, uint8_t col_offset1,
    uint8_t row_offset1, uint8_t col_offset2, uint8_t row_offset2
)
#if defined(CO5300_TFTWIDTH)
    : Arduino_CO5300(bus, rst, r, w, h, col_offset1, row_offset1, col_offset2, row_offset2) {}
#else
    : Arduino_CO5300(bus, rst, r, false, w, h, col_offset1, row_offset1, col_offset2, row_offset2) {}
#endif

void Arduino_CO5300_STD::setRotation(uint8_t r) {
    // Arduino_TFT::setRotation rather than the parent's override: Arduino_CO5300
    // writes its own (broken) table there. This one fills in _rotation,
    // _width/_height and the per-rotation window offsets; the MADCTL write
    // below is the only thing this class replaces.
    Arduino_TFT::setRotation(r);
    switch (_rotation) {
        // Family based at MADCTL=0.
        case 1: r = CO5300_STD_MADCTL_MX | CO5300_STD_MADCTL_MV | CO5300_STD_MADCTL_RGB; break;
        case 2: r = CO5300_STD_MADCTL_MX | CO5300_STD_MADCTL_MY | CO5300_STD_MADCTL_RGB; break;
        case 3: r = CO5300_STD_MADCTL_MV | CO5300_STD_MADCTL_MY | CO5300_STD_MADCTL_RGB; break;
        // Family based at MADCTL=MX: the same four steps seen in a mirror.
        case 4: r = CO5300_STD_MADCTL_MX | CO5300_STD_MADCTL_RGB; break;
        case 5: r = CO5300_STD_MADCTL_MV | CO5300_STD_MADCTL_RGB; break;
        case 6: r = CO5300_STD_MADCTL_MY | CO5300_STD_MADCTL_RGB; break;
        case 7:
            r = CO5300_STD_MADCTL_MX | CO5300_STD_MADCTL_MV | CO5300_STD_MADCTL_MY |
                CO5300_STD_MADCTL_RGB;
            break;
        default: // case 0
            r = CO5300_STD_MADCTL_RGB;
            break;
    }
    _bus->beginWrite();
    _bus->writeC8D8(CO5300_W_MADCTL, r);
    _bus->endWrite();
}

#endif // USE_ARDUINO_GFX
