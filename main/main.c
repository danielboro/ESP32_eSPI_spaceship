#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "st7789_driver.h"

static const char *TAG = "SPACESHIP_GAME";

// SPI configuration for ST7789 display
#define SPI_HOST_ID    SPI2_HOST
#define PIN_NUM_MISO   -1
#define PIN_NUM_MOSI   19
#define PIN_NUM_CLK    18
#define PIN_NUM_CS     5
#define PIN_NUM_DC     16
#define PIN_NUM_RST    23
#define PIN_NUM_BCKL   4

// Button pins
#define BUTTON_1       35
#define BUTTON_2       0

// Game variables
static unsigned long offsetM = 0;
static unsigned long offsetT = 0;
static unsigned long offsetF = 0;
static unsigned long offsetB = 0;
static unsigned long offsetA = 0;
static unsigned long offsetAF = 0;
static unsigned long offsetAB = 0;
static unsigned long offsetS = 0;

static int threshold = 40;
static bool startPrinted = false;
static bool beginGame = false;
static bool beginGame2 = true;
static bool play = false;
static int score = 0;
static int scoreInc = 10;
static int level = 1;

// Player variables
static int shipX = 50;
static int shipY = 200;
static int oldShipX = 0;
static int oldShipY = 0;
static int changeShipX = 0;
static int changeShipY = 0;
static int shipSpeed = 50;
static bool doSplode = false;
static bool fire = true;

static int fFireX[5] = {0, 0, 0, 0, 0};
static int fFireY[5] = {0, 0, 0, 0, 0};
static int fFireAge[5] = {0, 0, 0, 0, 0};

// Alien variables
#define numberOfalien 9
static bool alienLive[numberOfalien];
static int alienLiveCount = numberOfalien;
static int alienX = 7;
static int alienY = 25;
static int oldAlienX = 7;
static int oldAlienY = 25;
static int changeAlienX = 6;
static int changeAlienY = 0;
static int alienSpeed = 200;
static int oldAlienSpeed;

static int aFireX[5];
static int aFireY[5];
static bool aFireAge[5];
static int chanceOfFire = 2;

// Use ST7789 color definitions
#define TFT_BLACK    ST7789_BLACK
#define TFT_WHITE    ST7789_WHITE
#define TFT_RED      ST7789_RED
#define TFT_GREEN    ST7789_GREEN
#define TFT_BLUE     ST7789_BLUE
#define TFT_YELLOW   ST7789_YELLOW
#define TFT_MAGENTA  ST7789_MAGENTA
#define TFT_CYAN     ST7789_CYAN

// Bitmap data
const int shipImgW = 14;
const int shipImgH = 16;
const char shipImg[] = "ZZZZZZWWZZZZZZZZZZZYWWYZZZZZZZZZZWWWWZZZZZZZZZZWWWWZZZZZZZZZWWWWWWZZZZZZZZWWWWWWZZZZZYZZWWWWWWZZYZZYZZWWWWWWZZYZWWZZWWBBWWZZWWWWZZWBBBBWZZWWWWZWWBBBBWWZWWWWZWWWWWWWWZWWWWWWWWWWWWWWWWWRWWWWWWWWWWRWZZWWWWWWWWWWZZZZZWRRWWRRWZZZ";

const int flamesImgW = 12;
const int flamesImgH = 6;
const char flamesImg[] = "RZZZZZZZZZZRRZRYYRRYYRZRRZRYYRRYYRZRZZRYRZZRYRZZZZZRZZZZRZZZZZZRZZZZRZZZ";

const int alienImgW = 14;
const int alienImgH = 11;
const char alienImg[] = "GGGZZZZZZZZGGGZZZGZZZZZZGZZZZZGGGGGGGGGGZZZGGGGGGGGGGGGZGGGZGGGGGGZGGGGGGZZGGGGZZGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGZZZGGZZGGZZZGZGGZGGZZGGZGGZZZZZZGZZGZZZZZ";

