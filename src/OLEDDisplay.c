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

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>

#include "OLEDDisplay_def.h"

// static variables for the display instance
OLEDDisplay_t oled;

// send the init commands
static void OLEDDisplay_sendInitCommands(void);
// draw a bitmap image
static void inline OLEDDisplay_drawInternal(int16_t xMove, int16_t yMove, int16_t width, int16_t height, const uint8_t *data, uint16_t offset, uint16_t bytesInData) __attribute__((always_inline));
// draw a string
static uint16_t OLEDDisplay_drawStringInternal(int16_t xMove, int16_t yMove, const char* text, uint16_t textLength, uint16_t textWidth, bool utf8);
// (re)creates the logBuffer that printing uses to remember what was on the
// screen already 
static bool OLEDDisplay_setLogBufferInternal(void);
// Draws the contents of the logBuffer to the screen
static void OLEDDisplay_drawLogBufferInternal(void);
// Set the correct height, width and buffer for the geometry
static void OLEDDisplay_setGeometryRaw(uint16_t width, uint16_t height) UNUSED;
static void OLEDDisplay_setGeometry(OLEDDISPLAY_GEOMETRY_t g);
// Lookup table for the default font
static char DefaultFontTableLookup(const uint8_t ch);
// send a command
inline void OLEDDisplay_sendCommand(uint8_t cmd) {
  oled.send_command_impl(cmd);
}

// allocate the display buffer
bool OLEDDisplay_allocateBuffer(void) {

  if (oled.driver_ctx == NULL) {
    DEBUG_OLEDDISPLAY("[OLEDDISPLAY][init] Driver not configured\n");
    return false;
  }
  if (oled.displayBufferSize == 0) {
    return false;
  }

  oled.logBufferSize = 0;
  oled.logBufferFilled = 0;
  oled.logBufferLine = 0;
  oled.logBufferMaxLines = 0;
  oled.logBuffer = NULL;

  if (oled.connect_impl == NULL || oled.connect_impl() == false) {
    DEBUG_OLEDDISPLAY("[OLEDDISPLAY][init] Can't establish connection to display\n");
    return false;
  }

  if(oled.buffer == NULL) {
    oled.buffer = (uint8_t*) malloc((sizeof(uint8_t) * oled.displayBufferSize) + oled.BufferOffset);
    oled.buffer += oled.BufferOffset;

    if(!oled.buffer) {
      DEBUG_OLEDDISPLAY("[OLEDDISPLAY][init] Not enough memory to create display\n");
      return false;
    }
  }
#if CONFIG_OLED_USE_DOUBLE_BUFFER
  if (oled.buffer_back == NULL) {
    oled.buffer_back = (uint8_t*) malloc((sizeof(uint8_t) * oled.displayBufferSize) + oled.BufferOffset);
    oled.buffer_back += oled.BufferOffset;

    if (oled.buffer_back == NULL) {
      DEBUG_OLEDDISPLAY("[OLEDDISPLAY][init] Not enough memory to create back buffer\n");
      free(oled.buffer - oled.BufferOffset);
      return false;
    }
  }
#endif
  return true;
}

void OLEDDisplay_configInternal(void) {

  OLEDDisplay_setGeometry(oled.geometry);

  oled.displayBufferSize = oled.displayWidth * oled.displayHeight / 8;
  oled.inhibitDrawLogBuffer = false;
	oled.color = WHITE;
	oled.textAlignment = TEXT_ALIGN_LEFT;
	oled.fontData = ArialMT_Plain_10;
	oled.fontTableLookupFunction = DefaultFontTableLookup;
	oled.buffer = NULL;
#if CONFIG_OLED_USE_DOUBLE_BUFFER
	oled.buffer_back = NULL;
#endif
//oled.BufferOffset = OLEDDisplay_getBufferOffset(); // set in config function
}

// initialize the display 
bool OLEDDisplay_init(void) {

  if (!OLEDDisplay_allocateBuffer()) {
    return false;
  }

  if (oled.reset_impl) { oled.reset_impl(); }

  OLEDDisplay_sendInitCommands();
  OLEDDisplay_resetDisplay();

  return true;
}

// free the display buffer
void OLEDDisplay_end(void) {
  if (oled.end_impl) { oled.end_impl(); }
  if (oled.buffer) { free(oled.buffer - oled.BufferOffset); oled.buffer = NULL; }
#if CONFIG_OLED_USE_DOUBLE_BUFFER
  if (oled.buffer_back) { free(oled.buffer_back - oled.BufferOffset); oled.buffer_back = NULL; }
#endif
  if (oled.logBuffer != NULL) { free(oled.logBuffer); oled.logBuffer = NULL; }
}

void OLEDDisplay_resetDisplay(void) {
  OLEDDisplay_clear();
#if CONFIG_OLED_USE_DOUBLE_BUFFER
  if (oled.buffer_back) {
    memset(oled.buffer_back, 1, oled.displayBufferSize);
  }
#endif
  OLEDDisplay_display();
}

void OLEDDisplay_setColor(OLEDDISPLAY_COLOR_t color) {
  oled.color = color;
}

OLEDDISPLAY_COLOR_t OLEDDisplay_getColor(void) {
  return oled.color;
}

void OLEDDisplay_setPixel(int16_t x, int16_t y) {
  if (x >= 0 && x < OLEDDisplay_width() && y >= 0 && y < OLEDDisplay_height()) {
    switch (oled.color) {
      case WHITE:   oled.buffer[x + (y / 8) * OLEDDisplay_width()] |=  (1 << (y & 7)); break;
      case BLACK:   oled.buffer[x + (y / 8) * OLEDDisplay_width()] &= ~(1 << (y & 7)); break;
      case INVERSE: oled.buffer[x + (y / 8) * OLEDDisplay_width()] ^=  (1 << (y & 7)); break;
    }
  }
}

