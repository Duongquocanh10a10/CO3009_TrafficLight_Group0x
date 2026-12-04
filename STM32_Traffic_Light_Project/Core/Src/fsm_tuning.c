#include "fsm_tuning.h"
#include "button.h"
#include "fsm_automatic.h"
#include "lcd.h"
#include "software_timer.h"
#include "traffic_light.h"
#include <stdio.h>

void fsm_tuning_run(void) {
  switch (status) {
  case TUNING_GREEN:
    if (isTimerExpired(TIMER_BLINK)) {
      traffic_toggle_lane(LANE_1, LIGHT_GREEN);
      traffic_set_state(LANE_2, LIGHT_RED);
      setTimer(TIMER_BLINK, 500);
    }

    /* Button 2: Increment temp_green (1..90s) */
    if (isButtonPressed(BTN_ACTION_INC_IDX)) {
      temp_green++;
      if (temp_green > 90)
        temp_green = 1;
    }

    /* Button 3: Decrement temp_green (1..90s) */
    if (isButtonPressed(BTN_DEC_IDX)) {
      temp_green--;
      if (temp_green < 1)
        temp_green = 90;
    }

    /* Button 4: Confirm Green duration -> Move to Tuning Amber */
    if (isButtonPressed(BTN_CONFIRM_IDX)) {
      status = TUNING_AMBER;
      traffic_set_state(LANE_1, LIGHT_AMBER);
      traffic_set_state(LANE_2, LIGHT_RED);
      setTimer(TIMER_BLINK, 500);
      resetButtonFlags();
    }

    /* Button 1: Cancel tuning and return to Automatic Mode */
    if (isButtonPressed(BTN_MODE_IDX)) {
      clearTimer(TIMER_BLINK);
      fsm_automatic_init_cycle();
    }

    /* USER Button: Restore factory default (Green=5s, Amber=2s, Red=7s) */
    if (isButtonPressed(BTN_USER_IDX)) {
      temp_green = 5;
      temp_amber = 2;
    }
    break;

  case TUNING_AMBER:
    if (isTimerExpired(TIMER_BLINK)) {
      traffic_toggle_lane(LANE_1, LIGHT_AMBER);
      traffic_set_state(LANE_2, LIGHT_RED);
      setTimer(TIMER_BLINK, 500);
    }

    /* Button 2: Increment temp_amber (1..9s) */
    if (isButtonPressed(BTN_ACTION_INC_IDX)) {
      temp_amber++;
      if (temp_amber > 9)
        temp_amber = 1;
    }

    /* Button 3: Decrement temp_amber (1..9s) */
    if (isButtonPressed(BTN_DEC_IDX)) {
      temp_amber--;
      if (temp_amber < 1)
        temp_amber = 9;
    }

    /* Button 4: Save & Auto-compute Red = Green + Amber, then return to AUTO */
    if (isButtonPressed(BTN_CONFIRM_IDX)) {
      char msg2[17];
      time_green = temp_green;
      time_amber = temp_amber;
      time_red = time_green + time_amber;

      clearTimer(TIMER_BLINK);
      snprintf(msg2, sizeof(msg2), "R:%02d G:%02d Y:%02ds", time_red,
               time_green, time_amber);
      lcd_show_popup("  SAVED CONFIG! ", msg2);
      schedule_popup_clear(150); /* One-shot popup 1.5s */

      fsm_automatic_init_cycle();
    }

    /* Button 1: Cancel changes and return to Automatic Mode */
    if (isButtonPressed(BTN_MODE_IDX)) {
      clearTimer(TIMER_BLINK);
      fsm_automatic_init_cycle();
    }

    /* USER Button: Restore factory default */
    if (isButtonPressed(BTN_USER_IDX)) {
      temp_green = 5;
      temp_amber = 2;
    }
    break;

  default:
    break;
  }
}
