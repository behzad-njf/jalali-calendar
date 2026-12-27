/* pc-dateinfo.h - Reusable date information API for calendar frontends
 *
 * Provides resolved events for a date, holiday queries and 42-cell month grid
 * generation. This is the recommended frontend API: it keeps conversion,
 * event lookup and Hijri offset handling in the GUI-free core.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_DATEINFO_H
#define PC_DATEINFO_H

#include <stdbool.h>
#include <stddef.h>

#include "pc-events.h"
#include "pc-hijri.h"
#include "pc-jalali.h"

typedef enum {
  PC_EVENT_SOURCE_SOLAR = 0, /* Jalali (solar) calendar event */
  PC_EVENT_SOURCE_LUNAR,     /* Hijri (lunar) calendar event */
  PC_EVENT_SOURCE_GREGORIAN  /* Gregorian calendar event */
} PcEventSource;

typedef struct {
  const PcEvent *event;
  PcEventSource source;
} PcResolvedEvent;

typedef struct {
  int year;    /* Jalali year */
  int month;   /* Jalali month 1..12 */
  int day;     /* Jalali day */
  int gy;      /* Gregorian year */
  int gm;      /* Gregorian month */
  int gd;      /* Gregorian day */
  PcHijriDate hijri;
  int weekday; /* 0 = Saturday ... 6 = Friday */
  bool other_month;
  bool is_friday;
  bool is_holiday; /* Friday or official holiday event */
  bool has_events; /* at least one official event on this date */
} PcDayInfo;

/* Maximum events returned by pc_events_for_* per date. */
#define PC_MAX_EVENTS_PER_DAY 24

/* Converts Gregorian to Hijri applying a user Hijri offset in days (-2..+2).
 * Positive offsets move the Hijri date forward by that many days. */
PcHijriDate pc_gregorian_to_hijri_offset(int gy, int gm, int gd,
                                         int hijri_offset);

/* Resolves all official events (solar, lunar, gregorian) for a date. out may
 * be NULL only when max_out == 0. Returns the number stored (capped). */
size_t pc_events_for_jalali_date(int jy, int jm, int jd, int hijri_offset,
                                 PcResolvedEvent *out, size_t max_out);
size_t pc_events_for_gregorian_date(int gy, int gm, int gd, int hijri_offset,
                                    PcResolvedEvent *out, size_t max_out);

/* True when the date is a Friday or an official holiday event. */
bool pc_date_is_holiday(int jy, int jm, int jd, int hijri_offset);
bool pc_gregorian_date_is_holiday_offset(int gy, int gm, int gd,
                                         int hijri_offset);

/* Fills info for a single Jalali date. Returns false for invalid dates. */
bool pc_day_info(int jy, int jm, int jd, int hijri_offset, PcDayInfo *out);

/* Builds a 42-cell (6 weeks x 7 days) month grid for Jalali year/month.
 * Columns are ordered Saturday..Friday (index 0 = Saturday). Leading and
 * trailing cells belong to adjacent months (other_month = true). */
bool pc_month_grid(int jy, int jm, int hijri_offset, PcDayInfo out[42]);

#endif /* PC_DATEINFO_H */