void OLEDDisplay_setPixelColor(int16_t x, int16_t y, OLEDDISPLAY_COLOR_t color) {
  if (x >= 0 && x < OLEDDisplay_width() && y >= 0 && y < OLEDDisplay_height()) {
    switch (oled.color) {
      case WHITE:   oled.buffer[x + (y / 8) * OLEDDisplay_width()] |=  (1 << (y & 7)); break;
      case BLACK:   oled.buffer[x + (y / 8) * OLEDDisplay_width()] &= ~(1 << (y & 7)); break;
      case INVERSE: oled.buffer[x + (y / 8) * OLEDDisplay_width()] ^=  (1 << (y & 7)); break;
    }
  }
}

void OLEDDisplay_clearPixel(int16_t x, int16_t y) {
  if (x >= 0 && x < OLEDDisplay_width() && y >= 0 && y < OLEDDisplay_height()) {
    switch (oled.color) {
      case BLACK:   oled.buffer[x + (y >> 3) * OLEDDisplay_width()] |=  (1 << (y & 7)); break;
      case WHITE:   oled.buffer[x + (y >> 3) * OLEDDisplay_width()] &= ~(1 << (y & 7)); break;
      case INVERSE: oled.buffer[x + (y >> 3) * OLEDDisplay_width()] ^=  (1 << (y & 7)); break;
    }
  }
}

// Bresenham's algorithm - thx wikipedia and Adafruit_GFX
void OLEDDisplay_drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
  int16_t steep = abs(y1 - y0) > abs(x1 - x0);
  if (steep) {
    _swap_int16_t(x0, y0);
    _swap_int16_t(x1, y1);
  }

  if (x0 > x1) {
    _swap_int16_t(x0, x1);
    _swap_int16_t(y0, y1);
  }

  int16_t dx, dy;
  dx = x1 - x0;
  dy = abs(y1 - y0);

  int16_t err = dx / 2;
  int16_t ystep;

  if (y0 < y1) {
    ystep = 1;
  } else {
    ystep = -1;
  }

  for (; x0<=x1; x0++) {
    if (steep) {
      OLEDDisplay_setPixel(y0, x0);
    } else {
      OLEDDisplay_setPixel(x0, y0);
    }
    err -= dy;
    if (err < 0) {
      y0 += ystep;
      err += dx;
    }
  }
}

void OLEDDisplay_drawRect(int16_t x, int16_t y, int16_t width, int16_t height) {
  OLEDDisplay_drawHorizontalLine(x, y, width);
  OLEDDisplay_drawVerticalLine(x, y, height);
  OLEDDisplay_drawVerticalLine(x + width - 1, y, height);
  OLEDDisplay_drawHorizontalLine(x, y + height - 1, width);
}

void OLEDDisplay_fillRect(int16_t xMove, int16_t yMove, int16_t width, int16_t height) {
  for (int16_t x = xMove; x < xMove + width; x++) {
    OLEDDisplay_drawVerticalLine(x, yMove, height);
  }
}

void OLEDDisplay_drawCircle(int16_t x0, int16_t y0, int16_t radius) {
  int16_t x = 0, y = radius;
	int16_t dp = 1 - radius;
	do {
		if (dp < 0)
			dp = dp + (x++) * 2 + 3;
		else
			dp = dp + (x++) * 2 - (y--) * 2 + 5;

		OLEDDisplay_setPixel(x0 + x, y0 + y);     //For the 8 octants
		OLEDDisplay_setPixel(x0 - x, y0 + y);
		OLEDDisplay_setPixel(x0 + x, y0 - y);
		OLEDDisplay_setPixel(x0 - x, y0 - y);
		OLEDDisplay_setPixel(x0 + y, y0 + x);
		OLEDDisplay_setPixel(x0 - y, y0 + x);
		OLEDDisplay_setPixel(x0 + y, y0 - x);
		OLEDDisplay_setPixel(x0 - y, y0 - x);

	} while (x < y);

  OLEDDisplay_setPixel(x0 + radius, y0);
  OLEDDisplay_setPixel(x0, y0 + radius);
  OLEDDisplay_setPixel(x0 - radius, y0);
  OLEDDisplay_setPixel(x0, y0 - radius);
}

void OLEDDisplay_drawCircleQuads(int16_t x0, int16_t y0, int16_t radius, uint8_t quads) {
  int16_t x = 0, y = radius;
  int16_t dp = 1 - radius;
  while (x < y) {
    if (dp < 0)
      dp = dp + (x++) * 2 + 3;
    else
      dp = dp + (x++) * 2 - (y--) * 2 + 5;
    if (quads & 0x1) {
      OLEDDisplay_setPixel(x0 + x, y0 - y);
      OLEDDisplay_setPixel(x0 + y, y0 - x);
    }
    if (quads & 0x2) {
      OLEDDisplay_setPixel(x0 - y, y0 - x);
      OLEDDisplay_setPixel(x0 - x, y0 - y);
    }
    if (quads & 0x4) {
      OLEDDisplay_setPixel(x0 - y, y0 + x);
      OLEDDisplay_setPixel(x0 - x, y0 + y);
    }
    if (quads & 0x8) {
      OLEDDisplay_setPixel(x0 + x, y0 + y);
      OLEDDisplay_setPixel(x0 + y, y0 + x);
    }
  }
  if (quads & 0x1 && quads & 0x8) {
    OLEDDisplay_setPixel(x0 + radius, y0);
  }
  if (quads & 0x4 && quads & 0x8) {
    OLEDDisplay_setPixel(x0, y0 + radius);
  }
  if (quads & 0x2 && quads & 0x4) {
    OLEDDisplay_setPixel(x0 - radius, y0);
  }
  if (quads & 0x1 && quads & 0x2) {
    OLEDDisplay_setPixel(x0, y0 - radius);
  }
}

void OLEDDisplay_fillCircle(int16_t x0, int16_t y0, int16_t radius) {
  int16_t x = 0, y = radius;
	int16_t dp = 1 - radius;
	do {
		if (dp < 0)
      dp = dp + (x++) * 2 + 3;
    else
      dp = dp + (x++) * 2 - (y--) * 2 + 5;

    OLEDDisplay_drawHorizontalLine(x0 - x, y0 - y, 2*x);
    OLEDDisplay_drawHorizontalLine(x0 - x, y0 + y, 2*x);
    OLEDDisplay_drawHorizontalLine(x0 - y, y0 - x, 2*y);
    OLEDDisplay_drawHorizontalLine(x0 - y, y0 + x, 2*y);


	} while (x < y);
  OLEDDisplay_drawHorizontalLine(x0 - radius, y0, 2 * radius);

}

