#include "fsm_manual.h"
#include "button.h"
#include "fsm_automatic.h"
#include "software_timer.h"
#include "traffic_light.h"

static void enter_tuning_mode(void) {
  clearTimer(TIMER_FSM_PHASE);
  clearTimer(TIMER_ONE_SEC);
  resetButtonFlags();

  temp_green = time_green;
  temp_amber = time_amber;
  status = TUNING_GREEN;

  traffic_set_state(LANE_1, LIGHT_GREEN);
  traffic_set_state(LANE_2, LIGHT_RED);
  setTimer(TIMER_BLINK, 500);
}

void fsm_manual_run(void) {
  switch (status) {
  case MAN_RED1_GREEN2:
    traffic_set_state(LANE_1, LIGHT_RED);
    traffic_set_state(LANE_2, LIGHT_GREEN);

    /* Button 2: Trigger 3-second Amber transition before switching lane */
    if (isButtonPressed(BTN_ACTION_INC_IDX)) {
      status = MAN_RED1_AMBER2;
      count_lane1 = 3;
      setTimer(TIMER_FSM_PHASE, 3000);
      setTimer(TIMER_ONE_SEC, 1000);
    }

    /* Button 1: Move to Tuning Mode */
    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_tuning_mode();
    }

    /* USER Button: Emergency Return to Automatic Mode */
    if (isButtonPressed(BTN_USER_IDX)) {
      fsm_automatic_init_cycle();
    }
    break;

  case MAN_RED1_AMBER2:
    traffic_set_state(LANE_1, LIGHT_RED);
    traffic_set_state(LANE_2, LIGHT_AMBER);

    if (isTimerExpired(TIMER_ONE_SEC)) {
      if (count_lane1 > 1)
        count_lane1--;
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isTimerExpired(TIMER_FSM_PHASE)) {
      status = MAN_GREEN1_RED2;
      resetButtonFlags();
    }

    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_tuning_mode();
    }
    if (isButtonPressed(BTN_USER_IDX)) {
      fsm_automatic_init_cycle();
    }
    break;

  case MAN_GREEN1_RED2:
    traffic_set_state(LANE_1, LIGHT_GREEN);
    traffic_set_state(LANE_2, LIGHT_RED);

    /* Button 2: Trigger 3-second Amber transition before switching lane */
    if (isButtonPressed(BTN_ACTION_INC_IDX)) {
      status = MAN_AMBER1_RED2;
      count_lane1 = 3;
      setTimer(TIMER_FSM_PHASE, 3000);
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_tuning_mode();
    }

    if (isButtonPressed(BTN_USER_IDX)) {
      /* Safe reset: Lane 1 is Green -> go through Amber before Lane 2 Green */
      status = AUTO_AMBER1_RED2;
      count_lane1 = time_amber;
      count_lane2 = time_amber;
      traffic_set_state(LANE_1, LIGHT_AMBER);
      traffic_set_state(LANE_2, LIGHT_RED);
      setTimer(TIMER_FSM_PHASE, time_amber * 1000);
      setTimer(TIMER_ONE_SEC, 1000);
      resetButtonFlags();
    }
    break;

  case MAN_AMBER1_RED2:
    traffic_set_state(LANE_1, LIGHT_AMBER);
    traffic_set_state(LANE_2, LIGHT_RED);

    if (isTimerExpired(TIMER_ONE_SEC)) {
      if (count_lane1 > 1)
        count_lane1--;
      setTimer(TIMER_ONE_SEC, 1000);
    }

    if (isTimerExpired(TIMER_FSM_PHASE)) {
      status = MAN_RED1_GREEN2;
      resetButtonFlags();
    }

    if (isButtonPressed(BTN_MODE_IDX)) {
      enter_tuning_mode();
    }
    if (isButtonPressed(BTN_USER_IDX)) {
      /* Already in Lane 1 Amber -> finish Amber countdown in Automatic mode */
      status = AUTO_AMBER1_RED2;
      count_lane2 = count_lane1;
      resetButtonFlags();
    }
    break;

  default:
    break;
  }
}
