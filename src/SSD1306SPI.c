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

#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "OLEDDisplay_def.h"

#define OLED_SPI_SPEED_HZ     8 * 1000 * 1000 // 8MHz
#define OLED_SPI_MODE         0               // Mode 0
#define OLED_SPI_QUEUE_SIZE   1

typedef struct {
  spi_host_device_t  host_id;
  spi_device_handle_t  dev;
  int        speed_hz;
  int8_t     cs_pin;
  int8_t     dc_pin;
  int8_t     rst_pin;
} oled_spi_info_t;

static oled_spi_info_t oled_spi_info = {0};

static void ssd1306_spi_end(void);
static void ssd1306_spi_reset(void);
static void ssd1306_spi_display(void);
static void ssd1306_spi_send_command(uint8_t command);
static bool ssd1306_spi_connect(void) ;
static void ssd1306_i2c_reset(void);

static inline void oled_spi_dc_command(void) { gpio_set_level((gpio_num_t)oled_spi_info.dc_pin, 0); }
static inline void oled_spi_dc_data(void) { gpio_set_level((gpio_num_t)oled_spi_info.dc_pin, 1); }

// Configure SSD1306 SPI interface
oled_handle_t OLEDDisplay_config(const oled_config_t *conf) {

  oled_spi_info.host_id = conf->spi.host_id;
  oled_spi_info.dev = NULL;
  oled_spi_info.speed_hz = conf->spi.speed_hz > 0 ? conf->spi.speed_hz : OLED_SPI_SPEED_HZ;
  oled_spi_info.cs_pin = conf->spi.cs_pin;
  oled_spi_info.dc_pin = conf->spi.dc_pin;
  oled_spi_info.rst_pin = conf->rst_pin;
  oled.geometry = conf->geometry;
  oled.driver_ctx = &oled_spi_info;
  oled.BufferOffset = 0;
  oled.end_impl = ssd1306_spi_end;
  oled.display_impl = ssd1306_spi_display;
  oled.connect_impl = ssd1306_spi_connect;
  oled.reset_impl = ssd1306_spi_reset;
  oled.send_command_impl = ssd1306_spi_send_command;

  OLEDDisplay_configInternal();

  return &oled;
}

static void ssd1306_spi_end(void) {

  spi_bus_remove_device(oled_spi_info.dev);
  oled_spi_info.dev = NULL;
}

static void ssd1306_spi_reset(void) {

  if (oled_spi_info.rst_pin < 0) return;
  gpio_num_t rst = (gpio_num_t)oled_spi_info.rst_pin;

  gpio_reset_pin(rst);
  gpio_set_direction(rst, GPIO_MODE_OUTPUT);
  gpio_set_level(rst, 0);
  vTaskDelay(pdMS_TO_TICKS(20));
  gpio_set_level(rst, 1);
  vTaskDelay(pdMS_TO_TICKS(20));
}

static bool ssd1306_spi_connect(void) {

  if (oled_spi_info.dev) {
    return false;
  }
  spi_device_interface_config_t devcfg = {
    .clock_speed_hz = oled_spi_info.speed_hz,
    .mode = OLED_SPI_MODE,
    .spics_io_num = oled_spi_info.cs_pin,
    .queue_size = OLED_SPI_QUEUE_SIZE,
    .flags = SPI_DEVICE_NO_DUMMY,
  };
  esp_err_t ret = spi_bus_add_device(oled_spi_info.host_id, &devcfg, &oled_spi_info.dev);
  if (ret != ESP_OK) {
    return false;
  }

  gpio_reset_pin((gpio_num_t)oled_spi_info.dc_pin);
  gpio_set_direction((gpio_num_t)oled_spi_info.dc_pin, GPIO_MODE_OUTPUT);
  oled_spi_dc_command();

  return true;
}

static void ssd1306_spi_send_data(const uint8_t *data, size_t len) {

    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data,
        .rx_buffer = NULL,
    };
    spi_device_transmit(oled_spi_info.dev, &t);
}

static void ssd1306_spi_send_command(uint8_t command) {

  oled_spi_dc_command();
  ssd1306_spi_send_data(&command, 1);
}

static void ssd1306_spi_display() {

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

    ssd1306_spi_send_command(COLUMNADDR);
    ssd1306_spi_send_command(x_offset + minBoundX);	// column start address (0 = reset)
    ssd1306_spi_send_command(x_offset + maxBoundX);	// column end address (127 = reset)

    ssd1306_spi_send_command(PAGEADDR);
    ssd1306_spi_send_command(minBoundY);				// page start address
    ssd1306_spi_send_command(maxBoundY);				// page end address

    for (y = minBoundY; y <= maxBoundY; y++) {
      uint8_t *start = &oled.buffer[(minBoundX + y * OLEDDisplay_width())];

      oled_spi_dc_data();
      ssd1306_spi_send_data(start, (maxBoundX-minBoundX) + 1);
    //    yield();
    }
#else

    ssd1306_spi_send_command(COLUMNADDR);
    ssd1306_spi_send_command(x_offset);						// column start address (0 = reset)
    ssd1306_spi_send_command(x_offset + (OLEDDisplay_width() - 1));// column end address (127 = reset)

    ssd1306_spi_send_command(PAGEADDR);
    ssd1306_spi_send_command(0x0);							// page start address (0 = reset)
    ssd1306_spi_send_command((OLEDDisplay_height() / 8) - 1);// page end address

    oled_spi_dc_data();
    ssd1306_spi_send_data(oled.buffer, oled.displayBufferSize);
#endif
}