void OLEDDisplay_drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                               int16_t x2, int16_t y2) {
  OLEDDisplay_drawLine(x0, y0, x1, y1);
  OLEDDisplay_drawLine(x1, y1, x2, y2);
  OLEDDisplay_drawLine(x2, y2, x0, y0);
}

void OLEDDisplay_fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                               int16_t x2, int16_t y2) {
  int16_t a, b, y, last;

  if (y0 > y1) {
    _swap_int16_t(y0, y1);
    _swap_int16_t(x0, x1);
  }
  if (y1 > y2) {
    _swap_int16_t(y2, y1);
    _swap_int16_t(x2, x1);
  }
  if (y0 > y1) {
    _swap_int16_t(y0, y1);
    _swap_int16_t(x0, x1);
  }

  if (y0 == y2) {
    a = b = x0;
    if (x1 < a) {
      a = x1;
    } else if (x1 > b) {
      b = x1;
    }
    if (x2 < a) {
      a = x2;
    } else if (x2 > b) {
      b = x2;
    }
    OLEDDisplay_drawHorizontalLine(a, y0, b - a + 1);
    return;
  }

  int16_t
    dx01 = x1 - x0,
    dy01 = y1 - y0,
    dx02 = x2 - x0,
    dy02 = y2 - y0,
    dx12 = x2 - x1,
    dy12 = y2 - y1;
  int32_t
    sa   = 0,
    sb   = 0;

  if (y1 == y2) {
    last = y1; // Include y1 scanline
  } else {
    last = y1 - 1; // Skip it
  }

  for (y = y0; y <= last; y++) {
    a = x0 + sa / dy01;
    b = x0 + sb / dy02;
    sa += dx01;
    sb += dx02;

    if (a > b) {
      _swap_int16_t(a, b);
    }
    OLEDDisplay_drawHorizontalLine(a, y, b - a + 1);
  }

  sa = dx12 * (y - y1);
  sb = dx02 * (y - y0);
  for (; y <= y2; y++) {
    a = x1 + sa / dy12;
    b = x0 + sb / dy02;
    sa += dx12;
    sb += dx02;

    if (a > b) {
      _swap_int16_t(a, b);
    }
    OLEDDisplay_drawHorizontalLine(a, y, b - a + 1);
  }
}

void OLEDDisplay_drawHorizontalLine(int16_t x, int16_t y, int16_t length) {
  if (y < 0 || y >= OLEDDisplay_height()) { return; }

  if (x < 0) {
    length += x;
    x = 0;
  }

  if ( (x + length) > OLEDDisplay_width()) {
    length = (OLEDDisplay_width() - x);
  }

  if (length <= 0) { return; }

  uint8_t * bufferPtr = oled.buffer;
  bufferPtr += (y >> 3) * OLEDDisplay_width();
  bufferPtr += x;

  uint8_t drawBit = 1 << (y & 7);

  switch (oled.color) {
    case WHITE:   while (length--) {
        *bufferPtr++ |= drawBit;
      }; break;
    case BLACK:   drawBit = ~drawBit;   while (length--) {
        *bufferPtr++ &= drawBit;
      }; break;
    case INVERSE: while (length--) {
        *bufferPtr++ ^= drawBit;
      }; break;
  }
}

void OLEDDisplay_drawVerticalLine(int16_t x, int16_t y, int16_t length) {
  if (x < 0 || x >= OLEDDisplay_width()) return;

  if (y < 0) {
    length += y;
    y = 0;
  }

  if ( (y + length) > OLEDDisplay_height()) {
    length = (OLEDDisplay_height() - y);
  }

  if (length <= 0) return;


  uint8_t yOffset = y & 7;
  uint8_t drawBit;
  uint8_t *bufferPtr = oled.buffer;

  bufferPtr += (y >> 3) * OLEDDisplay_width();
  bufferPtr += x;

  if (yOffset) {
    yOffset = 8 - yOffset;
    drawBit = ~(0xFF >> (yOffset));

    if (length < yOffset) {
      drawBit &= (0xFF >> (yOffset - length));
    }

    switch (oled.color) {
      case WHITE:   *bufferPtr |=  drawBit; break;
      case BLACK:   *bufferPtr &= ~drawBit; break;
      case INVERSE: *bufferPtr ^=  drawBit; break;
    }

    if (length < yOffset) return;

    length -= yOffset;
    bufferPtr += OLEDDisplay_width();
  }

  if (length >= 8) {
    switch (oled.color) {
      case WHITE:
      case BLACK:
        drawBit = (oled.color == WHITE) ? 0xFF : 0x00;
        do {
          *bufferPtr = drawBit;
          bufferPtr += OLEDDisplay_width();
          length -= 8;
        } while (length >= 8);
        break;
      case INVERSE:
        do {
          *bufferPtr = ~(*bufferPtr);
          bufferPtr += OLEDDisplay_width();
          length -= 8;
        } while (length >= 8);
        break;
    }
  }

  if (length > 0) {
    drawBit = (1 << (length & 7)) - 1;
    switch (oled.color) {
      case WHITE:   *bufferPtr |=  drawBit; break;
      case BLACK:   *bufferPtr &= ~drawBit; break;
      case INVERSE: *bufferPtr ^=  drawBit; break;
    }
  }
}

