set(srcs
    "src/OLEDDisplayUi.c"
    "src/OLEDDisplay.c"
    "src/OLEDDisplay.c"
    "src/OLEDDisplayFonts.c"
)

if(CONFIG_OLED_PANEL_SSD1306)

  if(CONFIG_OLED_BUS_I2C)
    list(APPEND srcs "src/SSD1306I2C.c")
  endif()

  if(CONFIG_OLED_BUS_SPI)
    list(APPEND srcs "src/SSD1306SPI.c")
  endif()

endif()

idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS include
    REQUIRES freertos driver esp_timer
)
