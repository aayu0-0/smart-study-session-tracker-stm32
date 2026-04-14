/* ─────────────────────────────────────────────────────────────────
 *  log.c  —  UART logging implementation for STM32F401CCU6
 *
 *  Sends ASCII lines over UART using HAL_UART_Transmit (blocking).
 *  Blocking transmit is intentional for a logger:
 *    • Simple — no DMA setup, no circular buffer complexity.
 *    • Safe   — log line is fully sent before execution continues.
 *    • Fine   — at 115200 baud, a 60-char line takes ~5 ms max,
 *               which is acceptable for session-level events.
 *
 *  If you later need non-blocking logging, swap HAL_UART_Transmit
 *  for HAL_UART_Transmit_DMA and add a tx-complete callback.
 * ───────────────────────────────────────────────────────────────── */

#include "log.h"
#include <stdio.h>      /* snprintf  */
#include <string.h>     /* strlen    */

/* ─────────────────────────────────────────────────────────────────
 *  Private state
 * ───────────────────────────────────────────────────────────────── */

/* UART handle set by log_init() — never accessed directly outside */
static UART_HandleTypeDef *s_huart = NULL;

/* Scratch buffer for formatting one log line.
 * 128 bytes is enough for the longest formatted line.
 * This is intentionally static (not stack-allocated) to avoid
 * blowing the default 512-byte STM32 stack on deeply nested calls. */
static char s_buf[192];

/* ─────────────────────────────────────────────────────────────────
 *  Private helpers
 * ───────────────────────────────────────────────────────────────── */

/* Transmit whatever is currently in s_buf over UART.
 * Silent no-op if log_init() was never called.                     */
static void transmit(void)
{
    if (s_huart == NULL) return;

    uint16_t len = (uint16_t)strlen(s_buf);
    HAL_UART_Transmit(s_huart, (uint8_t *)s_buf, len, LOG_UART_TIMEOUT_MS);
}

/* Convert a LogLevel enum to its display string.                   */
static const char *level_str(LogLevel level)
{
    switch (level) {
        case LOG_LEVEL_EVENT: return "EVENT";
        case LOG_LEVEL_INFO:  return "INFO ";
        case LOG_LEVEL_WARN:  return "WARN ";
        case LOG_LEVEL_ERROR: return "ERROR";
        default:              return "?????";
    }
}

/* ─────────────────────────────────────────────────────────────────
 *  log_init
 * ───────────────────────────────────────────────────────────────── */
void log_init(UART_HandleTypeDef *huart)
{
    s_huart = huart;

    /* Print a startup banner so you can see in the terminal when
     * the MCU resets or the session begins.                         */
    snprintf(s_buf, sizeof(s_buf),
             "\r\n"
             "==============================================\r\n"
             "  Study Session Logger — STM32F401CCU6\r\n"
             "  HAL_GetTick base: %lu ms\r\n"
             "==============================================\r\n",
             HAL_GetTick());
    transmit();
}

/* ─────────────────────────────────────────────────────────────────
 *  log_event
 *  This is the function called directly by stateMachine.c.
 *
 *  Output format:
 *    [  73000 ms] [EVENT] SESSION ENDED : 15000 ms  (15.00 s)
 *
 *  value_ms == 0  is valid (e.g. "First motion — session started").
 *  For those cases, the value field is printed as 0 ms / 0.00 s.
 * ───────────────────────────────────────────────────────────────── */
void log_event(const char *label, uint32_t value_ms)
{
    uint32_t now        = HAL_GetTick();
    uint32_t whole_s    = value_ms / 1000U;
    uint32_t frac_s     = (value_ms % 1000U) / 10U;   /* two decimal places */

    snprintf(s_buf, sizeof(s_buf),
             "[%7lu ms] [%s] %-32s : %5lu ms  (%lu.%02lu s)\r\n",
             now,
             level_str(LOG_LEVEL_EVENT),
             label,
             value_ms,
             whole_s,
             frac_s);
    transmit();
}

/* ─────────────────────────────────────────────────────────────────
 *  log_info / log_warn / log_error
 *
 *  Output format:
 *    [  12345 ms] [INFO ] Sensor initialised
 *    [  12346 ms] [WARN ] Ultrasonic echo timeout
 *    [  12347 ms] [ERROR] UART handle is NULL
 * ───────────────────────────────────────────────────────────────── */
static void log_msg(LogLevel level, const char *msg)
{
    uint32_t now = HAL_GetTick();

    snprintf(s_buf, sizeof(s_buf),
             "[%7lu ms] [%s] %s\r\n",
             now,
             level_str(level),
             msg);
    transmit();
}

void log_info (const char *msg) { log_msg(LOG_LEVEL_INFO,  msg); }
void log_warn (const char *msg) { log_msg(LOG_LEVEL_WARN,  msg); }
void log_error(const char *msg) { log_msg(LOG_LEVEL_ERROR, msg); }

/* ─────────────────────────────────────────────────────────────────
 *  log_separator
 *  Prints a horizontal rule — call it at the start/end of a session
 *  to visually group related events in your serial terminal.
 * ───────────────────────────────────────────────────────────────── */
void log_separator(void)
{
    snprintf(s_buf, sizeof(s_buf),
             "[%7lu ms] -----------------------------------------------\r\n",
             HAL_GetTick());
    transmit();
}

/* ─────────────────────────────────────────────────────────────────
 *  log_timestamp
 *  Convenience debug helper — prints current tick in both ms and s.
 *  Call it anywhere you want a "where am I" breadcrumb.
 *
 *  Output:
 *    [  12345 ms] [INFO ] >> Sensor init : 12345 ms  (12.34 s)
 * ───────────────────────────────────────────────────────────────── */
void log_timestamp(const char *label)
{
    uint32_t now     = HAL_GetTick();
    uint32_t whole_s = now / 1000U;
    uint32_t frac_s  = (now % 1000U) / 10U;

    snprintf(s_buf, sizeof(s_buf),
             "[%7lu ms] [%s] >> %-28s : %lu ms  (%lu.%02lu s)\r\n",
             now,
             level_str(LOG_LEVEL_INFO),
             label,
             now,
             whole_s,
             frac_s);
    transmit();
}
