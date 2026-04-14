#ifndef INC_LOG_H_
#define INC_LOG_H_

/* ─────────────────────────────────────────────────────────────────
 *  log.h  —  UART logging module for STM32F401CCU6
 *
 *  All output goes over UART as human-readable ASCII lines.
 *  Each line format:
 *
 *    [  12345 ms] [LEVEL] message : value_ms ms  (value in seconds)
 *
 *  Example:
 *    [  73000 ms] [EVENT] SESSION ENDED : 15000 ms  (15.00 s)
 *
 *  Usage:
 *    1. Call log_init(&huart2) once in main() after MX_USART2_UART_Init().
 *    2. Use log_event() everywhere the FSM needs to record a transition.
 *    3. Use log_info / log_warn / log_error for general diagnostics.
 * ───────────────────────────────────────────────────────────────── */

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* ─────────────────────────────────────────────────────────────────
 *  UART config
 *  Change LOG_UART_BAUD to match your CubeMX USART setting.
 *  LOG_UART_TIMEOUT_MS: max time to wait for transmit to finish.
 * ───────────────────────────────────────────────────────────────── */
// LOG_UART_BAUD        115200U
#define LOG_UART_TIMEOUT_MS  10U

/* ─────────────────────────────────────────────────────────────────
 *  Log levels
 * ───────────────────────────────────────────────────────────────── */
typedef enum {
    LOG_LEVEL_EVENT = 0,   /* FSM state transitions and session milestones */
    LOG_LEVEL_INFO,        /* general informational messages               */
    LOG_LEVEL_WARN,        /* unexpected but recoverable conditions        */
    LOG_LEVEL_ERROR        /* serious errors, sensor failures              */
} LogLevel;

/* ─────────────────────────────────────────────────────────────────
 *  Init
 *  Must be called once before any log_* function.
 *  Pass the UART handle initialised by CubeMX (e.g. &huart2).
 * ───────────────────────────────────────────────────────────────── */
void log_init(UART_HandleTypeDef *huart);

/* ─────────────────────────────────────────────────────────────────
 *  Core API — these are the functions called by stateMachine.c
 * ───────────────────────────────────────────────────────────────── */

/* Called by the FSM on every significant state change.
 * Prints:  [timestamp ms] [EVENT] label : value ms  (X.XX s)  */
void log_event(const char *label, uint32_t value_ms);

/* Free-form message with a level tag.
 * Prints:  [timestamp ms] [LEVEL] msg                          */
void log_info (const char *msg);
void log_warn (const char *msg);
void log_error(const char *msg);

/* ─────────────────────────────────────────────────────────────────
 *  Utility
 * ───────────────────────────────────────────────────────────────── */

/* Print a horizontal rule — useful to visually separate sessions. */
void log_separator(void);

/* Print both ms and seconds for a raw timestamp — debug helper.   */
void log_timestamp(const char *label);

#endif /* INC_LOG_H_ */
