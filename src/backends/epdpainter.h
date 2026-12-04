// SPDX-FileCopyrightText: 2026 bmorcelli
//
// SPDX-License-Identifier: MIT

#ifndef LIB_HAL_EPDPAINTER_H
#define LIB_HAL_EPDPAINTER_H
#include <pins_arduino.h>

#if defined(USE_EPD_PAINTER)

// EPD_Painter_presets.h must be included first: it resolves EPD_PAINTER_PRESET
// from the EPD_PAINTER_PRESET_* macro (or from the AUTO probe table).
#include <EPD_Painter_presets.h>

#include <EPD_Painter_Adafruit.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <memory>

#include "swsprite.h"
#include "tft_defines.h"

// clang-format off
// ---------------------------------------------------------------------------
// Configuration macros (all optional — the defaults match a 4-level parallel
// panel driven through the preset selected in EPD_Painter_presets.h)
// ---------------------------------------------------------------------------

// Build the canvas in portrait (the panel presets are declared landscape) and
// let setRotation() pick the view, matching the rest of the HAL.
#ifndef EPD_PAINTER_PORTRAIT
    #define EPD_PAINTER_PORTRAIT 1
#endif

// Waveform quality: QUALITY_FAST, QUALITY_NORMAL or QUALITY_HIGH.
#ifndef EPD_PAINTER_QUALITY
    #define EPD_PAINTER_QUALITY QUALITY_HIGH
#endif

// Grey levels the canvas is indexed against: 4 (default) or 16.
#ifndef EPD_PAINTER_GREY_LEVELS
    #define EPD_PAINTER_GREY_LEVELS 4
#endif
#if EPD_PAINTER_GREY_LEVELS != 4 && EPD_PAINTER_GREY_LEVELS != 16
    #error "EPD_PAINTER_GREY_LEVELS must be 4 or 16"
#endif

// Bounding-box tolerance (px) used to merge dirty rects before each paint.
#ifndef EPD_PAINTER_DIRTY_TOLERANCE
    #define EPD_PAINTER_DIRTY_TOLERANCE 10
#endif

// fillScreen() also hard-clears the glass (1) or only fills the canvas (0).
// Set it to 0 when display() is called from another task (a background
// refresher): the clear drives the panel and must not race that task.
#ifndef EPD_PAINTER_CLEAR_ON_FILL
    #define EPD_PAINTER_CLEAR_ON_FILL 1
#endif
// clang-format on

// Raised by every write into the canvas; cleared by whoever flushes it to the
// glass (tft_display::takeDirty()). Every primitive ends in one of the
// overrides below, so this sees all of them, text and images included.
struct epdp_dirty {
    static inline std::atomic<bool> flag{true};
    static void mark() { flag.store(true, std::memory_order_relaxed); }
};

// EPD_PainterAdafruit with the canvas' write paths hooked for epdp_dirty.
class epdp_canvas : public EPD_PainterAdafruit {
public:
    using EPD_PainterAdafruit::EPD_PainterAdafruit;

    void drawPixel(int16_t x, int16_t y, uint16_t color) override {
        epdp_dirty::mark();
        EPD_PainterAdafruit::drawPixel(x, y, color);
    }
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) override {
        epdp_dirty::mark();
        EPD_PainterAdafruit::drawFastHLine(x, y, w, color);
    }
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) override {
        epdp_dirty::mark();
        EPD_PainterAdafruit::drawFastVLine(x, y, h, color);
    }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
        epdp_dirty::mark();
        EPD_PainterAdafruit::fillRect(x, y, w, h, color);
    }
    void fillScreen(uint16_t color) override {
        epdp_dirty::mark();
        EPD_PainterAdafruit::fillScreen(color);
    }
};

class tft_display {
public:
    explicit tft_display(int16_t _W = TFT_WIDTH, int16_t _H = TFT_HEIGHT);
    ~tft_display();
    friend class tft_sprite;
    friend class tft_logger;

