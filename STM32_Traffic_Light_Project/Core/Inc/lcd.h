#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "global.h"

#define LCD_ADDR_PCF8574_DEFAULT    (0x27 << 1)
#define LCD_ADDR_PCF8574_ALT        (0x20 << 1)
#define LCD_ADDR_PCF8574A_DEFAULT   (0x3F << 1)
#define LCD_ADDR_PCF8574A_ALT       (0x38 << 1)
#define LCD_ADDR_GROVE_AIP31068     (0x3E << 1)
#define LCD_ADDR_GROVE_RGB_BACKLIGHT (0x62 << 1)

void lcd_init(void);
void lcd_clear(void);
void lcd_send_cmd(uint8_t cmd);
void lcd_send_data(uint8_t data);
void lcd_send_string(uint8_t row, uint8_t col, const char *str);
void lcd_show_popup(const char *line1, const char *line2);
void lcd_clear_popup(void);
void lcd_update_task(void);

#endif
