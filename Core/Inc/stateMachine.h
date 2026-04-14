#ifndef INC_STATEMACHINE_H_
#define INC_STATEMACHINE_H_

#include "stm32f4xx_hal.h"
#include "timebase.h"   /* TimeData, AbsenceState */
#include "sensor.h"     /* SC_State               */
#include <stdint.h>
#include <stdbool.h>

/* ─────────────────────────────────────────────────────────────────
 * Enums
 * ───────────────────────────────────────────────────────────────── */
typedef enum {
    STATE_IDLE,
    STATE_ACTIVE,
    STATE_INACTIVE,
    STATE_FINISHED
} State;

/* ─────────────────────────────────────────────────────────────────
 * State-machine context
 * ───────────────────────────────────────────────────────────────── */
typedef struct {
    State        current_state;
    AbsenceState absence;          /* last value from timebase_tick_inactive */
    bool         is_motion_detected;
    TimeData     time;
    SC_State     sc;
} StateMachine;

/* ─────────────────────────────────────────────────────────────────
 * Public API
 * ───────────────────────────────────────────────────────────────── */
void FSM_init(StateMachine *sm, uint32_t goal_ms);
void FSM_update(StateMachine *sm, bool presence);

void FSM_on_motion(StateMachine *sm);
void FSM_on_no_motion(StateMachine *sm);

#endif /* INC_STATEMACHINE_H_ */