    void begin(uint32_t speed = 0);
    void init(uint8_t tc = 0);
    void setRotation(uint8_t r);
    void drawPixel(int32_t x, int32_t y, uint32_t color);
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint32_t color);
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint32_t color);
    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
    void fillRectHGradient(int16_t x, int16_t y, int16_t w, int16_t h, uint32_t color1, uint32_t color2);
    void fillRectVGradient(int16_t x, int16_t y, int16_t w, int16_t h, uint32_t color1, uint32_t color2);
    void fillScreen(uint32_t color);
    void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color);
    void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color);
    void drawCircle(int32_t x0, int32_t y0, int32_t r, uint32_t color);
    void fillCircle(int32_t x0, int32_t y0, int32_t r, uint32_t color);
    void drawTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color);
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color);
    void drawEllipse(int16_t x0, int16_t y0, int32_t rx, int32_t ry, uint16_t color);
    void fillEllipse(int16_t x0, int16_t y0, int32_t rx, int32_t ry, uint16_t color);
    void drawArc(
        int32_t x, int32_t y, int32_t r, int32_t ir, uint32_t startAngle, uint32_t endAngle,
        uint32_t fg_color, uint32_t bg_color, bool smoothArc = true
    );
    void drawWideLine(
        float ax, float ay, float bx, float by, float wd, uint32_t fg_color, uint32_t bg_color = 0x00FFFFFF
    );
    void drawXBitmap(int16_t x, int16_t y, const uint8_t *bitmap, int16_t w, int16_t h, uint16_t color);
    void drawXBitmap(
        int16_t x, int16_t y, const uint8_t *bitmap, int16_t w, int16_t h, uint16_t color, uint16_t bg
    );
    void pushImage(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *data);
    void pushImage(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t *data);
    void pushImage(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t *data, bool bpp8, uint16_t *cmap);
    void
    pushImage(int32_t x, int32_t y, int32_t w, int32_t h, const uint8_t *data, bool bpp8, uint16_t *cmap);
    void invertDisplay(bool i);
    void sleep(bool value);
    void setSwapBytes(bool swap);
    bool getSwapBytes() const;
    uint16_t color565(uint8_t r, uint8_t g, uint8_t b) const;

    int16_t textWidth(const String &s, uint8_t font = 1) const;
    int16_t textWidth(const char *s, uint8_t font = 1) const;

    void setCursor(int16_t x, int16_t y);
    int16_t getCursorX() const;
    int16_t getCursorY() const;
    void setTextSize(uint8_t s);
    void setTextColor(uint16_t c);
    void setTextColor(uint16_t c, uint16_t b, bool bgfill = false);
    void setTextDatum(uint8_t d);
    uint8_t getTextDatum() const;
    void setTextFont(uint8_t f);
    void setTextWrap(bool wrapX, bool wrapY = false);
    int16_t drawString(const String &string, int32_t x, int32_t y, uint8_t font = 1);
    int16_t drawCentreString(const String &string, int32_t x, int32_t y, uint8_t font = 1);
    int16_t drawRightString(const String &string, int32_t x, int32_t y, uint8_t font = 1);

    size_t write(uint8_t c);
    size_t write(const uint8_t *buffer, size_t size);
    // C strings get their own overloads: a plain char buffer (a VLA in
    // particular) cannot bind to the template's const T& parameter.
    size_t print(const char *val) { return val ? (_gfx ? _gfx->print(val) : 0) : 0; }
    size_t println(const char *val) { return val ? (_gfx ? _gfx->println(val) : 0) : 0; }
    template <typename T> size_t print(const T &val) { return _gfx ? _gfx->print(val) : 0; }
    template <typename T> size_t println(const T &val) { return _gfx ? _gfx->println(val) : 0; }
    size_t println();

    size_t printf(const char *fmt, ...);

    int16_t width() const;
    int16_t height() const;
    SPIClass &getSPIinstance() const;
    void writecommand(uint8_t c);

    uint32_t getTextColor() const;
    uint32_t getTextBgColor() const;
    uint8_t getTextSize() const;
    uint8_t getRotation() const;
    int16_t fontHeight(int16_t font = 1) const;
    EPD_PainterAdafruit *native();

    // --- e-paper specific -------------------------------------------------
    // Flush the canvas to the panel. fullRefresh forces a hard clear of the
    // whole panel first; otherwise only the areas that changed are cleared.
    void display(bool fullRefresh = false);

    // True when the canvas changed since the last call (and clears the flag):
    // lets a background task flush only when there is something new to show.
    bool takeDirty() { return epdp_dirty::flag.exchange(false, std::memory_order_relaxed); }

    // Driving a parallel EPD is bit-banged and timing sensitive. Register the
    // handle of a task that must be suspended while the panel is being driven
    // (a pointer, so the guard follows the handle being cleared at runtime).
    void setPaintGuard(TaskHandle_t *handle);

    // Panel configuration, including the I2C bus the preset brought up — board
    // code needs it to reach the touch controller / PMIC sharing that bus.
    const EPD_Painter::Config &getConfig() const;
    EPD_Painter *driver();

private:
    template <typename Ptr> void pushImageFallback(int32_t x, int32_t y, int32_t w, int32_t h, Ptr data) {
        if (!_gfx || !data) return;
        for (int32_t row = 0; row < h; ++row) {
            for (int32_t col = 0; col < w; ++col) {
                uint16_t color = data[row * w + col];
                if (_swapBytes) color = static_cast<uint16_t>((color >> 8) | (color << 8));
                _gfx->drawPixel(x + col, y + row, mapColor(color));
            }
        }
    }

    void drawWideLineFallback(float ax, float ay, float bx, float by, float wd, uint32_t color);

    int16_t drawAlignedString(const String &s, int32_t x, int32_t y, uint8_t datum);

    void guardSuspend();
    void guardResume();

    static uint8_t rgb565ToLuma(uint16_t color);

    // RGB565 -> canvas level code (0 = paper white … LEVELS-1 = black).
    static uint8_t mapColor(uint16_t color);

    EPD_PainterAdafruit *_gfx = nullptr;
    TaskHandle_t *_paintGuard = nullptr;
    uint16_t _height = TFT_HEIGHT;
    uint16_t _width = TFT_WIDTH;
    bool _swapBytes = false;
    uint32_t _textColor = TFT_WHITE;
    uint32_t _textBgColor = TFT_BLACK;
    uint8_t _textSize = 1;
    uint8_t _textDatum = 0;
    uint8_t _textFont = 1;
    uint8_t _rotation = 0;
};

#endif
#endif // LIB_HAL_EPDPAINTER_H
