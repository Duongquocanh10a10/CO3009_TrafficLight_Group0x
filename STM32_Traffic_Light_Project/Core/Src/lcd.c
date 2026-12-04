#include "lcd.h"
#include <stdio.h>
#include <string.h>

extern I2C_HandleTypeDef hi2c1;

typedef enum {
    LCD_DRV_PCF8574 = 0,
    LCD_DRV_AIP31068
} LcdDriverType_t;

static uint16_t        lcd_i2c_addr    = LCD_ADDR_PCF8574_DEFAULT;
static LcdDriverType_t lcd_driver_type = LCD_DRV_PCF8574;

static uint8_t popup_active    = 0;
static char    popup_line1[17] = {0};
static char    popup_line2[17] = {0};

static void lcd_delay_us(uint32_t us) {
    uint32_t count = us * (SystemCoreClock / 1000000) / 6;
    while (count--) {
        __NOP();
    }
}

static void lcd_i2c_recover_bus(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();

    __HAL_I2C_DISABLE(&hi2c1);

    GPIO_InitStruct.Pin   = GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_SET);
    lcd_delay_us(10);

    for (uint8_t i = 0; i < 9; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
        lcd_delay_us(10);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
        lcd_delay_us(10);
    }

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET);
    lcd_delay_us(10);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
    lcd_delay_us(10);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET);
    lcd_delay_us(10);

    __HAL_RCC_I2C1_FORCE_RESET();
    lcd_delay_us(20);
    __HAL_RCC_I2C1_RELEASE_RESET();

    GPIO_InitStruct.Pin   = GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    __HAL_AFIO_REMAP_I2C1_ENABLE();

    HAL_I2C_Init(&hi2c1);
}

static void lcd_detect_device(void) {
    if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)) {
        lcd_i2c_recover_bus();
    }

    if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_GROVE_AIP31068, 2, 10) == HAL_OK) {
        lcd_i2c_addr    = LCD_ADDR_GROVE_AIP31068;
        lcd_driver_type = LCD_DRV_AIP31068;
        return;
    }

    const uint8_t pcf_addrs[] = {0x27, 0x3F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
                                 0x39, 0x3A, 0x3B, 0x3C, 0x3D};
    for (uint8_t i = 0; i < sizeof(pcf_addrs); i++) {
        uint16_t addr = (uint16_t)(pcf_addrs[i] << 1);
        if (HAL_I2C_IsDeviceReady(&hi2c1, addr, 2, 10) == HAL_OK) {
            lcd_i2c_addr    = addr;
            lcd_driver_type = LCD_DRV_PCF8574;
            return;
        }
    }

    lcd_i2c_addr    = LCD_ADDR_PCF8574_DEFAULT;
    lcd_driver_type = LCD_DRV_PCF8574;
}

static void lcd_pcf8574_write_nibble(uint8_t nibble, uint8_t rs_flag) {
    uint8_t data_en_high = (nibble & 0xF0) | 0x08 | (rs_flag & 0x01) | 0x04;
    uint8_t data_en_low  = (nibble & 0xF0) | 0x08 | (rs_flag & 0x01);

    if (HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, &data_en_high, 1, 10) != HAL_OK) {
        if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)) {
            lcd_i2c_recover_bus();
        }
        return;
    }
    lcd_delay_us(50);

    HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, &data_en_low, 1, 10);
    lcd_delay_us(50);
}

void lcd_send_cmd(uint8_t cmd) {
    if (lcd_driver_type == LCD_DRV_AIP31068) {
        uint8_t buf[2] = {0x80, cmd};
        if (HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, buf, 2, 10) != HAL_OK) {
            if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)) {
                lcd_i2c_recover_bus();
            }
        }
        lcd_delay_us(50);
    } else {
        lcd_pcf8574_write_nibble(cmd & 0xF0, 0x00);
        lcd_pcf8574_write_nibble((uint8_t)((cmd << 4) & 0xF0), 0x00);
    }
}

void lcd_send_data(uint8_t data) {
    if (lcd_driver_type == LCD_DRV_AIP31068) {
        uint8_t buf[2] = {0x40, data};
        if (HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, buf, 2, 10) != HAL_OK) {
            if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)) {
                lcd_i2c_recover_bus();
            }
        }
        lcd_delay_us(50);
    } else {
        lcd_pcf8574_write_nibble(data & 0xF0, 0x01);
        lcd_pcf8574_write_nibble((uint8_t)((data << 4) & 0xF0), 0x01);
    }
}

void lcd_clear(void) {
    lcd_send_cmd(0x01);
    lcd_delay_us(2000);
}

static void lcd_grove_rgb_init(void) {
    if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_GROVE_RGB_BACKLIGHT, 1, 10) == HAL_OK) {
        uint8_t reg[2];
        reg[0] = 0x00; reg[1] = 0x00;
        HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR_GROVE_RGB_BACKLIGHT, reg, 2, 10);
        reg[0] = 0x01; reg[1] = 0x00;
        HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR_GROVE_RGB_BACKLIGHT, reg, 2, 10);
        reg[0] = 0x08; reg[1] = 0xAA;
        HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR_GROVE_RGB_BACKLIGHT, reg, 2, 10);
        reg[0] = 0x04; reg[1] = 255;
        HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR_GROVE_RGB_BACKLIGHT, reg, 2, 10);
        reg[0] = 0x03; reg[1] = 255;
        HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR_GROVE_RGB_BACKLIGHT, reg, 2, 10);
        reg[0] = 0x02; reg[1] = 255;
        HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR_GROVE_RGB_BACKLIGHT, reg, 2, 10);
    }
}

