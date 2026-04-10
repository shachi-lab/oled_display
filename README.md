# OLED Display for ESP-IDF

## Overview

An OLED display driver component for ESP-IDF.

It is based on the ThingPulse OLED library for Arduino,  
and has been restructured from a C++ class-based design  
into a clean C-style interface as an ESP-IDF component.

This component currently targets SSD1306-based OLED displays.

A project by *Shachi-lab.*  
[https://shachi-lab.com](https://shachi-lab.com)

![ビットマップの表示例](./images/oled_display_screen_1.jpg)  
Example: Full-screen bitmap image display (ESP32-C3)

![各フォントの文字表示例](./images/oled_display_screen_2.jpg)  
Example: Text rendering with three different fonts (ESP8684)

---

## Features

- High compatibility with the original ThingPulse library
- C-based API (no C++ classes)
- Single-instance design
- Configurable via Kconfig
  - Select I2C or SPI interface
  - Enable / disable double buffering
- Works out of the box with default settings

---

## Differences from the ThingPulse Version

- Replaced class-based API with C functions
- Single global instance (no multiple instances)
- Constructor removed; replaced with `OLEDDisplay_config()`
- All functions use the `OLEDDisplay_` prefix
- Refactored for ESP-IDF structure and dependency model
- Added RESET pin control
- Currently supports SSD1306 only

The drawing APIs and general usage remain consistent with the original library.

---

## Build-time Options (Kconfig)

You can configure it from "Component config -> OLED Display" in menuconfig.  

Available options:

- Interface selection: I2C / SPI
- Double buffering (on/off)

Enabling double buffering allows differential updates at the cost of additional memory.

Default configuration:

- I2C interface
- Double buffering enabled

---

## Initialization (config)

Initialization is performed using `OLEDDisplay_config()` instead of a constructor.

This function must be called before `OLEDDisplay_init()`.

```c
OLEDDisplay_Config config = {
    // Set parameters
};

OLEDDisplay_config(&config);
OLEDDisplay_init();
```

### Config Parameters

`OLEDDisplay_Config` contains hardware-dependent parameters required for initialization.

The structure definition changes depending on the selected interface (I2C / SPI),
while keeping the same type name and API.

See `OLEDDisplayConfig.h` for full parameter definitions.

Note:

This library does not initialize I2C or SPI drivers.
They must be initialized by the application beforehand using ESP-IDF APIs.

* I2C: `i2c_new_master_bus()`
* SPI: `spi_master_init_driver()`

---

## Basic Usage

```c
// Initialize bus (I2C or SPI)
i2c_new_master_bus(&i2c_conf);
// or
spi_master_init_driver(&spi_conf);
 :
// Configure
OLEDDisplay_config(&config);
// Initialize display
OLEDDisplay_init();
 :
// Draw
OLEDDisplay_drawXXXX(...);
 :
// Update display
OLEDDisplay_display();
```

Drawing operations write to an internal buffer.
`OLEDDisplay_display()` pushes the buffer to the display.

---

## API List

### Initialize

```
OLEDDisplay_config
OLEDDisplay_init
OLEDDisplay_end
OLEDDisplay_allocateBuffer
OLEDDisplay_resetDisplay
```

### Drawing

```
OLEDDisplay_setColor
OLEDDisplay_getColor
OLEDDisplay_setPixel
OLEDDisplay_setPixelColor
OLEDDisplay_clearPixel
OLEDDisplay_drawLine
OLEDDisplay_drawRect
OLEDDisplay_fillRect
OLEDDisplay_drawCircle
OLEDDisplay_drawCircleQuads
OLEDDisplay_fillCircle
OLEDDisplay_drawTriangle
OLEDDisplay_fillTriangle
OLEDDisplay_drawHorizontalLine
OLEDDisplay_drawVerticalLine
OLEDDisplay_drawProgressBar
OLEDDisplay_drawFastImage
OLEDDisplay_drawXbm
OLEDDisplay_drawIco16x16
```

### Text

```
OLEDDisplay_drawString
OLEDDisplay_drawStringf
OLEDDisplay_drawStringMaxWidth
OLEDDisplay_getStringWidth
OLEDDisplay_getStringWidth_len
OLEDDisplay_setTextAlignment
OLEDDisplay_setFont
OLEDDisplay_setFontTableLookupFunction
```

### Display Control

```
OLEDDisplay_displayOn
OLEDDisplay_displayOff
OLEDDisplay_invertDisplay
OLEDDisplay_normalDisplay
OLEDDisplay_setContrast
OLEDDisplay_setBrightness
OLEDDisplay_resetOrientation
OLEDDisplay_flipScreenVertically
OLEDDisplay_mirrorScreen
OLEDDisplay_clear
OLEDDisplay_cls
OLEDDisplay_setLogBuffer
OLEDDisplay_drawLogBuffer
OLEDDisplay_getWidth
OLEDDisplay_getHeight
OLEDDisplay_write_byte
OLEDDisplay_write
OLEDDisplay_display
OLEDDisplay_utf8ascii
```

### Extended

```
OLEDDisplay_getBuffer
OLEDDisplay_drawBuffer
```

---

## UI Module

The UI module has also been ported but is currently untested.
The project builds successfully, but functionality has not been verified.

---

## About the ThingPulse Library

Based on:

[https://github.com/ThingPulse/esp8266-oled-ssd1306](https://github.com/ThingPulse/esp8266-oled-ssd1306)

Refer to the original repository for detailed API behavior.

---

## License / Credits

This project is based on the ThingPulse library.
Licensing follows the original project.
