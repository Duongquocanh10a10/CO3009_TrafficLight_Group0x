#include "button.h"

static GPIO_TypeDef* const BTN_PORT[NUM_BUTTONS] = {
    BTN_1_GPIO_Port,
    BTN_2_GPIO_Port,
    BTN_3_GPIO_Port,
    BTN_4_GPIO_Port,
    BTN_USER_GPIO_Port
};

static const uint16_t BTN_PIN[NUM_BUTTONS] = {
    BTN_1_Pin,
    BTN_2_Pin,
    BTN_3_Pin,
    BTN_4_Pin,
    BTN_USER_Pin
};

static GPIO_PinState debounce_reg0[NUM_BUTTONS];
static GPIO_PinState debounce_reg1[NUM_BUTTONS];
static GPIO_PinState debounce_reg2[NUM_BUTTONS];
static GPIO_PinState stable_state[NUM_BUTTONS];
static uint16_t hold_counter[NUM_BUTTONS];
static uint8_t button_flag[NUM_BUTTONS];
static uint8_t button_long_flag[NUM_BUTTONS];

void button_init(void)
{
    for (uint8_t i = 0; i < NUM_BUTTONS; i++)
    {
        debounce_reg0[i] = BUTTON_IS_RELEASED;
        debounce_reg1[i] = BUTTON_IS_RELEASED;
        debounce_reg2[i] = BUTTON_IS_RELEASED;
        stable_state[i] = BUTTON_IS_RELEASED;
        hold_counter[i] = LONG_PRESS_TICKS;
        button_flag[i] = 0;
        button_long_flag[i] = 0;
    }
}

void button_reading(void)
{
    for (uint8_t i = 0; i < NUM_BUTTONS; i++)
    {
        debounce_reg2[i] = debounce_reg1[i];
        debounce_reg1[i] = debounce_reg0[i];
        debounce_reg0[i] = HAL_GPIO_ReadPin(BTN_PORT[i], BTN_PIN[i]);

        if (debounce_reg0[i] == debounce_reg1[i] &&
            debounce_reg1[i] == debounce_reg2[i])
        {
            if (stable_state[i] != debounce_reg0[i])
            {
                stable_state[i] = debounce_reg0[i];

                if (stable_state[i] == BUTTON_IS_PRESSED)
                {
                    button_flag[i] = 1;
                    hold_counter[i] = (i == BTN_ACTION_INC_IDX || i == BTN_DEC_IDX)
                                          ? LONG_PRESS_TICKS : 0;
                }
                else
                {
                    hold_counter[i] = 0;
                }
            }
            else if (stable_state[i] == BUTTON_IS_PRESSED && hold_counter[i] > 0)
            {
                hold_counter[i]--;

                if (hold_counter[i] == 0)
                {
                    button_flag[i] = 1;
                    button_long_flag[i] = 1;
                    hold_counter[i] = AUTO_REPEAT_TICKS;
                }
            }
        }
    }
}

uint8_t isButtonPressed(uint8_t index)
{
    if (index >= NUM_BUTTONS)
    {
        return 0;
    }

    if (button_flag[index] != 0)
    {
        button_flag[index] = 0;
        return 1;
    }

    return 0;
}

uint8_t isButtonLongPressed(uint8_t index)
{
    if (index >= NUM_BUTTONS)
    {
        return 0;
    }

    if (button_long_flag[index] != 0)
    {
        button_long_flag[index] = 0;
        return 1;
    }

    return 0;
}

uint8_t isButtonDown(uint8_t index)
{
    if (index >= NUM_BUTTONS)
    {
        return 0;
    }

    return HAL_GPIO_ReadPin(BTN_PORT[index], BTN_PIN[index]) == BUTTON_IS_PRESSED;
}

void resetButtonFlags(void)
{
    for (uint8_t i = 0; i < NUM_BUTTONS; i++)
    {
        button_flag[i] = 0;
        button_long_flag[i] = 0;
        hold_counter[i] = 0;
    }
}
