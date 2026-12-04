#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include "global.h"

void traffic_init(void);
void traffic_set_state(uint8_t lane, TrafficColor_t color);
void traffic_toggle_lane(uint8_t lane, TrafficColor_t color);
void traffic_toggle_both(TrafficColor_t color);

#endif /* INC_TRAFFIC_LIGHT_H_ */