const int splodedImgW = 14;
const int splodedImgH = 16;
const char splodedImg[] = "ZZZZZZWWZZZZZZZZZZRYWWYRZZZYZZZRRWWRRRRZRWYZRRRRRYYRRRZWYZRYRYYRYYRRRZWWRYYYRYYYYYRZWWRYYRYRYYYYRRWWRYYYRWRYBRRZRRRYRRWWWRYRWZZRYYRRBBWRYRWWZZRYYBBBRRYBWWRZZRYYYRRYYZZWZRRWRYYRBYRZZWZZRYBRYYYYYRRZZRWWYYYWWRRRZZZZWRRWWRRRWZZZ";

// SPI and display variables
static spi_device_handle_t spi_device;
static QueueHandle_t button_queue;

// Function declarations
void display_init(void);
void display_fill_screen(uint16_t color);
void display_draw_pixel(int x, int y, uint16_t color);
void display_fill_rect(int x, int y, int w, int h, uint16_t color);
void display_set_cursor(int x, int y);
void display_print_text(const char* text, uint16_t color, int size);
void draw_bitmap(const char img[], int imgW, int imgH, int x, int y, int scale);
void gpio_init(void);
void game_init(void);
void game_loop(void);
void move_ship(void);
void fire_da_lazer(void);
void keep_firin_da_lazer(int bulletNo);
void stop_firin_da_lazer(int bulletNo);
void move_aliens(void);
bool alien_shot(int num);
bool on_player(int num);
bool exceed_boundary(int num);
int find_alien_x(int num);
int find_alien_y(int num);
int find_old_alien_x(int num);
int find_old_alien_y(int num);
void game_over(void);
void draw_score(bool win);
void level_up(void);
void button_task(void *pvParameters);
void IRAM_ATTR button_isr_handler(void* arg);

// Display functions
void display_init(void) {
    esp_err_t ret;
    
    // Configure SPI bus
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = ST7789_WIDTH * ST7789_HEIGHT * 2
    };
    
    ret = spi_bus_initialize(SPI_HOST_ID, &buscfg, SPI_DMA_CH_AUTO);
    ESP_ERROR_CHECK(ret);
    
    // Configure SPI device
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 26 * 1000 * 1000,  // 26 MHz
        .mode = 0,
        .spics_io_num = PIN_NUM_CS,
        .queue_size = 7,
        .pre_cb = NULL,
        .post_cb = NULL,
    };
    
    ret = spi_bus_add_device(SPI_HOST_ID, &devcfg, &spi_device);
    ESP_ERROR_CHECK(ret);
    
    // Configure GPIO pins
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << PIN_NUM_DC) | (1ULL << PIN_NUM_RST) | (1ULL << PIN_NUM_BCKL);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    gpio_config(&io_conf);
    
    // Initialize ST7789 display
    ret = st7789_init(spi_device, PIN_NUM_DC, PIN_NUM_RST, PIN_NUM_BCKL);
    ESP_ERROR_CHECK(ret);
    
    ESP_LOGI(TAG, "Display initialized");
}

void display_fill_screen(uint16_t color) {
    st7789_fill_screen(spi_device, PIN_NUM_DC, color);
}

void display_draw_pixel(int x, int y, uint16_t color) {
    st7789_draw_pixel(spi_device, PIN_NUM_DC, x, y, color);
}

void display_fill_rect(int x, int y, int w, int h, uint16_t color) {
    st7789_fill_rect(spi_device, PIN_NUM_DC, x, y, w, h, color);
}

static int cursor_x = 0;
static int cursor_y = 0;

void display_set_cursor(int x, int y) {
    cursor_x = x;
    cursor_y = y;
}

void display_print_text(const char* text, uint16_t color, int size) {
    // Simple text rendering - draw each character as a rectangle
    // This is a very basic implementation
    int char_width = 6 * size;
    int char_height = 8 * size;
    
    for (int i = 0; text[i] != '\0'; i++) {
        // Draw a simple rectangle for each character
        display_fill_rect(cursor_x + i * char_width, cursor_y, char_width - 1, char_height, color);
    }
}

