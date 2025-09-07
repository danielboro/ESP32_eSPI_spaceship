#ifndef ST7789_DRIVER_H
#define ST7789_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"

// Display dimensions
#define ST7789_WIDTH  135
#define ST7789_HEIGHT 240

// ST7789 commands
#define ST7789_NOP     0x00
#define ST7789_SWRESET 0x01
#define ST7789_RDDID   0x04
#define ST7789_RDDST   0x09
#define ST7789_SLPIN   0x10
#define ST7789_SLPOUT  0x11
#define ST7789_PTLON   0x12
#define ST7789_NORON   0x13
#define ST7789_INVOFF  0x20
#define ST7789_INVON   0x21
#define ST7789_DISPOFF 0x28
#define ST7789_DISPON  0x29
#define ST7789_CASET   0x2A
#define ST7789_RASET   0x2B
#define ST7789_RAMWR   0x2C
#define ST7789_RAMRD   0x2E
#define ST7789_PTLAR   0x30
#define ST7789_COLMOD  0x3A
#define ST7789_MADCTL  0x36
#define ST7789_FRMCTR1 0xB1
#define ST7789_FRMCTR2 0xB2
#define ST7789_FRMCTR3 0xB3
#define ST7789_INVCTR  0xB4
#define ST7789_DISSET5 0xB6
#define ST7789_GCTRL   0xB7
#define ST7789_GTADJ   0xB8
#define ST7789_VCOMS   0xBB
#define ST7789_LCMCTRL 0xC0
#define ST7789_IDSET   0xC1
#define ST7789_VDVVRHEN 0xC2
#define ST7789_VRHS    0xC3
#define ST7789_VDVS    0xC4
#define ST7789_VCMOFSET 0xC5
#define ST7789_FRCTRL2 0xC6
#define ST7789_CABCCTRL 0xC7
#define ST7789_REGSEL1 0xC8
#define ST7789_REGSEL2 0xCA
#define ST7789_PWMFRSEL 0xCC
#define ST7789_PWCTRL1 0xD0
#define ST7789_VAPVANEN 0xD2
#define ST7789_CMD2EN  0xDF
#define ST7789_PVGAMCTRL 0xE0
#define ST7789_NVGAMCTRL 0xE1
#define ST7789_DGMLUTR 0xE2
#define ST7789_DGMLUTB 0xE3
#define ST7789_GATECTRL 0xE4
#define ST7789_PWCTRL2 0xE8
#define ST7789_PWCTRL3 0xEA
#define ST7789_PWCTRL6 0xED
#define ST7789_AUTOPWR 0xEF
#define ST7789_PWCTRL7 0xF6
#define ST7789_PWCTRL8 0xF7
#define ST7789_PWCTRL9 0xF8
#define ST7789_PWCTRL10 0xF9

// Color definitions
#define ST7789_BLACK   0x0000
#define ST7789_WHITE   0xFFFF
#define ST7789_RED     0xF800
#define ST7789_GREEN   0x07E0
#define ST7789_BLUE    0x001F
#define ST7789_YELLOW  0xFFE0
#define ST7789_MAGENTA 0xF81F
#define ST7789_CYAN    0x07FF

// Function declarations
esp_err_t st7789_init(spi_device_handle_t spi_device, gpio_num_t dc_pin, gpio_num_t rst_pin, gpio_num_t bl_pin);
void st7789_write_cmd(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint8_t cmd);
void st7789_write_data(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint8_t data);
void st7789_write_data_buffer(spi_device_handle_t spi_device, gpio_num_t dc_pin, const uint8_t *data, size_t len);
void st7789_set_window(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void st7789_draw_pixel(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t x, uint16_t y, uint16_t color);
void st7789_fill_rect(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void st7789_fill_screen(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t color);
void st7789_set_backlight(gpio_num_t bl_pin, bool on);

#endif // ST7789_DRIVER_H
