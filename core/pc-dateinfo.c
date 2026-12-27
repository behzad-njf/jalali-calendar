/* pc-dateinfo.c - Reusable date information API for calendar frontends
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-dateinfo.h"

#include <string.h>

PcHijriDate
pc_gregorian_to_hijri_offset(int gy, int gm, int gd, int hijri_offset)
{
  const long jdn = pc_gregorian_to_jdn(gy, gm, gd) + (long)hijri_offset;
  return pc_jdn_to_hijri(jdn);
}

size_t
pc_events_for_jalali_date(int jy, int jm, int jd, int hijri_offset,
                          PcResolvedEvent *out, size_t max_out)
{
  if ((out == NULL && max_out > 0) || max_out == 0)
    return 0;

  int gy = 0, gm = 0, gd = 0;
  pc_jalali_to_gregorian(jy, jm, jd, &gy, &gm, &gd);

  size_t stored = 0;
  const PcEvent *tmp[PC_MAX_EVENTS_PER_DAY];
  const size_t cap = max_out < PC_MAX_EVENTS_PER_DAY ? max_out
                                                      : PC_MAX_EVENTS_PER_DAY;

  size_t n = pc_events_find(pc_solar_events, pc_solar_events_count,
                            jm, jd, tmp, cap);
  for (size_t i = 0; i < n && stored < cap; i++) {
    out[stored].event = tmp[i];
    out[stored].source = PC_EVENT_SOURCE_SOLAR;
    stored++;
  }

  const PcHijriDate hd = pc_gregorian_to_hijri_offset(gy, gm, gd,
                                                      hijri_offset);
  n = pc_lunar_events_find(hd.month, hd.day,
                           pc_hijri_days_in_month(hd.year, hd.month),
                           tmp, cap);
  for (size_t i = 0; i < n && stored < cap; i++) {
    out[stored].event = tmp[i];
    out[stored].source = PC_EVENT_SOURCE_LUNAR;
    stored++;
  }

  n = pc_events_find(pc_gregorian_events, pc_gregorian_events_count,
                     gm, gd, tmp, cap);
  for (size_t i = 0; i < n && stored < cap; i++) {
    out[stored].event = tmp[i];
    out[stored].source = PC_EVENT_SOURCE_GREGORIAN;
    stored++;
  }

  return stored;
}

size_t
pc_events_for_gregorian_date(int gy, int gm, int gd, int hijri_offset,
                             PcResolvedEvent *out, size_t max_out)
{
  if ((out == NULL && max_out > 0) || max_out == 0)
    return 0;
  const PcJalaliDate jd = pc_gregorian_to_jalali(gy, gm, gd);
  return pc_events_for_jalali_date(jd.year, jd.month, jd.day,
                                   hijri_offset, out, max_out);
}

bool
pc_gregorian_date_is_holiday_offset(int gy, int gm, int gd, int hijri_offset)
{
  const PcJalaliDate jd = pc_gregorian_to_jalali(gy, gm, gd);
  if (jd.weekday == 6)
    return true;

  PcResolvedEvent events[PC_MAX_EVENTS_PER_DAY];
  const size_t n = pc_events_for_gregorian_date(gy, gm, gd, hijri_offset,
                                                events,
                                                PC_MAX_EVENTS_PER_DAY);
  for (size_t i = 0; i < n; i++) {
    if (events[i].event->holiday)
      return true;
  }
  return false;
}

bool
pc_date_is_holiday(int jy, int jm, int jd, int hijri_offset)
{
  PcDayInfo info;
  if (!pc_day_info(jy, jm, jd, hijri_offset, &info))
    return false;
  return info.is_holiday;
}

bool
pc_day_info(int jy, int jm, int jd, int hijri_offset, PcDayInfo *out)
{
  if (out == NULL || jm < 1 || jm > 12 || jd < 1
      || jd > pc_jalali_days_in_month(jy, jm))
    return false;

  memset(out, 0, sizeof(*out));
  out->year = jy;
  out->month = jm;
  out->day = jd;
  pc_jalali_to_gregorian(jy, jm, jd, &out->gy, &out->gm, &out->gd);

  const PcJalaliDate jd_info = pc_gregorian_to_jalali(out->gy, out->gm,
                                                      out->gd);
  out->weekday = jd_info.weekday;
  out->hijri = pc_gregorian_to_hijri_offset(out->gy, out->gm, out->gd,
                                            hijri_offset);

  PcResolvedEvent events[PC_MAX_EVENTS_PER_DAY];
  const size_t n = pc_events_for_jalali_date(jy, jm, jd, hijri_offset,
                                             events, PC_MAX_EVENTS_PER_DAY);
  out->has_events = n > 0;
  out->is_friday = out->weekday == 6;
  bool holiday_event = false;
  for (size_t i = 0; i < n; i++) {
    if (events[i].event->holiday) {
      holiday_event = true;
      break;
    }
  }
  out->is_holiday = out->is_friday || holiday_event;
  return true;
}

bool
pc_month_grid(int jy, int jm, int hijri_offset, PcDayInfo out[42])
{
  if (out == NULL || jm < 1 || jm > 12)
    return false;

  int gy = 0, gm = 0, gd = 0;
  pc_jalali_to_gregorian(jy, jm, 1, &gy, &gm, &gd);
  const PcJalaliDate first = pc_gregorian_to_jalali(gy, gm, gd);
  const int start_wday = first.weekday; /* 0 = Saturday ... 6 = Friday */

  int prev_month = jm - 1;
  int prev_year = jy;
  if (prev_month == 0) {
    prev_month = 12;
    prev_year--;
  }
  const int prev_days = pc_jalali_days_in_month(prev_year, prev_month);

  int next_month = jm + 1;
  int next_year = jy;
  if (next_month == 13) {
    next_month = 1;
    next_year++;
  }

  int idx = 0;
  for (int i = start_wday - 1; i >= 0 && idx < 42; i--) {
    if (!pc_day_info(prev_year, prev_month, prev_days - i, hijri_offset,
                     &out[idx]))
      return false;
    out[idx].other_month = true;
    idx++;
  }

  const int cur_days = pc_jalali_days_in_month(jy, jm);
  for (int day = 1; day <= cur_days && idx < 42; day++) {
    if (!pc_day_info(jy, jm, day, hijri_offset, &out[idx]))
      return false;
    out[idx].other_month = false;
    idx++;
  }

  int next_day = 1;
  while (idx < 42) {
    if (!pc_day_info(next_year, next_month, next_day, hijri_offset,
                     &out[idx]))
      return false;
    out[idx].other_month = true;
    next_day++;
    idx++;
  }
  return true;
}
