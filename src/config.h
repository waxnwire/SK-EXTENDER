#pragma once
/*
 * config.h - project-wide switches
 *
 * DEBUG_VERBOSE
 *   0 = (default) the "X set to Y" status prints are compiled out completely.
 *   1 = they print to the serial monitor.
 *
 * Why it defaults to 0: Serial.print() only returns straight away while the
 * 64-byte transmit buffer has room. A burst of prints (e.g. changing a sample
 * prints ~150 characters) fills it, and then the sketch STOPS and waits for
 * the UART at 115200 baud. While it waits it is not scanning the Casio select
 * lines, so key presses can be missed. Turn this on only while debugging.
 *
 * The runtime debug console in debug.cpp (typing commands in the serial
 * monitor) is NOT affected by this switch.
 */
#define DEBUG_VERBOSE 0

#if DEBUG_VERBOSE
  #define DBG_PRINT(...)   Serial.print(__VA_ARGS__)
  #define DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
  #define DBG_PRINT(...)   ((void)0)
  #define DBG_PRINTLN(...) ((void)0)
#endif
