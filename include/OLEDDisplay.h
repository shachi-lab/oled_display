/**
 * The MIT License (MIT)
 *
 * Copyright (c) 2018 by ThingPulse, Daniel Eichhorn
 * Copyright (c) 2018 by Fabrice Weinberg
 * Copyright (c) 2019 by Helmut Tschemernjak - www.radioshuttle.de
 * Copyright (c) 2026 by Shachi-lab
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * ThingPulse invests considerable time and money to develop these open source libraries.
 * Please support us by buying our products (and not the clones) from
 * https://thingpulse.com
 *
 * Modifications for ESP-IDF by Shachi-lab - https://shachi-lab.com
 * - Ported from Arduino framework
 * - Refactored for ESP-IDF component structure
 */

#ifndef _OLEDDISPLAY_H_
#define _OLEDDISPLAY_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum  {
  BLACK = 0,
  WHITE = 1,
  INVERSE = 2
} OLEDDISPLAY_COLOR_t;

typedef enum {
  TEXT_ALIGN_LEFT = 0,
  TEXT_ALIGN_RIGHT = 1,
  TEXT_ALIGN_CENTER = 2,
  TEXT_ALIGN_CENTER_BOTH = 3
} OLEDDISPLAY_TEXT_ALIGNMENT_t;

typedef enum {
  GEOMETRY_128_64   = 0,
  GEOMETRY_128_32   = 1,
  GEOMETRY_64_48    = 2,
  GEOMETRY_64_32    = 3,
  GEOMETRY_RAWMODE  = 4
} OLEDDISPLAY_GEOMETRY_t;

typedef void * oled_handle_t;

typedef char (*FontTableLookupFunction)(const uint8_t ch);

#ifndef ARDUINO
#define PROGMEM
#endif

#include "OLEDDisplayFonts.h"
#include "OLEDDisplayConfig.h"

// Use this to resume after a deep sleep without resetting the display (what init() would do).
// Returns true if connection to the display was established and the buffer allocated, false otherwise.
bool OLEDDisplay_allocateBuffer(void);

// Allocates the buffer and initializes the driver & display. Resets the display!
// Returns false if buffer allocation failed, true otherwise.
bool OLEDDisplay_init(void);

// Free the memory used by the display
void OLEDDisplay_end(void);

// Cycle through the initialization
void OLEDDisplay_resetDisplay(void);

/* Drawing functions */
// Sets the color of all pixel operations
void OLEDDisplay_setColor(OLEDDISPLAY_COLOR_t color);

// Returns the current color.
OLEDDISPLAY_COLOR_t OLEDDisplay_getColor(void);

// Draw a pixel at given position
void OLEDDisplay_setPixel(int16_t x, int16_t y);

// Draw a pixel at given position and color
void OLEDDisplay_setPixelColor(int16_t x, int16_t y, OLEDDISPLAY_COLOR_t color);

// Clear a pixel at given position FIXME: INVERSE is untested with this function
void OLEDDisplay_clearPixel(int16_t x, int16_t y);

// Draw a line from position 0 to position 1
void OLEDDisplay_drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1);

// Draw the border of a rectangle at the given location
void OLEDDisplay_drawRect(int16_t x, int16_t y, int16_t width, int16_t height);

// Fill the rectangle
void OLEDDisplay_fillRect(int16_t x, int16_t y, int16_t width, int16_t height);

// Draw the border of a circle
void OLEDDisplay_drawCircle(int16_t x, int16_t y, int16_t radius);

// Draw all Quadrants specified in the quads bit mask
void OLEDDisplay_drawCircleQuads(int16_t x0, int16_t y0, int16_t radius, uint8_t quads);

// Fill circle
void OLEDDisplay_fillCircle(int16_t x, int16_t y, int16_t radius);

// Draw an empty triangle i.e. only the outline
void OLEDDisplay_drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2);

// Draw a solid triangle i.e. filled
void OLEDDisplay_fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2);

// Draw a line horizontally
void OLEDDisplay_drawHorizontalLine(int16_t x, int16_t y, int16_t length);

// Draw a line vertically
void OLEDDisplay_drawVerticalLine(int16_t x, int16_t y, int16_t length);

// Draws a rounded progress bar with the outer dimensions given by width and height. Progress is
// a unsigned byte value between 0 and 100
void OLEDDisplay_drawProgressBar(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t progress);