void lcd_init(void) {
    HAL_Delay(50);

    lcd_i2c_recover_bus();
    lcd_detect_device();

    if (lcd_driver_type == LCD_DRV_AIP31068) {
        lcd_send_cmd(0x28);
        HAL_Delay(5);
        lcd_send_cmd(0x28);
        HAL_Delay(1);
        lcd_send_cmd(0x28);
        HAL_Delay(1);
        lcd_send_cmd(0x0C);
        HAL_Delay(1);
        lcd_clear();
        lcd_send_cmd(0x06);
        HAL_Delay(1);
        lcd_grove_rgb_init();
    } else {
        lcd_pcf8574_write_nibble(0x30, 0x00);
        HAL_Delay(5);
        lcd_pcf8574_write_nibble(0x30, 0x00);
        HAL_Delay(1);
        lcd_pcf8574_write_nibble(0x30, 0x00);
        HAL_Delay(1);
        lcd_pcf8574_write_nibble(0x20, 0x00);
        HAL_Delay(1);

        lcd_send_cmd(0x28);
        HAL_Delay(1);
        lcd_send_cmd(0x0C);
        HAL_Delay(1);
        lcd_send_cmd(0x06);
        HAL_Delay(1);
        lcd_clear();
    }
}

void lcd_send_string(uint8_t row, uint8_t col, const char *str) {
    uint8_t addr = (row == 0) ? (uint8_t)(0x80 + col) : (uint8_t)(0xC0 + col);
    lcd_send_cmd(addr);
    while (*str) {
        lcd_send_data((uint8_t)(*str++));
    }
}

void lcd_show_popup(const char *line1, const char *line2) {
    snprintf(popup_line1, sizeof(popup_line1), "%-16.16s", line1);
    snprintf(popup_line2, sizeof(popup_line2), "%-16.16s", line2);
    popup_active = 1;
}

void lcd_clear_popup(void) {
    popup_active = 0;
}

void lcd_update_task(void) {
    char line1[32];
    char line2[32];

    if (popup_active) {
        lcd_send_string(0, 0, popup_line1);
        lcd_send_string(1, 0, popup_line2);
        return;
    }

    switch (status) {
        case INIT_SYSTEM:
        case AUTO_RED1_GREEN2:
            snprintf(line1, sizeof(line1), "AUTO  R1:%02d G2:%02d", count_lane1, count_lane2);
            break;
        case AUTO_RED1_AMBER2:
            snprintf(line1, sizeof(line1), "AUTO  R1:%02d Y2:%02d", count_lane1, count_lane2);
            break;
        case AUTO_GREEN1_RED2:
            snprintf(line1, sizeof(line1), "AUTO  G1:%02d R2:%02d", count_lane1, count_lane2);
            break;
        case AUTO_AMBER1_RED2:
            snprintf(line1, sizeof(line1), "AUTO  Y1:%02d R2:%02d", count_lane1, count_lane2);
            break;

        case MAN_RED1_GREEN2:
            snprintf(line1, sizeof(line1), "MANUAL MODE     ");
            snprintf(line2, sizeof(line2), "L1:RED   L2:GRN ");
            lcd_send_string(0, 0, line1);
            lcd_send_string(1, 0, line2);
            return;

        case MAN_GREEN1_RED2:
            snprintf(line1, sizeof(line1), "MANUAL MODE     ");
            snprintf(line2, sizeof(line2), "L1:GRN   L2:RED ");
            lcd_send_string(0, 0, line1);
            lcd_send_string(1, 0, line2);
            return;

        case MAN_RED1_AMBER2:
        case MAN_AMBER1_RED2:
            snprintf(line1, sizeof(line1), "SWITCHING LANE..");
            snprintf(line2, sizeof(line2), "YELLOW WAIT: %02ds", count_lane1);
            lcd_send_string(0, 0, line1);
            lcd_send_string(1, 0, line2);
            return;

        case TUNING_GREEN:
            snprintf(line1, sizeof(line1), "TUNE GREEN:  %02ds", temp_green);
            snprintf(line2, sizeof(line2), "AUTO RED  :  %02ds", temp_green + temp_amber);
            lcd_send_string(0, 0, line1);
            lcd_send_string(1, 0, line2);
            return;

        case TUNING_AMBER:
            snprintf(line1, sizeof(line1), "TUNE AMBER:  %02ds", temp_amber);
            snprintf(line2, sizeof(line2), "AUTO RED  :  %02ds", temp_green + temp_amber);
            lcd_send_string(0, 0, line1);
            lcd_send_string(1, 0, line2);
            return;

        default:
            snprintf(line1, sizeof(line1), "TRAFFIC SYSTEM  ");
            break;
    }

    if (lcd_page_mode == 0) {
        int t_int = (int)env_temperature;
        int t_dec = (int)((env_temperature - t_int) * 10.0f);
        if (t_dec < 0) t_dec = -t_dec;
        if (t_int < 0) t_int = 0;
        if (t_int > 99) t_int = 99;
        if (t_dec > 9) t_dec = 9;

        int h_int = (int)env_humidity;
        int h_dec = (int)((env_humidity - h_int) * 10.0f);
        if (h_dec < 0) h_dec = -h_dec;
        if (h_int < 0) h_int = 0;
        if (h_int > 99) h_int = 99;
        if (h_dec > 9) h_dec = 9;

        snprintf(line2, sizeof(line2), "T:%02u.%1uC  H:%02u.%1u%%",
                 (unsigned int)t_int & 0x7FU, (unsigned int)t_dec & 0x0FU,
                 (unsigned int)h_int & 0x7FU, (unsigned int)h_dec & 0x0FU);
    } else {
        snprintf(line2, sizeof(line2), "R:%02ds G:%02ds Y:%02d",
                 time_red, time_green, time_amber);
    }

    lcd_send_string(0, 0, line1);
    lcd_send_string(1, 0, line2);
}