void OLEDDisplay_drawProgressBar(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t progress) {
  uint16_t radius = height / 2;
  uint16_t xRadius = x + radius;
  uint16_t yRadius = y + radius;
  uint16_t doubleRadius = 2 * radius;
  uint16_t innerRadius = radius - 2;

  OLEDDisplay_setColor(WHITE);
  OLEDDisplay_drawCircleQuads(xRadius, yRadius, radius, 0b00000110);
  OLEDDisplay_drawHorizontalLine(xRadius, y, width - doubleRadius + 1);
  OLEDDisplay_drawHorizontalLine(xRadius, y + height, width - doubleRadius + 1);
  OLEDDisplay_drawCircleQuads(x + width - radius, yRadius, radius, 0b00001001);

  uint16_t maxProgressWidth = (width - doubleRadius + 1) * progress / 100;

  OLEDDisplay_fillCircle(xRadius, yRadius, innerRadius);
  OLEDDisplay_fillRect(xRadius + 1, y + 2, maxProgressWidth, height - 3);
  OLEDDisplay_fillCircle(xRadius + maxProgressWidth, yRadius, innerRadius);
}

void OLEDDisplay_drawFastImage(int16_t xMove, int16_t yMove, int16_t width, int16_t height, const uint8_t *image) {
  OLEDDisplay_drawInternal(xMove, yMove, width, height, image, 0, 0);
}

void OLEDDisplay_drawXbm(int16_t xMove, int16_t yMove, int16_t width, int16_t height, const uint8_t *xbm) {
  int16_t widthInXbm = (width + 7) / 8;
  uint8_t data = 0;

  for(int16_t y = 0; y < height; y++) {
    for(int16_t x = 0; x < width; x++ ) {
      if (x & 7) {
        data >>= 1; // Move a bit
      } else {  // Read new data every 8 bit
        data = pgm_read_byte(xbm + (x / 8) + y * widthInXbm);
      }
      // if there is a bit draw it
      if (data & 0x01) {
        OLEDDisplay_setPixel(xMove + x, yMove + y);
      }
    }
  }
}

void OLEDDisplay_drawIco16x16(int16_t xMove, int16_t yMove, const uint8_t *ico, bool inverse) {
  uint16_t data;

  for(int16_t y = 0; y < 16; y++) {
    data = pgm_read_byte(ico + (y << 1)) + (pgm_read_byte(ico + (y << 1) + 1) << 8);
    for(int16_t x = 0; x < 16; x++ ) {
      if ((data & 0x01) ^ inverse) {
        OLEDDisplay_setPixelColor(xMove + x, yMove + y, WHITE);
      } else {
        OLEDDisplay_setPixelColor(xMove + x, yMove + y, BLACK);
      }
      data >>= 1; // Move a bit
    }
  }
}

static uint16_t OLEDDisplay_drawStringInternal(int16_t xMove, int16_t yMove, const char* text, uint16_t textLength, uint16_t textWidth, bool utf8) {
  uint8_t textHeight       = pgm_read_byte(oled.fontData + HEIGHT_POS);
  uint8_t firstChar        = pgm_read_byte(oled.fontData + FIRST_CHAR_POS);
  uint16_t sizeOfJumpTable = pgm_read_byte(oled.fontData + CHAR_NUM_POS)  * JUMPTABLE_BYTES;

  uint16_t cursorX         = 0;
  uint16_t cursorY         = 0;
  uint16_t charCount       = 0;

  switch (oled.textAlignment) {
    case TEXT_ALIGN_CENTER_BOTH:
      yMove -= textHeight >> 1;
    // Fallthrough
    case TEXT_ALIGN_CENTER:
      xMove -= textWidth >> 1; // divide by 2
      break;
    case TEXT_ALIGN_RIGHT:
      xMove -= textWidth;
      break;
    case TEXT_ALIGN_LEFT:
      break;
  }

  // Don't draw anything if it is not on the screen.
  if (xMove + textWidth  < 0 || xMove >= OLEDDisplay_width() ) {return 0;}
  if (yMove + textHeight < 0 || yMove >= OLEDDisplay_height()) {return 0;}

  for (uint16_t j = 0; j < textLength; j++) {
    int16_t xPos = xMove + cursorX;
    int16_t yPos = yMove + cursorY;
    if (xPos > OLEDDisplay_width())
      break; // no need to continue
    charCount++;

    uint8_t code;
    if (utf8) {
      code = (oled.fontTableLookupFunction)(text[j]);
      if (code == 0)
        continue;
    } else
      code = text[j];
    if (code >= firstChar) {
      uint8_t charCode = code - firstChar;

      // 4 Bytes per char code
      uint8_t msbJumpToChar    = pgm_read_byte( oled.fontData + JUMPTABLE_START + charCode * JUMPTABLE_BYTES );                  // MSB  \ JumpAddress
      uint8_t lsbJumpToChar    = pgm_read_byte( oled.fontData + JUMPTABLE_START + charCode * JUMPTABLE_BYTES + JUMPTABLE_LSB);   // LSB /
      uint8_t charByteSize     = pgm_read_byte( oled.fontData + JUMPTABLE_START + charCode * JUMPTABLE_BYTES + JUMPTABLE_SIZE);  // Size
      uint8_t currentCharWidth = pgm_read_byte( oled.fontData + JUMPTABLE_START + charCode * JUMPTABLE_BYTES + JUMPTABLE_WIDTH); // Width

      // Test if the char is drawable
      if (!(msbJumpToChar == 255 && lsbJumpToChar == 255)) {
        // Get the position of the char data
        uint16_t charDataPosition = JUMPTABLE_START + sizeOfJumpTable + ((msbJumpToChar << 8) + lsbJumpToChar);
        OLEDDisplay_drawInternal(xPos, yPos, currentCharWidth, textHeight, oled.fontData, charDataPosition, charByteSize);
      }

      cursorX += currentCharWidth;
    }
  }
  return charCount;
}


