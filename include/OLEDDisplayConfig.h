#ifndef _OLEDDISPLAY_CONFIG_H_
#define _OLEDDISPLAY_CONFIG_H_

/**
 * @file OLEDDisplayConfig.h
 * @brief OLEDDisplay configuration structure
 *
 * This header defines the configuration structure used by OLEDDisplay_config().
 *
 * The configuration depends on the selected interface (I2C / SPI),
 * which is determined by Kconfig at build time.
 *
 * Note:
 * - This library does NOT initialize I2C or SPI drivers.
 * - The application must initialize the bus before calling OLEDDisplay_config().
 */

#if CONFIG_OLED_BUS_I2C
#include "driver/i2c_master.h"
#elif CONFIG_OLED_BUS_SPI
#include "driver/spi_master.h"
#endif

/**
 * @brief Configuration structure for I2C interface
 */
typedef struct {

#if CONFIG_OLED_BUS_I2C
  struct {
    /**
     * @brief I2C bus handle (initialized by application)
     */
    i2c_master_bus_handle_t bus;

    /**
     * @brief I2C clock speed in Hz
     *
     * Set to 0 to use default configuration.(400kHz)
     */
    uint32_t speed_hz;

    /**
     * @brief I2C device address
     *
     * Typical values:
     * - 0x3C (most common)
     * - 0x3D
     *
     * Set to -1 to use default.
     */
    int8_t address;
  } i2c;
#elif CONFIG_OLED_BUS_SPI
  struct {
    /**
     * @brief SPI host (e.g. SPI2_HOST)
     */
    spi_host_device_t host_id;

    /**
     * @brief SPI clock speed in Hz
     * Set to 0 to use default configuration.(8MHz)
     */
    int speed_hz;

    /**
     * @brief Chip Select (CS) pin
     */
    int8_t cs_pin;

    /**
     * @brief Data/Command (DC) pin
     */
    int8_t dc_pin;
  } spi;
#endif

  /**
   * @brief Reset pin number
   *
   * Set to -1 if not used.
   */
  int8_t rst_pin;

  /**
   * @brief Display geometry (resolution)
   *
   * Examples:
   * - GEOMETRY_128_64
   * - GEOMETRY_128_32
   */
  OLEDDISPLAY_GEOMETRY_t geometry;

} oled_config_t;

/**
 * @brief Default configuration initializer
 */
#if CONFIG_OLED_BUS_I2C
#define OLED_CONFIG_DEFAULT() { \
  .i2c.bus = NULL, \
  .i2c.speed_hz = 0, \
  .i2c.address = -1, \
  .rst_pin = -1, \
  .geometry = GEOMETRY_128_64 \
}
#elif CONFIG_OLED_BUS_SPI
#define OLED_CONFIG_DEFAULT() { \
  .spi.host_id = 0, \
  .spi.speed_hz = 0, \
  .spi.cs_pin = -1, \
  .spi.dc_pin = -1, \
  .rst_pin = -1, \
  .geometry = GEOMETRY_128_64 \
}
#endif

/**
 * @brief Configure OLED display
 *
 * This function initializes internal state using the provided configuration.
 * Must be called before OLEDDisplay_init().
 *
 * @param conf Pointer to configuration structure
 * @return OLED handle
 */
oled_handle_t OLEDDisplay_config(const oled_config_t *conf);

#endif