void draw_bitmap(const char img[], int imgW, int imgH, int x, int y, int scale) {
    uint16_t cellColor;
    char curPix;
    cellColor = TFT_BLACK;
    for (int i = 0; i < imgW * imgH; i++) {
        curPix = img[i];
        
        if (curPix == 'W') {
            cellColor = TFT_WHITE;
        } else if (curPix == 'Y') {
            cellColor = TFT_YELLOW;
        } else if (curPix == 'B') {
            cellColor = TFT_BLUE;
        } else if (curPix == 'R') {
            cellColor = TFT_RED;
        } else if (curPix == 'G') {
            cellColor = 0x5E85;  // Custom green color
        }
        
        if (curPix != 'Z' && scale == 1) {
            display_draw_pixel(x + i % imgW, y + i / imgW, cellColor);
        } else if (curPix != 'Z' && scale > 1) {
            display_fill_rect(x + scale * (i % imgW), y + scale * (i / imgW), scale, scale, cellColor);
        }
    }
}

void gpio_init(void) {
    // Configure button GPIOs
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_NEGEDGE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << BUTTON_1) | (1ULL << BUTTON_2);
    io_conf.pull_up_en = 1;
    io_conf.pull_down_en = 0;
    gpio_config(&io_conf);
    
    // Install GPIO ISR service
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_1, button_isr_handler, (void*) BUTTON_1);
    gpio_isr_handler_add(BUTTON_2, button_isr_handler, (void*) BUTTON_2);
    
    // Create button queue
    button_queue = xQueueCreate(10, sizeof(int));
}

void IRAM_ATTR button_isr_handler(void* arg) {
    int button = (int) arg;
    xQueueSendFromISR(button_queue, &button, NULL);
}

void game_init(void) {
    memset(alienLive, true, numberOfalien);
    memset(aFireX, 0, 5);
    memset(aFireY, 0, 5);
    memset(aFireAge, 0, 5);
    
    display_fill_screen(TFT_BLACK);
    display_set_cursor(5, 120);
    display_print_text(">START<", 0x5E85, 3);
    
    // Initialize random seed
    srand(esp_timer_get_time());
}

void game_loop(void) {
    // Start Screen
    if (esp_timer_get_time() / 1000 - offsetS >= 900 && !beginGame) {
        if (!startPrinted) {
            display_set_cursor(5, 120);
            display_print_text(">START<", 0x5E85, 3);
            startPrinted = true;
            offsetS = esp_timer_get_time() / 1000;
        } else {
            display_fill_rect(5, 120, 200, 32, TFT_BLACK);
            startPrinted = false;
            offsetS = esp_timer_get_time() / 1000;
        }
    }
    
    if (beginGame && beginGame2) {
        display_fill_rect(5, 120, 200, 32, TFT_BLACK);
        beginGame2 = false;
        play = true;
    }
    
    // Player
    if (esp_timer_get_time() / 1000 - offsetM >= shipSpeed && play) {
        move_ship();
        offsetM = esp_timer_get_time() / 1000;
    }
    
    if (oldShipX != shipX || oldShipY != shipY) {
        display_fill_rect(oldShipX, oldShipY, 28, 44, TFT_BLACK);
        oldShipX = shipX;
        oldShipY = shipY;
        draw_bitmap(shipImg, shipImgW, shipImgH, shipX, shipY, 2);
    }
    
    if (fire && play) {
        fire_da_lazer();
    }
    
    if (esp_timer_get_time() / 1000 - offsetB >= 50) {
        for (int i = 0; i < 5; i++) {
            if (fFireAge[i] < 20 && fFireAge[i] > 0) {
                keep_firin_da_lazer(i);
            }
            if (fFireAge[i] == 20) {
                stop_firin_da_lazer(i);
            }
        }
        offsetB = esp_timer_get_time() / 1000;
    }
    
    if (esp_timer_get_time() / 1000 - offsetT > 50) {
        changeShipX = 0;
        changeShipY = 0;
    }
    
    // Aliens
    if (esp_timer_get_time() / 1000 - offsetA >= alienSpeed && play) {
        move_aliens();
        offsetA = esp_timer_get_time() / 1000;
    }
    
    if (find_alien_x(5) >= 105) {
        changeAlienX = -3;
        changeAlienY = 3;
    }
    if (alienX <= 6) {
        changeAlienX = 3;
        changeAlienY = 3;
    }
    
    alienLiveCount = 0;
    for (int i = 0; i < numberOfalien; i++) {
        if (alienLive[i]) {
            alienLiveCount += 1;
            if (alien_shot(i)) {
                display_fill_rect(find_old_alien_x(i), find_old_alien_y(i), 28, 22, TFT_BLACK);
                alienLiveCount -= 1;
                alienLive[i] = false;
                score += scoreInc;
            }
            if (on_player(i) || exceed_boundary(i)) {
                game_over();
            }
        }
    }
    
    if (alienLiveCount == 1) {
        oldAlienSpeed = alienSpeed;
        if (alienSpeed > 50) {
            alienSpeed -= 10;
        } else {
            alienSpeed = 20;
        }
    }
    
    if (alienLiveCount == 0) {
        level_up();
    }
}