uint16_t OLEDDisplay_drawString(int16_t xMove, int16_t yMove, const char *strUser) {
  uint16_t lineHeight = pgm_read_byte(oled.fontData + HEIGHT_POS);

  const char* text = strUser;
  if (!text) {
    DEBUG_OLEDDISPLAY("[OLEDDISPLAY][drawString] str buffer is null.\n");
    return 0;
  }

  uint16_t yOffset = 0;
  // If the string should be centered vertically too
  // we need to know how high the string is.
  if (oled.textAlignment == TEXT_ALIGN_CENTER_BOTH) {
    const char *s = text;
    while (*s) {
      if (*s == '\n') {
        yOffset += lineHeight;
      }
      s++;
    }
    yOffset /= 2;
  }

  uint16_t charDrawn = 0;

  yMove -= yOffset;

  while (*text != '\0') {
    const char* textPart = text;
    uint16_t length = 0;
    while(*text != '\0') {
      if(*text++ == '\n') {
        break; 
      }
      length++;
    }

    if(length > 0) {
      uint16_t lineWidth = OLEDDisplay_getStringWidth_len(textPart, length, true);
      charDrawn += OLEDDisplay_drawStringInternal(xMove, yMove, textPart, length, lineWidth, true);
      yMove += lineHeight;
    }
  }

  return charDrawn;
}

void OLEDDisplay_drawStringf(int16_t x, int16_t y, char* buffer, char* format, ...){
  va_list myargs;
  va_start(myargs, format);
  vsprintf(buffer, format, myargs);
  va_end(myargs);
  OLEDDisplay_drawString( x, y, buffer );
}

uint16_t OLEDDisplay_drawStringMaxWidth(int16_t xMove, int16_t yMove, uint16_t maxLineWidth, const char *strUser) {
  uint16_t firstChar  = pgm_read_byte(oled.fontData + FIRST_CHAR_POS);
  uint16_t lineHeight = pgm_read_byte(oled.fontData + HEIGHT_POS);

  const char* text = (char*)strUser;

  uint16_t length = strlen(text);
  uint16_t lastDrawnPos = 0;
  uint16_t strWidth = 0;

  uint16_t preferredBreakpoint = 0;
  uint16_t widthAtBreakpoint = 0;
  uint16_t firstLineChars = 0;
  uint16_t drawStringResult = 1; // later tested for 0 == error, so initialize to 1

  for (uint16_t i = 0; i < length; i++) {
    char c = (oled.fontTableLookupFunction)(text[i]);
    if (c == 0)
      continue;
    strWidth += pgm_read_byte(oled.fontData + JUMPTABLE_START + (c - firstChar) * JUMPTABLE_BYTES + JUMPTABLE_WIDTH);

    // Always try to break on a space, dash or slash
    if (text[i] == ' ' || text[i]== '-' || text[i] == '/') {
      preferredBreakpoint = i + 1;
      widthAtBreakpoint = strWidth;
    }

    if (strWidth >= maxLineWidth) {
      if (preferredBreakpoint == 0) {
        preferredBreakpoint = i;
        widthAtBreakpoint = strWidth;
      }
      drawStringResult = OLEDDisplay_drawStringInternal(xMove, yMove, &text[lastDrawnPos], preferredBreakpoint - lastDrawnPos, widthAtBreakpoint, true);
      yMove += lineHeight;
      if (firstLineChars == 0)
        firstLineChars = preferredBreakpoint;
      lastDrawnPos = preferredBreakpoint;
      // It is possible that we did not draw all letters to i so we need
      // to account for the width of the chars from `i - preferredBreakpoint`
      // by calculating the width we did not draw yet.
      strWidth = strWidth - widthAtBreakpoint;
      preferredBreakpoint = 0;
      if (drawStringResult == 0) // we are past the display already?
        break;
    }
  }

  // Draw last part if needed
  if (drawStringResult != 0 && lastDrawnPos < length) {
    strWidth = OLEDDisplay_getStringWidth_len(&text[lastDrawnPos], length - lastDrawnPos, true);
    drawStringResult = OLEDDisplay_drawStringInternal(xMove, yMove, &text[lastDrawnPos], length - lastDrawnPos, strWidth, true);
    yMove += lineHeight;
  }

  if (drawStringResult == 0 || yMove >= OLEDDisplay_height()) // text did not fit on screen
    return firstLineChars;
  return 0; // everything was drawn
}

uint16_t OLEDDisplay_getStringWidth_len(const char* text, uint16_t length, bool utf8) {
  uint16_t firstChar        = pgm_read_byte(oled.fontData + FIRST_CHAR_POS);

  uint16_t stringWidth = 0;
  uint16_t maxWidth = 0;

  for (uint16_t i = 0; i < length; i++) {
    char c = text[i];
    if (utf8) {
      c = (oled.fontTableLookupFunction)(c);
      if (c == 0)
        continue;
    }
    stringWidth += pgm_read_byte(oled.fontData + JUMPTABLE_START + (c - firstChar) * JUMPTABLE_BYTES + JUMPTABLE_WIDTH);
    if (c == '\n') {
      maxWidth = max(maxWidth, stringWidth);
      stringWidth = 0;
    }
  }

  return max(maxWidth, stringWidth);
}

uint16_t OLEDDisplay_getStringWidth(const char* strUser) {
  uint16_t width = OLEDDisplay_getStringWidth_len(strUser, strlen(strUser), false);
  return width;
}

void OLEDDisplay_setTextAlignment(OLEDDISPLAY_TEXT_ALIGNMENT_t textAlignment) {
  oled.textAlignment = textAlignment;
}

void OLEDDisplay_setFont(const uint8_t *fontData) {
  oled.fontData = fontData;
  // New font, so must recalculate. Whatever was there is gone at next print.
  OLEDDisplay_setLogBufferInternal();
}

void OLEDDisplay_displayOn(void) {
  OLEDDisplay_sendCommand(DISPLAYON);
}

void OLEDDisplay_displayOff(void) {
  OLEDDisplay_sendCommand(DISPLAYOFF);
}

void OLEDDisplay_invertDisplay(void) {
  OLEDDisplay_sendCommand(INVERTDISPLAY);
}

void OLEDDisplay_normalDisplay(void) {
  OLEDDisplay_sendCommand(NORMALDISPLAY);
}

