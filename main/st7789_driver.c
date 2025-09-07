#include "st7789_driver.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ST7789";

esp_err_t st7789_init(spi_device_handle_t spi_device, gpio_num_t dc_pin, gpio_num_t rst_pin, gpio_num_t bl_pin) {
    ESP_LOGI(TAG, "Initializing ST7789 display");
    
    // Reset display
    gpio_set_level(rst_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(rst_pin, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Software reset
    st7789_write_cmd(spi_device, dc_pin, ST7789_SWRESET);
    vTaskDelay(pdMS_TO_TICKS(150));
    
    // Sleep out
    st7789_write_cmd(spi_device, dc_pin, ST7789_SLPOUT);
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // Color mode - 16-bit color
    st7789_write_cmd(spi_device, dc_pin, ST7789_COLMOD);
    st7789_write_data(spi_device, dc_pin, 0x55);
    
    // Memory data access control
    st7789_write_cmd(spi_device, dc_pin, ST7789_MADCTL);
    st7789_write_data(spi_device, dc_pin, 0x00);
    
    // Column address set
    st7789_write_cmd(spi_device, dc_pin, ST7789_CASET);
    st7789_write_data(spi_device, dc_pin, 0x00);
    st7789_write_data(spi_device, dc_pin, 0x00);
    st7789_write_data(spi_device, dc_pin, 0x00);
    st7789_write_data(spi_device, dc_pin, 0x7F);
    
    // Row address set
    st7789_write_cmd(spi_device, dc_pin, ST7789_RASET);
    st7789_write_data(spi_device, dc_pin, 0x00);
    st7789_write_data(spi_device, dc_pin, 0x00);
    st7789_write_data(spi_device, dc_pin, 0x00);
    st7789_write_data(spi_device, dc_pin, 0x9F);
    
    // Normal display on
    st7789_write_cmd(spi_device, dc_pin, ST7789_NORON);
    vTaskDelay(pdMS_TO_TICKS(10));
    
    // Display on
    st7789_write_cmd(spi_device, dc_pin, ST7789_DISPON);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Set backlight on
    st7789_set_backlight(bl_pin, true);
    
    ESP_LOGI(TAG, "ST7789 display initialized successfully");
    return ESP_OK;
}

void st7789_write_cmd(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint8_t cmd) {
    gpio_set_level(dc_pin, 0);  // Command mode
    
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &cmd,
        .rx_buffer = NULL,
    };
    
    esp_err_t ret = spi_device_transmit(spi_device, &t);
    assert(ret == ESP_OK);
}

void st7789_write_data(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint8_t data) {
    gpio_set_level(dc_pin, 1);  // Data mode
    
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &data,
        .rx_buffer = NULL,
    };
    
    esp_err_t ret = spi_device_transmit(spi_device, &t);
    assert(ret == ESP_OK);
}

void st7789_write_data_buffer(spi_device_handle_t spi_device, gpio_num_t dc_pin, const uint8_t *data, size_t len) {
    gpio_set_level(dc_pin, 1);  // Data mode
    
    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data,
        .rx_buffer = NULL,
    };
    
    esp_err_t ret = spi_device_transmit(spi_device, &t);
    assert(ret == ESP_OK);
}

void st7789_set_window(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2) {
    // Column address set
    st7789_write_cmd(spi_device, dc_pin, ST7789_CASET);
    st7789_write_data(spi_device, dc_pin, (x1 >> 8) & 0xFF);
    st7789_write_data(spi_device, dc_pin, x1 & 0xFF);
    st7789_write_data(spi_device, dc_pin, (x2 >> 8) & 0xFF);
    st7789_write_data(spi_device, dc_pin, x2 & 0xFF);
    
    // Row address set
    st7789_write_cmd(spi_device, dc_pin, ST7789_RASET);
    st7789_write_data(spi_device, dc_pin, (y1 >> 8) & 0xFF);
    st7789_write_data(spi_device, dc_pin, y1 & 0xFF);
    st7789_write_data(spi_device, dc_pin, (y2 >> 8) & 0xFF);
    st7789_write_data(spi_device, dc_pin, y2 & 0xFF);
    
    // Memory write
    st7789_write_cmd(spi_device, dc_pin, ST7789_RAMWR);
}

void st7789_draw_pixel(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t x, uint16_t y, uint16_t color) {
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT) return;
    
    st7789_set_window(spi_device, dc_pin, x, y, x, y);
    
    uint8_t color_data[2] = {
        (color >> 8) & 0xFF,
        color & 0xFF
    };
    
    st7789_write_data_buffer(spi_device, dc_pin, color_data, 2);
}

void st7789_fill_rect(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT) return;
    
    uint16_t x2 = x + w - 1;
    uint16_t y2 = y + h - 1;
    
    if (x2 >= ST7789_WIDTH) x2 = ST7789_WIDTH - 1;
    if (y2 >= ST7789_HEIGHT) y2 = ST7789_HEIGHT - 1;
    
    st7789_set_window(spi_device, dc_pin, x, y, x2, y2);
    
    uint8_t color_data[2] = {
        (color >> 8) & 0xFF,
        color & 0xFF
    };
    
    size_t pixel_count = (x2 - x + 1) * (y2 - y + 1);
    size_t buffer_size = pixel_count * 2;
    
    // Allocate buffer for pixel data
    uint8_t *pixel_buffer = malloc(buffer_size);
    if (pixel_buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate pixel buffer");
        return;
    }
    
    // Fill buffer with color data
    for (size_t i = 0; i < pixel_count; i++) {
        pixel_buffer[i * 2] = color_data[0];
        pixel_buffer[i * 2 + 1] = color_data[1];
    }
    
    st7789_write_data_buffer(spi_device, dc_pin, pixel_buffer, buffer_size);
    free(pixel_buffer);
}

void st7789_fill_screen(spi_device_handle_t spi_device, gpio_num_t dc_pin, uint16_t color) {
    st7789_fill_rect(spi_device, dc_pin, 0, 0, ST7789_WIDTH, ST7789_HEIGHT, color);
}

void st7789_set_backlight(gpio_num_t bl_pin, bool on) {
    gpio_set_level(bl_pin, on ? 1 : 0);
}
