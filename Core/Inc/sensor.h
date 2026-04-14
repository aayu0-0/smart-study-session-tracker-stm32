#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdint.h>
#include <stdbool.h>

// ─────────────────────────────────────────────
//  Config
// ─────────────────────────────────────────────
#define PRESENCE_THRESHOLD_CM    50U      // object within 50cm = present
#define SC_CONFIRM_COUNT         3U       // readings needed to confirm state change
#define SC_MAX_DISTANCE_CM       401U     // beyond this = sensor error, discard
#define ECHO_TIMEOUT_US          30000U   // 30ms timeout (~5m range max)
// ─────────────────────────────────────────────
//  Signal conditioning state
//  Keeps a small history to filter noise
// ─────────────────────────────────────────────
typedef struct {
    uint8_t  confirm_count;     // how many consecutive readings agree
    bool     confirmed_state;   // last confirmed presence state
    bool     raw_state;         // last raw reading
} SC_State;

// ─────────────────────────────────────────────
//  API
// ─────────────────────────────────────────────
void     Ultrasonic_Init(SC_State *sc);
uint32_t Ultrasonic_GetDistance(void);
bool     Ultrasonic_IsPresent(SC_State *sc);   // signal conditioned, use this in FSM

#endif
