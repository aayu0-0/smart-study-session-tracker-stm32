#include "sensor.h"
#include "main.h"
#include <stdbool.h>
// ─────────────────────────────────────────────
//  Pin config
// ─────────────────────────────────────────────
#define TRIG_PORT   GPIOB
#define TRIG_PIN    GPIO_PIN_4
#define ECHO_PORT   GPIOB
#define ECHO_PIN    GPIO_PIN_5

// TIM2 handle — declared in main.c by CubeMX, extern here
extern TIM_HandleTypeDef htim2;

// ──────────────────────────────────────── ─────
//  Microsecond delay using TIM2
//  TIM2 must be configured as 1MHz free-running counter
// ─────────────────────────────────────────────
static void delay_us(uint32_t us) {
    __HAL_TIM_SET_COUNTER(&htim2, 0);
    while (__HAL_TIM_GET_COUNTER(&htim2) < us);
}

// ─────────────────────────────────────────────
//  10µs trigger pulse
// ─────────────────────────────────────────────
static void Ultrasonic_Trigger(void) {
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);
    delay_us(2);                                         // settle LOW

    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);
    delay_us(10);                                        // 10µs pulse

    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);
}

// ─────────────────────────────────────────────
//  Init
// ─────────────────────────────────────────────
void Ultrasonic_Init(SC_State *sc) {
    HAL_TIM_Base_Start(&htim2);   // start the microsecond counter

    // Signal conditioner starts with no confirmed state
    sc->confirm_count    = 0;
    sc->confirmed_state  = false;
    sc->raw_state        = false;
}

// ─────────────────────────────────────────────
//  Get distance in cm
//  Returns SC_MAX_DISTANCE_CM on timeout or error
// ─────────────────────────────────────────────
uint32_t Ultrasonic_GetDistance(void) {
    Ultrasonic_Trigger();

    // Wait for ECHO HIGH — with timeout
    __HAL_TIM_SET_COUNTER(&htim2, 0);
    while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_RESET) {
        if (__HAL_TIM_GET_COUNTER(&htim2) > ECHO_TIMEOUT_US) {
            return SC_MAX_DISTANCE_CM;   // no echo — return max (not present)
        }
    }

    // Measure how long ECHO stays HIGH in microseconds
    __HAL_TIM_SET_COUNTER(&htim2, 0);
    while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_SET) {
        if (__HAL_TIM_GET_COUNTER(&htim2) > ECHO_TIMEOUT_US) {
            return SC_MAX_DISTANCE_CM;   // echo stuck HIGH — sensor error
        }
    }

    uint32_t elapsed_us = __HAL_TIM_GET_COUNTER(&htim2);

    // Distance formula: d = (time × speed of sound) / 2
    // Speed of sound = 0.0343 cm/µs → divide by 58
    uint32_t distance_cm = elapsed_us / 58;

    return distance_cm;
}

// ─────────────────────────────────────────────
//  Signal Conditioning
//  Problem: one noisy reading shouldn't flip presence state
//  Solution: require SC_CONFIRM_COUNT consecutive agreeing readings
//            before accepting a state change
//
//  Example with SC_CONFIRM_COUNT = 3:
//  Readings: present, present, absent, present → stays present (noise filtered)
//  Readings: absent, absent, absent            → flips to not present (confirmed)
// ─────────────────────────────────────────────
bool Ultrasonic_IsPresent(SC_State *sc) {
    uint32_t distance = Ultrasonic_GetDistance();

    // Discard clearly erroneous readings
    if (distance == 0 || distance >= SC_MAX_DISTANCE_CM) {
        sc->confirm_count = 0;   // reset streak — reading was garbage
        return sc->confirmed_state;
    }

    // Raw reading from this tick
    bool new_raw = (distance < PRESENCE_THRESHOLD_CM);

    if (new_raw == sc->raw_state) {
        // Reading agrees with last raw — increment streak
        sc->confirm_count++;

        if (sc->confirm_count >= SC_CONFIRM_COUNT) {
            // Enough consecutive readings agree — accept the new state
            sc->confirmed_state = new_raw;
            sc->confirm_count   = SC_CONFIRM_COUNT;  // cap it, don't overflow
        }
    }
    else {
        // Reading disagrees — reset streak, start counting the new direction
        sc->raw_state     = new_raw;
        sc->confirm_count = 1;
    }

    // Always return confirmed state — never the raw reading
    return sc->confirmed_state;
}
