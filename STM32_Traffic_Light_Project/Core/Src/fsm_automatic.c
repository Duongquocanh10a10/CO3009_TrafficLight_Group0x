#include "fsm_automatic.h"
#include "button.h"
#include "lcd.h"
#include "software_timer.h"
#include "traffic_light.h"

void fsm_automatic_init_cycle(void) {
  status = AUTO_RED1_GREEN2;
  time_red = time_green + time_amber;
  count_lane1 = time_red;
  count_lane2 = time_green;

  traffic_set_state(LANE_1, LIGHT_RED);
  traffic_set_state(LANE_2, LIGHT_GREEN);

  setTimer(TIMER_FSM_PHASE, time_green * 1000);
  setTimer(TIMER_ONE_SEC, 1000);
  resetButtonFlags();
}

/* Helper to safely transition from ANY Automatic state into Manual mode */
static void enter_manual_mode_safely(void) {
  clearTimer(TIMER_FSM_PHASE);
  clearTimer(TIMER_ONE_SEC);
  resetButtonFlags();

  if (status == AUTO_RED1_GREEN2) {
    status = MAN_RED1_GREEN2;
    traffic_set_state(LANE_1, LIGHT_RED);
    traffic_set_state(LANE_2, LIGHT_GREEN);
  } else if (status == AUTO_GREEN1_RED2) {
    status = MAN_GREEN1_RED2;
    traffic_set_state(LANE_1, LIGHT_GREEN);
    traffic_set_state(LANE_2, LIGHT_RED);
  } else if (status == AUTO_RED1_AMBER2) {
    /* Edge case: Switching while Lane 2 is Amber -> Complete 3s Amber
     * transition safely */
    status = MAN_RED1_AMBER2;
    count_lane1 = 3;
    traffic_set_state(LANE_1, LIGHT_RED);
    traffic_set_state(LANE_2, LIGHT_AMBER);
    setTimer(TIMER_FSM_PHASE, 3000);
    setTimer(TIMER_ONE_SEC, 1000);
  } else if (status == AUTO_AMBER1_RED2) {
    /* Edge case: Switching while Lane 1 is Amber -> Complete 3s Amber
     * transition safely */
    status = MAN_AMBER1_RED2;
    count_lane1 = 3;
    traffic_set_state(LANE_1, LIGHT_AMBER);
    traffic_set_state(LANE_2, LIGHT_RED);
    setTimer(TIMER_FSM_PHASE, 3000);
    setTimer(TIMER_ONE_SEC, 1000);
  }
}

void fsm_automatic_run(void) {
  switch (status) {
  case INIT_SYSTEM:
    lcd_show_popup(" CO3009 TRAFFIC ", "  XNUCLEO-F103  ");
    schedule_popup_clear(150); /* One-shot task after 1.5s */
    fsm_automatic_init_cycle();
    break;

  case AUTO_RED1_GREEN2:
    traffic_set_state(LANE_1, LIGHT_RED);
    traffic_set_state(LANE_2, LIGHT_GREEN);

    if (isTimerExpired(TIMER_ONE_SEC)) {
      if (count_lane1 > 1)
        count_lane1--;
      if (count_lane2 > 1)
        count_lane2--;
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isTimerExpired(TIMER_FSM_PHASE)) {
      status = AUTO_RED1_AMBER2;
      count_lane1 = time_amber;
      count_lane2 = time_amber;
      setTimer(TIMER_FSM_PHASE, time_amber * 1000);
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_manual_mode_safely();
    }
    if (isButtonPressed(BTN_USER_IDX)) {
      lcd_page_mode = !lcd_page_mode;
    }
    break;

  case AUTO_RED1_AMBER2:
    traffic_set_state(LANE_1, LIGHT_RED);
    traffic_set_state(LANE_2, LIGHT_AMBER);

    if (isTimerExpired(TIMER_ONE_SEC)) {
      if (count_lane1 > 1)
        count_lane1--;
      if (count_lane2 > 1)
        count_lane2--;
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isTimerExpired(TIMER_FSM_PHASE)) {
      status = AUTO_GREEN1_RED2;
      count_lane1 = time_green;
      count_lane2 = time_red;
      setTimer(TIMER_FSM_PHASE, time_green * 1000);
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_manual_mode_safely();
    }
    if (isButtonPressed(BTN_USER_IDX)) {
      lcd_page_mode = !lcd_page_mode;
    }
    break;

  case AUTO_GREEN1_RED2:
    traffic_set_state(LANE_1, LIGHT_GREEN);
    traffic_set_state(LANE_2, LIGHT_RED);

    if (isTimerExpired(TIMER_ONE_SEC)) {
      if (count_lane1 > 1)
        count_lane1--;
      if (count_lane2 > 1)
        count_lane2--;
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isTimerExpired(TIMER_FSM_PHASE)) {
      status = AUTO_AMBER1_RED2;
      count_lane1 = time_amber;
      count_lane2 = time_amber;
      setTimer(TIMER_FSM_PHASE, time_amber * 1000);
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_manual_mode_safely();
    }
    if (isButtonPressed(BTN_USER_IDX)) {
      lcd_page_mode = !lcd_page_mode;
    }
    break;

  case AUTO_AMBER1_RED2:
    traffic_set_state(LANE_1, LIGHT_AMBER);
    traffic_set_state(LANE_2, LIGHT_RED);

    if (isTimerExpired(TIMER_ONE_SEC)) {
      if (count_lane1 > 1)
        count_lane1--;
      if (count_lane2 > 1)
        count_lane2--;
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isTimerExpired(TIMER_FSM_PHASE)) {
      status = AUTO_RED1_GREEN2;
      count_lane1 = time_red;
      count_lane2 = time_green;
      setTimer(TIMER_FSM_PHASE, time_green * 1000);
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_manual_mode_safely();
    }
    if (isButtonPressed(BTN_USER_IDX)) {
      lcd_page_mode = !lcd_page_mode;
    }
    break;

  default:
    break;
  }
}