void move_ship(void) {
    if (shipX + changeShipX < 288 && shipX + changeShipX > 6 && changeShipX != 0) {
        shipX += changeShipX;
    }
    if (shipY + changeShipY > 24 && shipY + changeShipY < 192 && changeShipY != 0) {
        shipY += changeShipY;
    }
    if (oldShipX != shipX || oldShipY != shipY) {
        display_fill_rect(oldShipX, oldShipY, 28, 44, TFT_BLACK);
        oldShipX = shipX;
        oldShipY = shipY;
        draw_bitmap(shipImg, shipImgW, shipImgH, shipX, shipY, 2);
    }
}

void fire_da_lazer(void) {
    int bulletNo = -1;
    for (int i = 0; i < 4; i++) {
        if (fFireAge[i] == 0) {
            bulletNo = i;
        }
    }
    if (bulletNo != -1) {
        fFireAge[bulletNo] = 1;
        fFireX[bulletNo] = shipX + 13;
        fFireY[bulletNo] = shipY - 4;
        display_fill_rect(fFireX[bulletNo], fFireY[bulletNo], 4, 3, TFT_MAGENTA);
    }
}

void keep_firin_da_lazer(int bulletNo) {
    display_fill_rect(fFireX[bulletNo], fFireY[bulletNo], 4, 4, TFT_BLACK);
    fFireY[bulletNo] -= 8;
    display_fill_rect(fFireX[bulletNo], fFireY[bulletNo], 4, 4, TFT_MAGENTA);
    fFireAge[bulletNo] += 1;
}

void stop_firin_da_lazer(int bulletNo) {
    display_fill_rect(fFireX[bulletNo], fFireY[bulletNo], 4, 4, TFT_BLACK);
    fFireAge[bulletNo] = 0;
}

void move_aliens(void) {
    for (int i = 0; i < numberOfalien; i++) {
        if (alienLive[i]) {
            display_fill_rect(find_old_alien_x(i), find_old_alien_y(i), 28, 22, TFT_BLACK);
            draw_bitmap(alienImg, alienImgW, alienImgH, find_alien_x(i), find_alien_y(i), 2);
        }
    }
    oldAlienX = alienX;
    oldAlienY = alienY;
    alienX += changeAlienX;
    alienY += changeAlienY;
    if (changeAlienY != 0) {
        changeAlienY = 0;
    }
}

bool alien_shot(int num) {
    for (int i = 0; i < 5; i++) {
        if (fFireAge[i] < 20 && fFireAge[i] > 0) {
            if (fFireX[i] > find_alien_x(num) - 4 && fFireX[i] < find_alien_x(num) + 28 && 
                fFireY[i] < find_alien_y(num) + 22 && fFireY[i] > find_alien_y(num) + 4) {
                fFireAge[i] = 20;
                return true;
            }
        }
    }
    return false;
}

bool on_player(int num) {
    if (find_alien_x(num) - shipX < 24 && find_alien_x(num) - shipX > -28 && 
        find_alien_y(num) - shipY < 32 && find_alien_y(num) - shipY > -22) {
        doSplode = true;
        return true;
    }
    return false;
}

bool exceed_boundary(int num) {
    return find_alien_y(num) > 218;
}

int find_alien_x(int num) {
    return alienX + 42 * (num % 3);
}

int find_alien_y(int num) {
    return alienY + 33 * (num / 3);
}