void OLEDDisplay_setContrast(uint8_t contrast, uint8_t precharge, uint8_t comdetect) {
  OLEDDisplay_sendCommand(SETPRECHARGE); //0xD9
  OLEDDisplay_sendCommand(precharge); //0xF1 default, to lower the contrast, put 1-1F
  OLEDDisplay_sendCommand(SETCONTRAST);
  OLEDDisplay_sendCommand(contrast); // 0-255
  OLEDDisplay_sendCommand(SETVCOMDETECT); //0xDB, (additionally needed to lower the contrast)
  OLEDDisplay_sendCommand(comdetect);	//0x40 default, to lower the contrast, put 0
  OLEDDisplay_sendCommand(DISPLAYALLON_RESUME);
  OLEDDisplay_sendCommand(DISPLAYON);
}

void OLEDDisplay_setBrightness(uint8_t brightness) {
  uint8_t contrast = brightness;
  if (brightness < 128) {
    // Magic values to get a smooth/ step-free transition
    contrast = brightness * 1.171;
  } else {
    contrast = brightness * 1.171 - 43;
  }

  uint8_t precharge = 241;
  if (brightness == 0) {
    precharge = 0;
  }
  uint8_t comdetect = brightness / 8;

  OLEDDisplay_setContrast(contrast, precharge, comdetect);
}

void OLEDDisplay_resetOrientation(void) {
  OLEDDisplay_sendCommand(SEGREMAP);
  OLEDDisplay_sendCommand(COMSCANINC);           //Reset screen rotation or mirroring
}

void OLEDDisplay_flipScreenVertically(void) {
  OLEDDisplay_sendCommand(SEGREMAP | 0x01);
  OLEDDisplay_sendCommand(COMSCANDEC);           //Rotate screen 180 Deg
}

void OLEDDisplay_mirrorScreen(void) {
  OLEDDisplay_sendCommand(SEGREMAP);
  OLEDDisplay_sendCommand(COMSCANDEC);           //Mirror screen
}

void OLEDDisplay_clear(void) {
  memset(oled.buffer, 0, oled.displayBufferSize);
}

void OLEDDisplay_drawLogBuffer(uint16_t xMove, uint16_t yMove) {
#if !defined(NO_GLOBAL_INSTANCES) && !defined(NO_GLOBAL_SERIAL)
  printf("[deprecated] Print functionality now handles buffer management automatically. This is a no-op.\n");
#endif
}

static void OLEDDisplay_drawLogBufferInternal(void) {
  uint16_t lineHeight = pgm_read_byte(oled.fontData + HEIGHT_POS);
  // Always align left
  OLEDDisplay_setTextAlignment(TEXT_ALIGN_LEFT);

  // State values
  uint16_t length   = 0;
  uint16_t lastPos  = 0;

  // If the lineHeight and the display height are not cleanly divisible, we need
  // to start off the screen when the buffer has logBufferMaxLines so that the
  // first line, and not the last line, drops off.
  uint16_t shiftUp = (oled.logBufferLine == oled.logBufferMaxLines) ? (lineHeight - (oled.displayHeight % lineHeight)) % lineHeight : 0;
  int16_t yPos = 0 - shiftUp;

  for (uint16_t i=0;i<oled.logBufferFilled;i++){
    // Everytime we have a \n print
    if (oled.logBuffer[i] == '\n') {
      if (length > 0) {
        // Draw string on line `line` from lastPos to length
        // Passing 0 as the lenght because we are in TEXT_ALIGN_LEFT
        OLEDDisplay_drawStringInternal(0, yPos, &oled.logBuffer[lastPos], length, 0, false);
        // Reset length
        length = 0;
      }
      // Remember last pos
      lastPos = i + 1;
      yPos += lineHeight;
    } else {
      length++;
    }
  }
  // Draw the remaining string
  if (length > 0) {
    OLEDDisplay_drawStringInternal(0, yPos, &oled.logBuffer[lastPos], length, 0, false);
  }
}

uint16_t OLEDDisplay_getWidth(void) {
  return oled.displayWidth;
}

uint16_t OLEDDisplay_getHeight(void) {
  return oled.displayHeight;
}

void OLEDDisplay_cls(void) {
  OLEDDisplay_clear();
  oled.logBufferFilled = 0;
  oled.logBufferLine = 0;
  OLEDDisplay_display();
}

bool OLEDDisplay_setLogBuffer(uint16_t lines, uint16_t chars) {
#if !defined(NO_GLOBAL_INSTANCES) && !defined(NO_GLOBAL_SERIAL)
  printf("[deprecated] Print functionality now handles buffer management automatically. This is a no-op.\n");
#endif
  return true;
}

static bool OLEDDisplay_setLogBufferInternal(void){
  // don't know how big we need it without a font set.
  if (!oled.fontData)
		return false;
  
  // we're always starting over
  if (oled.logBuffer != NULL)
    free(oled.logBuffer);

  // figure out how big it needs to be
  uint8_t textHeight = pgm_read_byte(oled.fontData + HEIGHT_POS);
  if (!textHeight)
    return false;  // Prevent division by zero crashes
  uint16_t lines =  oled.displayHeight / textHeight + (oled.displayHeight % textHeight ? 1 : 0);
  uint16_t chars =   5 * (oled.displayWidth / textHeight);
  uint16_t size = lines * (chars + 1);  // +1 is for \n

  // Something weird must have happened
  if (size == 0) 
    return false;

  // All good, initialize logBuffer
  oled.logBufferLine     = 0;      // Lines printed
  oled.logBufferFilled   = 0;      // Nothing stored yet
  oled.logBufferMaxLines = lines;  // Lines max printable
  oled.logBufferLineLen  = chars;  // Chars per line
  oled.logBufferSize     = size;   // Total number of characters the buffer can hold
  oled.logBuffer         = (char *) malloc(size * sizeof(uint8_t));
  if(!oled.logBuffer) {
    DEBUG_OLEDDISPLAY("[OLEDDISPLAY][setLogBuffer] Not enough memory to create log buffer\n");
    return false;
  }

  return true;
}

