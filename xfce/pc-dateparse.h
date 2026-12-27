/* pc-dateparse.h - Parse Jalali, Gregorian and Hijri date input
 *
 * Accepts numeric Y/M/D or D/M/Y dates separated by '/', '-', '.', ',' or
 * spaces, and forms with a localized month name such as "15 Tir 1404".
 * GLib-only so it can be tested headlessly.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_DATEPARSE_H
#define PC_DATEPARSE_H

#include <glib.h>

typedef enum {
  PC_DATE_AUTO = 0,
  PC_DATE_JALALI,
  PC_DATE_GREGORIAN,
  PC_DATE_HIJRI
} PcDateCalendar;

/* Parses text and writes the corresponding Jalali date. For Hijri input the
 * configured displayed Hijri offset is taken into account. Returns TRUE on a
 * valid date. */
gboolean pc_date_parse(const char *text, PcDateCalendar calendar,
                       int hijri_offset, int *jy, int *jm, int *jd);

#endif /* PC_DATEPARSE_H */