int find_old_alien_x(int num) {
    return oldAlienX + 42 * (num % 3);
}

int find_old_alien_y(int num) {
    return oldAlienY + 33 * (num / 3);
}

void game_over(void) {
    play = false;
    if (doSplode) {
        draw_bitmap(splodedImg, splodedImgW, splodedImgH, shipX, shipY, 2);
    }
    display_fill_screen(TFT_BLACK);
    draw_score(false);
    vTaskDelay(pdMS_TO_TICKS(1000));
    display_set_cursor(0, 180);
    display_print_text("(Reset device to replay)", TFT_WHITE, 2);
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void draw_score(bool win) {
    display_set_cursor(0, 20);
    display_print_text(win ? "LEVEL UP!" : "GAME OVER", TFT_WHITE, 4);
    
    vTaskDelay(pdMS_TO_TICKS(1000));
    display_set_cursor(0, 89);
    display_print_text("Score: ", TFT_WHITE, 2);
    // You'll need to implement number printing
    
    vTaskDelay(pdMS_TO_TICKS(1000));
    display_set_cursor(0, 128);
    display_print_text("Level: ", TFT_WHITE, 2);
    // You'll need to implement number printing
}

void level_up(void) {
    play = false;
    
    memset(alienLive, true, numberOfalien);
    memset(aFireX, 0, 5);
    memset(aFireY, 0, 5);
    memset(aFireAge, 0, 5);
    
    alienX = 7;
    alienY = 25;
    oldAlienX = 7;
    oldAlienY = 25;
    alienSpeed = oldAlienSpeed;
    
    if (alienSpeed > 100) {
        alienSpeed -= 10;
        chanceOfFire -= 10;
    } else if (alienSpeed > 50) {
        alienSpeed -= 10;
        chanceOfFire -= 5;
    } else if (alienSpeed > 25) {
        alienSpeed -= 5;
        chanceOfFire -= 1;
    }
    
    score += 50;
    scoreInc += 5;
    
    changeShipX = 0;
    changeShipY = 0;
    
    // Level up animation
    unsigned long start_time = esp_timer_get_time() / 1000;
    while (esp_timer_get_time() / 1000 - start_time <= 1600) {
        if (esp_timer_get_time() / 1000 - offsetM >= 20) {
            display_fill_rect(oldShipX, oldShipY, 28, 44, TFT_BLACK);
            draw_bitmap(shipImg, shipImgW, shipImgH, shipX, shipY, 2);
            draw_bitmap(flamesImg, flamesImgW, flamesImgH, shipX + 1, shipY + 32, 2);
            oldShipX = shipX;
            oldShipY = shipY;
            shipY -= 6;
            offsetM = esp_timer_get_time() / 1000;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    
    draw_score(true);
    level += 1;
    shipX = 50;
    shipY = 200;
    
    vTaskDelay(pdMS_TO_TICKS(4000));
    display_fill_screen(TFT_BLACK);
    offsetM = esp_timer_get_time() / 1000;
    play = true;
}

void button_task(void *pvParameters) {
    int button;
    
    while (1) {
        if (xQueueReceive(button_queue, &button, portMAX_DELAY)) {
            if (button == BUTTON_1) {
                // Right button
                if (beginGame) {
                    if (esp_timer_get_time() / 1000 - offsetT >= 50 && play) {
                        changeShipX = 6;
                        changeShipY = 0;
                        offsetT = esp_timer_get_time() / 1000;
                    }
                }
            } else if (button == BUTTON_2) {
                // Left button
                if (beginGame) {
                    if (esp_timer_get_time() / 1000 - offsetT >= 50 && play) {
                        changeShipX = -6;
                        changeShipY = 0;
                        offsetT = esp_timer_get_time() / 1000;
                    }
                } else {
                    beginGame = true;
                }
            }
        }
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Starting Spaceship Game");
    
    // Initialize components
    display_init();
    gpio_init();
    game_init();
    
    // Create button task
    xTaskCreate(button_task, "button_task", 2048, NULL, 5, NULL);
    
    // Main game loop
    while (1) {
        game_loop();
        vTaskDelay(pdMS_TO_TICKS(10));  // 100 FPS
    }
}
