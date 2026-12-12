// LovyanGFX setup for the LCDWIKI / Hosyond 2.8" ESP32-S3 board (ES3C28P).
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "config.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 panel;
  lgfx::Bus_SPI bus;
  lgfx::Light_PWM light;
#if TOUCH_ENABLED
  lgfx::Touch_FT5x06 touch;
#endif
 public:
  explicit LGFX(bool invert) {
    {
      auto c = bus.config();
      c.spi_host = SPI2_HOST;
      c.spi_mode = 0;
      c.freq_write = LCD_SPI_HZ;
      c.freq_read = 16000000;
      c.spi_3wire = false;
      c.use_lock = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = PIN_LCD_SCLK;
      c.pin_mosi = PIN_LCD_MOSI;
      c.pin_miso = PIN_LCD_MISO;
      c.pin_dc = PIN_LCD_DC;
      bus.config(c);
      panel.setBus(&bus);
    }
    {
      auto c = panel.config();
      c.pin_cs = PIN_LCD_CS;
      c.pin_rst = -1;  // the panel reset is tied to the chip's EN pin
      c.pin_busy = -1;
      c.panel_width = 240;
      c.panel_height = 320;
      c.memory_width = 240;
      c.memory_height = 320;
      c.offset_x = 0;
      c.offset_y = 0;
      c.offset_rotation = 0;
      c.readable = true;
      c.invert = invert;
      c.rgb_order = LCD_RGB_ORDER;
      c.dlen_16bit = false;
      c.bus_shared = false;
      panel.config(c);
    }
    {
      auto c = light.config();
      c.pin_bl = PIN_LCD_BL;
      c.invert = false;
      c.freq = 12000;
      c.pwm_channel = 7;
      light.config(c);
      panel.setLight(&light);
    }
#if TOUCH_ENABLED
    {
      auto c = touch.config();
      c.x_min = 0;
      c.x_max = 239;
      c.y_min = 0;
      c.y_max = 319;
      c.pin_int = PIN_TP_INT;
      c.pin_rst = PIN_TP_RST;
      c.bus_shared = false;
      c.offset_rotation = 0;
      c.i2c_port = 0;
      c.i2c_addr = 0x38;
      c.pin_sda = PIN_TP_SDA;
      c.pin_scl = PIN_TP_SCL;
      c.freq = 400000;
      touch.config(c);
      panel.setTouch(&touch);
    }
#endif
    setPanel(&panel);
  }
};
