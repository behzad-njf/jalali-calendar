/* pc-format.h - Date text formatting for panel labels and tooltips
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_FORMAT_H
#define PC_FORMAT_H

#include <stddef.h>

#include "pc-hijri.h"
#include "pc-jalali.h"

typedef enum {
  PC_FORMAT_DAY_MONTH = 0,          /* ۱۲ تیر */
  PC_FORMAT_DAY_MONTH_YEAR,         /* ۱۲ تیر ۱۴۰۴ */
  PC_FORMAT_WEEKDAY_DAY_MONTH,      /* شنبه ۱۲ تیر */
  PC_FORMAT_WEEKDAY_DAY_MONTH_YEAR, /* شنبه ۱۲ تیر ۱۴۰۴ */
  PC_FORMAT_JALALI_HIJRI,           /* ۱۲ تیر | ۵ محرم */
  PC_FORMAT_DAY_ONLY,               /* ۱۲ */
  PC_FORMAT_MONTH_ONLY,             /* تیر */
  PC_FORMAT_FULL_DATES,             /* ۱۲ تیر ۱۴۰۴ | 1 Jul 2024 */
  PC_FORMAT_NUMERIC_DAY_MONTH,      /* ۰۴-۱۲ (rendered day-month in RTL) */
  PC_FORMAT_CUSTOM,                 /* user-defined format string */
  PC_FORMAT_COUNT
} PcDisplayFormat;

/* Preset format strings for indices 0 .. PC_FORMAT_CUSTOM-1. */
extern const char *const pc_preset_formats[PC_FORMAT_CUSTOM];

extern const char *const pc_gregorian_month_names_short[12];
extern const char *const pc_gregorian_month_names_full[12];

/* Expands %A %d %m %B %Y %y %hd %hB %hY %gd %gB %gY and %% into out. */
void pc_format_custom(const char *format, char *out, size_t out_size,
                      const PcJalaliDate *jd, const PcHijriDate *hd,
                      int gy, int gm, int gd);

/* Builds the panel label for a display format. custom_format is only used for
 * PC_FORMAT_CUSTOM; NULL or empty falls back to "%d %B". */
void pc_format_panel_label(int display_format, const char *custom_format,
                           char *out, size_t out_size,
                           const PcJalaliDate *jd, const PcHijriDate *hd,
                           int gy, int gm, int gd);

/* Full Jalali/Gregorian/Hijri tooltip text. */
void pc_format_tooltip(char *out, size_t out_size,
                       const PcJalaliDate *jd, const PcHijriDate *hd,
                       int gy, int gm, int gd);

#endif /* PC_FORMAT_H */