// Draw a bitmap in the internal image format
void OLEDDisplay_drawFastImage(int16_t x, int16_t y, int16_t width, int16_t height, const uint8_t *image);

// Draw a XBM
void OLEDDisplay_drawXbm(int16_t x, int16_t y, int16_t width, int16_t height, const uint8_t *xbm);

// Draw icon 16x16 xbm format
void OLEDDisplay_drawIco16x16(int16_t x, int16_t y, const uint8_t *ico, bool inverse);

/* Text functions */
// Draws a string at the given location, returns how many chars have been written
uint16_t OLEDDisplay_drawString(int16_t x, int16_t y, const char* text);

// Draws a formatted string (like printf) at the given location
void OLEDDisplay_drawStringf(int16_t x, int16_t y, char* buffer, char* format, ... );

// Draws a String with a maximum width at the given location.
// If the given String is wider than the specified width
// The text will be wrapped to the next line at a space or dash
// returns 0 if everything fits on the screen or the numbers of characters in the
// first line if not
uint16_t OLEDDisplay_drawStringMaxWidth(int16_t x, int16_t y, uint16_t maxLineWidth, const char* text);

// Convencience method for the const char version
uint16_t OLEDDisplay_getStringWidth(const char* text);

// Returns the width of the const char* with the current
// font settings
uint16_t OLEDDisplay_getStringWidth_len(const char* text, uint16_t length, bool utf8);

// Specifies relative to which anchor point
// the text is rendered. Available constants:
// TEXT_ALIGN_LEFT, TEXT_ALIGN_CENTER, TEXT_ALIGN_RIGHT, TEXT_ALIGN_CENTER_BOTH
void OLEDDisplay_setTextAlignment(OLEDDISPLAY_TEXT_ALIGNMENT_t textAlignment);

// Sets the current font. Available default fonts
// ArialMT_Plain_10, ArialMT_Plain_16, ArialMT_Plain_24
void OLEDDisplay_setFont(const uint8_t *fontData);

// Set the function that will convert utf-8 to font table index
void OLEDDisplay_setFontTableLookupFunction(FontTableLookupFunction function);

/* Display functions */

// Turn the display on
void OLEDDisplay_displayOn(void);

// Turn the display offs
void OLEDDisplay_displayOff(void);

// Inverted display mode
void OLEDDisplay_invertDisplay(void);

// Normal display mode
void OLEDDisplay_normalDisplay(void);

// Set display contrast
// really low brightness & contrast: contrast = 10, precharge = 5, comdetect = 0
// normal brightness & contrast:  contrast = 100
void OLEDDisplay_setContrast(uint8_t contrast, uint8_t precharge, uint8_t comdetect);

// Convenience method to access setContrast with only brightness parameter
void OLEDDisplay_setBrightness(uint8_t);

// Reset display rotation or mirroring
void OLEDDisplay_resetOrientation(void);

// Turn the display upside down
void OLEDDisplay_flipScreenVertically(void);

// Mirror the display (to be used in a mirror or as a projector)
void OLEDDisplay_mirrorScreen(void);

// Clear the local pixel buffer
void OLEDDisplay_clear(void);

// Print class device

// Because this display class is "derived" from Arduino's Print class,
// various function that work on it also work here. These functions include
// print, println and printf. 

// cls() will clear the display immediately and empty the logBuffer, meaning
// the next print statement will print at the top of the display again.
// cls() should not be confused with clear(), which only clears the internal
// graphics buffer, which can then be shown on the display with display().
void OLEDDisplay_cls(void);

// Replaced by setLogBuffer() , which is protected
bool OLEDDisplay_setLogBuffer(uint16_t lines, uint16_t chars);

// Draw the log buffer at position (x, y)
//
// (Automatically called with you use print, println or printf)
void OLEDDisplay_drawLogBuffer(uint16_t x, uint16_t y);

// Get screen geometry
uint16_t OLEDDisplay_getWidth(void);
uint16_t OLEDDisplay_getHeight(void);

// Implement needed function to be compatible with Print class
size_t OLEDDisplay_write_byte(uint8_t c);
size_t OLEDDisplay_write(const char* s);

// Write the buffer to the display memory
void OLEDDisplay_display(void);

// converts utf8 characters to extended ascii
char* OLEDDisplay_utf8ascii(const char* str);

// Draw a buffer
void OLEDDisplay_drawBuffer(const uint8_t *data, size_t len);

// Get the buffer
size_t OLEDDisplay_getBuffer(uint8_t *data, size_t len);

#endif
