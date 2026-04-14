#include "stateMachine.h"
#include "timebase.h"
#include "sensor.h"
#include "stm32f4xx_hal.h"
#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"

static char s_buf[64];
extern osMessageQueueId_t logQueueHandle;
/* ═══════════════════════════════════════════════════════════════════
 * FSM_init
 * ═══════════════════════════════════════════════════════════════════ */
void FSM_init(StateMachine *sm, uint32_t goal_ms)
{
    sm->current_state    = STATE_IDLE;
    sm->absence          = ABSENCE_NONE;
    sm->is_motion_detected = false;

    timebase_init(&sm->time);
    if (goal_ms > 0)
        sm->time.goal_ms = goal_ms;   /* override default if caller provides one */

}

/* ═══════════════════════════════════════════════════════════════════
 * FSM_on_motion
 * ═══════════════════════════════════════════════════════════════════ */
void FSM_on_motion(StateMachine *sm)
{
    if (sm->current_state == STATE_INACTIVE) {

        /* Log what kind of break just ended */
        if (sm->absence == ABSENCE_BREAK) {
        	snprintf(s_buf, sizeof(s_buf),
        	         "Break ended  | Absent for : %lu\r\n",
        	         timebase_get_current_absence(&sm->time));

        	osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);
        } else if (sm->absence == ABSENCE_PAUSE) {
        	snprintf(s_buf, sizeof(s_buf),
        	         "Pause ended  | Absent for : %lu\r\n",
        	         timebase_get_current_absence(&sm->time));

        	osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);
        }

        timebase_on_return(&sm->time);

    } else if (sm->current_state == STATE_IDLE) {

        timebase_session_start(&sm->time);
        snprintf(s_buf, sizeof(s_buf),
                 "=== Session started ===\r\n");

        osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);
    }

    sm->absence        = ABSENCE_NONE;
    sm->current_state  = STATE_ACTIVE;
}

/* ═══════════════════════════════════════════════════════════════════
 * FSM_on_no_motion
 * ═══════════════════════════════════════════════════════════════════ */
void FSM_on_no_motion(StateMachine *sm)
{
    timebase_on_leave(&sm->time);
    snprintf(s_buf, sizeof(s_buf),
             "User left    | Active so far : %lu\r\n",
             timebase_get_active(&sm->time));

    osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);
    sm->absence       = ABSENCE_BREAK;
    sm->current_state = STATE_INACTIVE;
}

/* ═══════════════════════════════════════════════════════════════════
 * FSM_update
 * ═══════════════════════════════════════════════════════════════════ */
void FSM_update(StateMachine *sm, bool presence)
{
    /* Hard lock — once finished, nothing runs */
    if (sm->current_state == STATE_FINISHED) return;

    sm->is_motion_detected = presence;

    switch (sm->current_state) {

        /* ── IDLE ─────────────────────────────────────────────── */
        case STATE_IDLE:
            if (sm->is_motion_detected)
                FSM_on_motion(sm);
            break;

        /* ── ACTIVE ───────────────────────────────────────────── */
        case STATE_ACTIVE:
            timebase_tick_active(&sm->time);

            if (!sm->is_motion_detected) {
                FSM_on_no_motion(sm);
                break;
            }

            if (timebase_goal_reached(&sm->time)) {
            	snprintf(s_buf, sizeof(s_buf),
            	         "Goal reached | Active time : %lu\r\n",
            	         timebase_get_active(&sm->time));
            	osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);

            	snprintf(s_buf, sizeof(s_buf),
            	         "Away total   | Away time  : %lu\r\n",
            	         timebase_get_total_away(&sm->time));
            	osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);

            	snprintf(s_buf, sizeof(s_buf),
            	         "=== Session complete ===\r\n");
            	osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);
                sm->current_state = STATE_FINISHED;
            }
            break;

        /* ── INACTIVE ─────────────────────────────────────────── */
        case STATE_INACTIVE: {

            AbsenceState prev    = sm->absence;
            sm->absence          = timebase_tick_inactive(&sm->time);

            /* Log once on each threshold crossing */
            if (sm->absence == ABSENCE_PAUSE && prev == ABSENCE_BREAK) {
            	snprintf(s_buf, sizeof(s_buf),
            	         "PAUSE        | Absent for : %lu\r\n",
            	         timebase_get_current_absence(&sm->time));

            	osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);
            } else if (sm->absence == ABSENCE_FINISHED && prev != ABSENCE_FINISHED)
            {
                sm->time.total_inactive_ms += sm->time.current_inactive_ms;

                snprintf(s_buf, sizeof(s_buf),
                         "FINISHED     | Absent for : %lu\r\n",
                         timebase_get_current_absence(&sm->time));
                osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);

                snprintf(s_buf, sizeof(s_buf),
                         "Active total | Time       : %lu\r\n",
                         timebase_get_active(&sm->time));
                osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);

                snprintf(s_buf, sizeof(s_buf),
                         "Away total   | Time       : %lu\r\n",
                         timebase_get_total_away(&sm->time));
                osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);

                snprintf(s_buf, sizeof(s_buf),
                         "=== Session ended ===\r\n");
                osMessageQueuePut(logQueueHandle, s_buf, 0, osWaitForever);

                sm->current_state = STATE_FINISHED;
            }

            if (sm->is_motion_detected)
                FSM_on_motion(sm);

            break;
        }

        case STATE_FINISHED:
            break;   /* never reached — guarded at top */
    }
}
