#include "timebase.h"
#include "stm32f4xx_hal.h"

#define GOAL_MS            (2UL * 60UL * 60UL * 1000UL)
#define BREAK_THRESHOLD_MS (3UL * 60UL * 1000UL)
#define PAUSE_THRESHOLD_MS (10UL * 60UL * 1000UL)

static AbsenceState s_absence = ABSENCE_NONE;

uint32_t timebase_get_ms(void) { return HAL_GetTick(); }

void timebase_init(TimeData *td)
{
    td->active_segment_start   = 0;
    td->total_active_ms        = 0;
    td->inactive_segment_start = 0;
    td->current_inactive_ms    = 0;
    td->total_inactive_ms      = 0;
    td->session_start_ms       = 0;
    td->session_elapsed_ms     = 0;
    td->goal_ms                = GOAL_MS;
    s_absence                  = ABSENCE_NONE;
}

void timebase_session_start(TimeData *td)
{
    uint32_t now             = timebase_get_ms();
    td->session_start_ms     = now;
    td->active_segment_start = now;
}

void timebase_tick_active(TimeData *td)
{
    uint32_t now             = timebase_get_ms();
    td->total_active_ms     += (now - td->active_segment_start);
    td->active_segment_start = now;
    td->session_elapsed_ms   = now - td->session_start_ms;
}

void timebase_on_leave(TimeData *td)
{
    uint32_t now               = timebase_get_ms();
    td->total_active_ms       += (now - td->active_segment_start);
    td->inactive_segment_start = now;
    td->current_inactive_ms    = 0;
    s_absence                  = ABSENCE_BREAK;
}

AbsenceState timebase_tick_inactive(TimeData *td)
{
    uint32_t now            = timebase_get_ms();
    td->current_inactive_ms = now - td->inactive_segment_start;
    td->session_elapsed_ms  = now - td->session_start_ms;

    if (td->current_inactive_ms >= PAUSE_THRESHOLD_MS) {
        s_absence = ABSENCE_FINISHED;
    } else if (td->current_inactive_ms >= BREAK_THRESHOLD_MS) {
        if (s_absence == ABSENCE_BREAK)   /* only escalate, never go back */
            s_absence = ABSENCE_PAUSE;
    }

    return s_absence;
}

void timebase_on_return(TimeData *td)
{
    uint32_t now               = timebase_get_ms();
    td->total_inactive_ms     += td->current_inactive_ms;
    td->current_inactive_ms    = 0;
    td->inactive_segment_start = 0;
    s_absence                  = ABSENCE_NONE;
    td->active_segment_start   = now;
}

uint32_t timebase_get_active(TimeData *td)          { return td->total_active_ms;     }
uint32_t timebase_get_current_absence(TimeData *td) { return td->current_inactive_ms; }
uint32_t timebase_get_total_away(TimeData *td)      { return td->total_inactive_ms;   }
uint32_t timebase_get_session_elapsed(TimeData *td) { return td->session_elapsed_ms;  }
bool     timebase_goal_reached(TimeData *td)        { return td->total_active_ms >= td->goal_ms; }
