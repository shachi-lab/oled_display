/*
 * OLEDDisplay (ESP-IDF port)
 *
 * Simple SSD1306 display driver.
 * Based on ThingPulse OLED library.
 *
 * Ported and modified for ESP-IDF by Shachi-lab
 * This version removes C++ class structure and
 * provides a C-style interface for ESP-IDF.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "OLEDDisplay_def.h"

#define OLED_I2C_ADDR         0x3C
#define OLED_I2C_SPEED_HZ     400000
#define OLED_I2C_WAIT_US      0
#define OLED_I2C_TIMEOUT_MS   100

#define OLED_CMD_PREFIX       0x00
#define OLED_DATA_PREFIX      0x40

typedef struct {
  i2c_master_bus_handle_t  bus;
  i2c_master_dev_handle_t  dev;
  uint32_t   speed_hz;
  int8_t     address;
  int8_t     rst_pin;
} oled_i2c_info_t;

static oled_i2c_info_t oled_i2c_info = {0};

static void ssd1306_i2c_end(void);
static void ssd1306_i2c_reset(void);
static void ssd1306_i2c_display(void);
static void ssd1306_i2c_send_command(uint8_t command);
static bool ssd1306_i2c_connect(void) ;
static void ssd1306_i2c_reset(void);

// Configure SSD1306 I2C interface
oled_handle_t OLEDDisplay_config(const oled_config_t *conf) {

  oled_i2c_info.bus = conf->i2c.bus;
  oled_i2c_info.dev = NULL;
  oled_i2c_info.speed_hz = conf->i2c.speed_hz > 0 ? conf->i2c.speed_hz : OLED_I2C_SPEED_HZ;
  oled_i2c_info.address = conf->i2c.address < 0 ? OLED_I2C_ADDR : conf->i2c.address;
  oled_i2c_info.rst_pin = conf->rst_pin;
  oled.geometry = conf->geometry;
  oled.driver_ctx = &oled_i2c_info;
  oled.BufferOffset = 1;
  oled.end_impl = ssd1306_i2c_end;
  oled.display_impl = ssd1306_i2c_display;
  oled.connect_impl = ssd1306_i2c_connect;
  oled.reset_impl = ssd1306_i2c_reset;
  oled.send_command_impl = ssd1306_i2c_send_command;

  OLEDDisplay_configInternal();

  return &oled;
}

static void ssd1306_i2c_end(void) {
  i2c_master_bus_rm_device(oled_i2c_info.dev);
  oled_i2c_info.dev = NULL;
}

static void ssd1306_i2c_reset(void) {

  if (oled_i2c_info.rst_pin < 0) return;
  gpio_num_t rst = (gpio_num_t)oled_i2c_info.rst_pin;

  gpio_reset_pin(rst);
  gpio_set_direction(rst, GPIO_MODE_OUTPUT);
  gpio_set_level(rst, 0);
  vTaskDelay(pdMS_TO_TICKS(20));
  gpio_set_level(rst, 1);
  vTaskDelay(pdMS_TO_TICKS(20));
}

static bool ssd1306_i2c_connect(void) {

  if (oled_i2c_info.bus == NULL) {
    return false;
  }
  if (oled_i2c_info.dev != NULL) {
    return false;
  }

  i2c_device_config_t dev_cfg = {
    .dev_addr_length = I2C_ADDR_BIT_LEN_7,
    .device_address = oled_i2c_info.address,
    .scl_speed_hz = oled_i2c_info.speed_hz,
    .scl_wait_us = OLED_I2C_WAIT_US,
  };
  esp_err_t ret = i2c_master_bus_add_device(oled_i2c_info.bus, &dev_cfg, &oled_i2c_info.dev);
  if (ret != ESP_OK) {
    return false;
  }
  return true;
}

static void ssd1306_i2c_send_data(const uint8_t *data, size_t len) {

  i2c_master_transmit(oled_i2c_info.dev, data, len, OLED_I2C_TIMEOUT_MS);
}

void OLED_SET_BUFF(uint8_t *data, size_t len)
{
  memcpy(oled.buffer, data, len);
}


static void ssd1306_i2c_send_command(uint8_t command) {

  uint8_t buf[2];   
  buf[0] = OLED_CMD_PREFIX;
  buf[1] = command;
  ssd1306_i2c_send_data(buf, sizeof(buf));
}

static void ssd1306_i2c_display() {

  const int x_offset = (128 - OLEDDisplay_width()) / 2;

#if CONFIG_OLED_USE_DOUBLE_BUFFER

    uint8_t minBoundY = UINT8_MAX;
    uint8_t maxBoundY = 0;
    uint8_t minBoundX = UINT8_MAX;
    uint8_t maxBoundX = 0;
    uint8_t x, y;

    // Calculate the Y bounding box of changes
    // and copy buffer[pos] to buffer_back[pos];
    for (y = 0; y < (OLEDDisplay_height() / 8); y++) {
      for (x = 0; x < OLEDDisplay_width(); x++) {
        uint16_t pos = x + y * OLEDDisplay_width();
        if (oled.buffer[pos] != oled.buffer_back[pos]) {
          minBoundY = min(minBoundY, y);
          maxBoundY = max(maxBoundY, y);
          minBoundX = min(minBoundX, x);
          maxBoundX = max(maxBoundX, x);
        }
        oled.buffer_back[pos] = oled.buffer[pos];
      }
    }

    // If the minBoundY wasn't updated
    // we can savely assume that buffer_back[pos] == buffer[pos]
    // holdes true for all values of pos

    if (minBoundY == UINT8_MAX) return;

    ssd1306_i2c_send_command(COLUMNADDR);
    ssd1306_i2c_send_command(x_offset + minBoundX);	// column start address (0 = reset)
    ssd1306_i2c_send_command(x_offset + maxBoundX);	// column end address (127 = reset)

    ssd1306_i2c_send_command(PAGEADDR);
    ssd1306_i2c_send_command(minBoundY);				// page start address
    ssd1306_i2c_send_command(maxBoundY);				// page end address

    for (y = minBoundY; y <= maxBoundY; y++) {
      uint8_t *start = &oled.buffer[(minBoundX + y * OLEDDisplay_width())-1];
      uint8_t save = *start;
      
      *start = OLED_DATA_PREFIX; // control
      ssd1306_i2c_send_data(start, (maxBoundX-minBoundX) + 1 + 1);
      *start = save;
    //    yield();
    }
#else

    ssd1306_i2c_send_command(COLUMNADDR);
    ssd1306_i2c_send_command(x_offset);						// column start address (0 = reset)
    ssd1306_i2c_send_command(x_offset + (OLEDDisplay_width() - 1));// column end address (127 = reset)

    ssd1306_i2c_send_command(PAGEADDR);
    ssd1306_i2c_send_command(0x0);							// page start address (0 = reset)
    ssd1306_i2c_send_command((OLEDDisplay_height() / 8) - 1);// page end address

    oled.buffer[-1] = OLED_DATA_PREFIX; // control
    ssd1306_i2c_send_data((uint8_t *)&oled.buffer[-1], oled.displayBufferSize + 1);
#endif
}
