#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdint.h>
#include <stdbool.h>

// ─────────────────────────────────────────────
//  All time variables for the study session
// ─────────────────────────────────────────────

typedef enum {
    ABSENCE_NONE,
    ABSENCE_BREAK,      /* < 3 min  */
    ABSENCE_PAUSE,      /* 3–10 min */
    ABSENCE_FINISHED    /* > 10 min */
} AbsenceState;


typedef struct {

    // Active tracking
    uint32_t active_segment_start;  // timestamp when current active period began
    uint32_t total_active_ms;       // cumulative active time across all segments

    // Inactive tracking
    uint32_t inactive_segment_start; // timestamp when current absence began
    uint32_t current_inactive_ms;    // how long THIS absence has been (resets on return)
    uint32_t total_inactive_ms;      // cumulative all absences added together

    // Session
    uint32_t session_start_ms;      // timestamp when session began (first motion)
    uint32_t session_elapsed_ms;    // total wall time since session started

    // Goal
    uint32_t goal_ms;               // target active study time

} TimeData;

// ─────────────────────────────────────────────
//  API
// ─────────────────────────────────────────────

void          timebase_init(TimeData *td);
void          timebase_session_start(TimeData *td);
void          timebase_tick_active(TimeData *td);
void          timebase_on_leave(TimeData *td);
AbsenceState  timebase_tick_inactive(TimeData *td);   /* FSM reads this */
void          timebase_on_return(TimeData *td);

uint32_t timebase_get_ms(void);
uint32_t timebase_get_active(TimeData *td);
uint32_t timebase_get_current_absence(TimeData *td);
uint32_t timebase_get_total_away(TimeData *td);
uint32_t timebase_get_session_elapsed(TimeData *td);
bool     timebase_goal_reached(TimeData *td);            // has goal been hit?

#endif
