#include "global.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "lcd.h"
#include "scheduler.h"

SystemState_t status = INIT_SYSTEM;

int time_green = 5;
int time_amber = 2;
int time_red = 7;

int temp_green = 5;
int temp_amber = 2;

int count_lane1 = 7;
int count_lane2 = 5;

float env_temperature = 28.5f;
float env_humidity = 65.0f;

uint8_t lcd_page_mode = 0;

static uint32_t popup_task_id = NO_TASK_ID;

void global_init(void) {
  time_green = 5;
  time_amber = 2;
  time_red = time_green + time_amber;
  count_lane1 = time_red;
  count_lane2 = time_green;
  lcd_page_mode = 0;
  popup_task_id = NO_TASK_ID;
  status = INIT_SYSTEM;
}

/* One-shot task callback (Period = 0) executed by Scheduler after 1.5s */
void oneshot_PopupClear(void) {
  popup_task_id = NO_TASK_ID;
  lcd_clear_popup();
}

void schedule_popup_clear(uint32_t delay_ticks) {
  if (popup_task_id != NO_TASK_ID) {
    SCH_Delete_Task(popup_task_id);
  }
  popup_task_id = SCH_Add_Task(oneshot_PopupClear, delay_ticks, 0);
}

/* Master FSM dispatcher called every 10ms by Scheduler */
void fsm_system_run(void) {
  fsm_automatic_run();
  fsm_manual_run();
  fsm_tuning_run();
}