size_t OLEDDisplay_write_byte(uint8_t c) {
  if (!oled.fontData)
		return 1;
    
  // Create a logBuffer if there isn't one
	if (!oled.logBufferSize) {
    // Give up if we can't create a logBuffer somehow
		if (!OLEDDisplay_setLogBufferInternal())
      return 1;
	}

  // Don't waste space on \r\n line endings, dropping \r
  if (c == 13) return 1;

  // convert UTF-8 character to font table index
  c = (oled.fontTableLookupFunction)(c);
  // drop unknown character
  if (c == 0) return 1;

  bool maxLineReached = oled.logBufferLine >= oled.logBufferMaxLines;
  bool bufferFull = oled.logBufferFilled >= oled.logBufferSize;

  // Can we write to the buffer? If not, make space.
  if (bufferFull || maxLineReached) {
    // See if we can chop off the first line
    uint16_t firstLineEnd = 0;
    for (uint16_t i = 0; i < oled.logBufferFilled; i++) {
      if (oled.logBuffer[i] == '\n'){
        // Include last char too
        firstLineEnd = i + 1;
        // Calculate the new logBufferFilled value
        oled.logBufferFilled = oled.logBufferFilled - firstLineEnd;
        // Now move other lines to front of the buffer
        memcpy(oled.logBuffer, &oled.logBuffer[firstLineEnd], oled.logBufferFilled);
        // And voila, buffer one line shorter
        oled.logBufferLine--;
        break;
      }
    }
    // In we can't take off first line, we just empty the buffer
    if (!firstLineEnd) {
      oled.logBufferFilled = 0;
      oled.logBufferLine = 0;
    }
  }

  // So now we know for sure we have space in the buffer

  // Find the length of the last line
  uint16_t lastLineLen= 0;
  for (uint16_t i = 0; i < oled.logBufferFilled; i++) {
    lastLineLen++;
    if (oled.logBuffer[i] == '\n') lastLineLen = 0;
  }
  // if last line is max length, ignore anything but linebreaks
  if (lastLineLen >= oled.logBufferLineLen) {
    if (c != '\n') return 1;
  }

  // Write to buffer
  oled.logBuffer[oled.logBufferFilled++] = c;
  // Keep track of lines written
  if (c == '\n') oled.logBufferLine++;

  // Draw to screen unless we're writing a whole string at a time
  if (!oled.inhibitDrawLogBuffer) {
    OLEDDisplay_clear();
    OLEDDisplay_drawLogBufferInternal();
    OLEDDisplay_display();
  }

  // We always claim we printed it all
  return 1;
}

size_t OLEDDisplay_write(const char* str) {
  if (str == NULL) return 0;
  size_t length = strlen(str);
  // If we write a string, only do the drawLogBuffer at the end, not every time we write a char
  oled.inhibitDrawLogBuffer = true;
  for (size_t i = 0; i < length; i++) {
    OLEDDisplay_write_byte(str[i]);
  }
  oled.inhibitDrawLogBuffer = false;
  OLEDDisplay_clear();
  OLEDDisplay_drawLogBufferInternal();
  OLEDDisplay_display();
  return length;
}

int OLEDDisplay_putc(int c) {
	return OLEDDisplay_write_byte((uint8_t)c);
}

// Private functions
static void OLEDDisplay_setGeometryRaw(uint16_t width, uint16_t height) {
  oled.geometry = GEOMETRY_RAWMODE;
  oled.displayWidth = width > 0 ? width : 128;
  oled.displayHeight = height > 0 ? height : 64;
  oled.displayBufferSize = oled.displayWidth * oled.displayHeight / 8;
}

static void OLEDDisplay_setGeometry(OLEDDISPLAY_GEOMETRY_t g) {
  switch (g) {
    case GEOMETRY_128_64:
      oled.displayWidth = 128;
      oled.displayHeight = 64;
      break;
    case GEOMETRY_128_32:
      oled.displayWidth = 128;
      oled.displayHeight = 32;
      break;
    case GEOMETRY_64_48:
      oled.displayWidth = 64;
      oled.displayHeight = 48;
      break;
    case GEOMETRY_64_32:
      oled.displayWidth = 64;
      oled.displayHeight = 32;
      break;
    default:
      g = GEOMETRY_128_64;
      oled.displayWidth = 128;
      oled.displayHeight = 64;
      break;
  }
  oled.geometry = g;
  oled.displayBufferSize = oled.displayWidth * oled.displayHeight / 8;
}

static void OLEDDisplay_sendInitCommands(void) {
  if (oled.geometry == GEOMETRY_RAWMODE)
  	return;
  OLEDDisplay_sendCommand(DISPLAYOFF);
  OLEDDisplay_sendCommand(SETDISPLAYCLOCKDIV);
  OLEDDisplay_sendCommand(0xF0); // Increase speed of the display max ~96Hz
  OLEDDisplay_sendCommand(SETMULTIPLEX);
  OLEDDisplay_sendCommand(OLEDDisplay_height() - 1);
  OLEDDisplay_sendCommand(SETDISPLAYOFFSET);
  OLEDDisplay_sendCommand(0x00);
  if(oled.geometry == GEOMETRY_64_32)
    OLEDDisplay_sendCommand(0x00);
  else
    OLEDDisplay_sendCommand(SETSTARTLINE);
  OLEDDisplay_sendCommand(CHARGEPUMP);
  OLEDDisplay_sendCommand(0x14);
  OLEDDisplay_sendCommand(MEMORYMODE);
  OLEDDisplay_sendCommand(0x00);
  OLEDDisplay_sendCommand(SEGREMAP);
  OLEDDisplay_sendCommand(COMSCANINC);
  OLEDDisplay_sendCommand(SETCOMPINS);

  if (oled.geometry == GEOMETRY_128_64 || oled.geometry == GEOMETRY_64_48 || oled.geometry == GEOMETRY_64_32) {
    OLEDDisplay_sendCommand(0x12);
  } else if (oled.geometry == GEOMETRY_128_32) {
    OLEDDisplay_sendCommand(0x02);
  }

  OLEDDisplay_sendCommand(SETCONTRAST);

  if (oled.geometry == GEOMETRY_128_64 || oled.geometry == GEOMETRY_64_48 || oled.geometry == GEOMETRY_64_32) {
    OLEDDisplay_sendCommand(0xCF);
  } else if (oled.geometry == GEOMETRY_128_32) {
    OLEDDisplay_sendCommand(0x8F);
  }

  OLEDDisplay_sendCommand(SETPRECHARGE);
  OLEDDisplay_sendCommand(0xF1);
  OLEDDisplay_sendCommand(SETVCOMDETECT); //0xDB, (additionally needed to lower the contrast)
  OLEDDisplay_sendCommand(0x40);	        //0x40 default, to lower the contrast, put 0
  OLEDDisplay_sendCommand(DISPLAYALLON_RESUME);
  OLEDDisplay_sendCommand(NORMALDISPLAY);
  OLEDDisplay_sendCommand(0x2e);            // stop scroll
  OLEDDisplay_sendCommand(DISPLAYON);
}

