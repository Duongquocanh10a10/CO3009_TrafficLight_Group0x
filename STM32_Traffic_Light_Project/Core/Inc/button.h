#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "main.h"
#include "global.h"
#include <stdint.h>

#ifndef NUM_BUTTONS
#define NUM_BUTTONS            5
#endif

#ifndef BTN_MODE_IDX
#define BTN_MODE_IDX           0   /* D7  - PA8  */
#endif

#ifndef BTN_ACTION_INC_IDX
#define BTN_ACTION_INC_IDX     1   /* D8  - PA9  */
#endif

#ifndef BTN_DEC_IDX
#define BTN_DEC_IDX            2   /* D9  - PC7  */
#endif

#ifndef BTN_CONFIRM_IDX
#define BTN_CONFIRM_IDX        3   /* D10 - PB6  */
#endif

#ifndef BTN_USER_IDX
#define BTN_USER_IDX           4   /* B1  - PC13 */
#endif

#define BUTTON_IS_PRESSED      GPIO_PIN_RESET
#define BUTTON_IS_RELEASED     GPIO_PIN_SET

#define LONG_PRESS_TICKS       100
#define AUTO_REPEAT_TICKS      20

void    button_init(void);
void    button_reading(void);
uint8_t isButtonPressed(uint8_t index);
uint8_t isButtonLongPressed(uint8_t index);
uint8_t isButtonDown(uint8_t index);
void    resetButtonFlags(void);

#endif
