/* pc-events.h - Iranian solar/lunar and Gregorian events
 *
 * Event data ported from R3ZARAHIMI/xfce-persian-calendar.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_EVENTS_H
#define PC_EVENTS_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
  int month;
  int day;
  const char *title;
  bool holiday; /* true = official day off */
} PcEvent;

extern const PcEvent pc_solar_events[];
extern const size_t pc_solar_events_count;

extern const PcEvent pc_lunar_events[];
extern const size_t pc_lunar_events_count;

extern const PcEvent pc_gregorian_events[];
extern const size_t pc_gregorian_events_count;

/* Finds events on month/day in arr. Stores up to max_out pointers in out and
 * returns the number found. out may be NULL only when max_out is 0. */
size_t pc_events_find(const PcEvent *arr, size_t arr_count,
                      int month, int day,
                      const PcEvent **out, size_t max_out);

/* Lunar variant: an event on day 30 of a 29-day month falls on day 29. */
size_t pc_lunar_events_find(int month, int day, int days_in_month,
                            const PcEvent **out, size_t max_out);

/* True when the Gregorian date is a Friday or matches a holiday event in any
 * of the three calendars. Used for the panel label color. */
bool pc_gregorian_is_holiday(int gy, int gm, int gd);

#endif /* PC_EVENTS_H */