void inline OLEDDisplay_drawInternal(int16_t xMove, int16_t yMove, int16_t width, int16_t height, const uint8_t *data, uint16_t offset, uint16_t bytesInData) {
  if (width < 0 || height < 0) return;
  if (yMove + height < 0 || yMove > OLEDDisplay_height())  return;
  if (xMove + width  < 0 || xMove > OLEDDisplay_width())   return;

  uint8_t  rasterHeight = 1 + ((height - 1) >> 3); // fast ceil(height / 8.0)
  int8_t   yOffset      = yMove & 7;

  bytesInData = bytesInData == 0 ? width * rasterHeight : bytesInData;

  int16_t initYMove   = yMove;
  int8_t  initYOffset = yOffset;


  for (uint16_t i = 0; i < bytesInData; i++) {

    // Reset if next horizontal drawing phase is started.
    if ( i % rasterHeight == 0) {
      yMove   = initYMove;
      yOffset = initYOffset;
    }

    uint8_t currentByte = pgm_read_byte(data + offset + i);

    int16_t xPos = xMove + (i / rasterHeight);
    int16_t yPos = ((yMove >> 3) + (i % rasterHeight)) * OLEDDisplay_width();

//    int16_t yScreenPos = yMove + yOffset;
    int16_t dataPos    = xPos  + yPos;

    if (dataPos >=  0  && dataPos < oled.displayBufferSize &&
        xPos    >=  0  && xPos    < OLEDDisplay_width() ) {

      if (yOffset >= 0) {
        switch (oled.color) {
          case WHITE:   oled.buffer[dataPos] |= currentByte << yOffset; break;
          case BLACK:   oled.buffer[dataPos] &= ~(currentByte << yOffset); break;
          case INVERSE: oled.buffer[dataPos] ^= currentByte << yOffset; break;
        }

        if (dataPos < (oled.displayBufferSize - OLEDDisplay_width())) {
          switch (oled.color) {
            case WHITE:   oled.buffer[dataPos + OLEDDisplay_width()] |= currentByte >> (8 - yOffset); break;
            case BLACK:   oled.buffer[dataPos + OLEDDisplay_width()] &= ~(currentByte >> (8 - yOffset)); break;
            case INVERSE: oled.buffer[dataPos + OLEDDisplay_width()] ^= currentByte >> (8 - yOffset); break;
          }
        }
      } else {
        // Make new offset position
        yOffset = -yOffset;

        switch (oled.color) {
          case WHITE:   oled.buffer[dataPos] |= currentByte >> yOffset; break;
          case BLACK:   oled.buffer[dataPos] &= ~(currentByte >> yOffset); break;
          case INVERSE: oled.buffer[dataPos] ^= currentByte >> yOffset; break;
        }

        // Prepare for next iteration by moving one block up
        yMove -= 8;

        // and setting the new yOffset
        yOffset = 8 - yOffset;
      }
//    yield();
    }
  }
}

// You need to free the char!
char* OLEDDisplay_utf8ascii(const char* str) {

  char *s = strdup(str);

  if(!s) {
    DEBUG_OLEDDISPLAY("[OLEDDISPLAY][utf8ascii] Can't allocate another char array. Drop support for UTF-8.\n");
    return (char*) str;
  }
  
  char *k = s;
  while(*k) {
    char c = (oled.fontTableLookupFunction)(*k);
    if (c!=0) {
      *k++ = c;
    }
  }
  *k = '\0';
  // This will leak 's' be sure to free it in the calling function.
  return s;
}

void OLEDDisplay_setFontTableLookupFunction(FontTableLookupFunction function) {
  oled.fontTableLookupFunction = function;
}

static char DefaultFontTableLookup(const uint8_t ch) {
    // UTF-8 to font table index converter
    // Code form http://playground.arduino.cc/Main/Utf8ascii
	static uint8_t LASTCHAR;

	if (ch < 128) { // Standard ASCII-set 0..0x7F handling
		LASTCHAR = 0;
		return ch;
	}

	uint8_t last = LASTCHAR;   // get last char
	LASTCHAR = ch;

	switch (last) {    // conversion depnding on first UTF8-character
		case 0xC2: return (uint8_t) ch;
		case 0xC3: return (uint8_t) (ch | 0xC0);
		case 0x82: if (ch == 0xAC) return (uint8_t) 0x80;    // special case Euro-symbol
	}

	return (uint8_t) 0; // otherwise: return zero, if character has to be ignored
}

void OLEDDisplay_display(void) {
    oled.display_impl();
}

void OLEDDisplay_drawBuffer(const uint8_t *data, size_t len) {
  if (len > oled.displayBufferSize) {
    len = oled.displayBufferSize;
    DEBUG_OLEDDISPLAY("[OLEDDISPLAY][drawBuff] len > oled.displayBufferSize\n");
  }
  memcpy(oled.buffer, data, len);
}

size_t OLEDDisplay_getBuffer(uint8_t *data, size_t len) {
  if (len > oled.displayBufferSize) {
    len = oled.displayBufferSize;
    DEBUG_OLEDDISPLAY("[OLEDDISPLAY][drawBuff] len > oled.displayBufferSize\n");
  }
  memcpy(data, oled.buffer, len);
  return len;
}
