#include "traffic_light.h"

/* =========================================================================
 * 2-BIT SIGNAL ENCODING TABLE (Update after Step 3.2 Hardware Verification)
 * Default Grove 2-bit Traffic Light truth table:
 * (A=0, B=0) -> OFF
 * (A=1, B=1) -> RED
 * (A=1, B=0) -> AMBER (YELLOW)
 * (A=0, B=1) -> GREEN
 * ========================================================================= */
static uint8_t blink_toggle = 0;
static uint8_t lane_blink_toggle[2] = {0, 0};

static void write_lane_pins(uint8_t lane, GPIO_PinState bitA, GPIO_PinState bitB) {
    if (lane == LANE_1) {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, bitA);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, bitB);
    } else if (lane == LANE_2) {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, bitA);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, bitB);
    }
}

void traffic_init(void) {
    traffic_set_state(LANE_1, LIGHT_OFF);
    traffic_set_state(LANE_2, LIGHT_OFF);
}

void traffic_set_state(uint8_t lane, TrafficColor_t color) {
    switch (color) {
        case LIGHT_RED:
            write_lane_pins(lane, GPIO_PIN_SET, GPIO_PIN_SET);
            break;
        case LIGHT_AMBER:
            write_lane_pins(lane, GPIO_PIN_SET, GPIO_PIN_RESET);
            break;
        case LIGHT_GREEN:
            write_lane_pins(lane, GPIO_PIN_RESET, GPIO_PIN_SET);
            break;
        case LIGHT_OFF:
        default:
            write_lane_pins(lane, GPIO_PIN_RESET, GPIO_PIN_RESET);
            break;
    }
}

void traffic_toggle_lane(uint8_t lane, TrafficColor_t color) {
    uint8_t idx = (lane == LANE_2) ? 1U : 0U;
    lane_blink_toggle[idx] = !lane_blink_toggle[idx];
    if (lane_blink_toggle[idx]) {
        traffic_set_state(lane, color);
    } else {
        traffic_set_state(lane, LIGHT_OFF);
    }
}

void traffic_toggle_both(TrafficColor_t color) {
    blink_toggle = !blink_toggle;
    if (blink_toggle) {
        traffic_set_state(LANE_1, color);
        traffic_set_state(LANE_2, color);
    } else {
        traffic_set_state(LANE_1, LIGHT_OFF);
        traffic_set_state(LANE_2, LIGHT_OFF);
    }
}
