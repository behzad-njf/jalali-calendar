/* pc-jalali.h - Jalali (Persian) calendar conversions
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_JALALI_H
#define PC_JALALI_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
  int year;
  int month;   /* 1..12 */
  int day;     /* 1..31 */
  int weekday; /* 0 = Saturday ... 6 = Friday */
} PcJalaliDate;

/* Index 0 = Farvardin .. index 11 = Esfand */
extern const char *const pc_jalali_month_names[12];

/* Index 0 = Saturday .. index 6 = Friday */
extern const char *const pc_jalali_weekday_names[7];

bool pc_jalali_is_leap(int jy);
int pc_jalali_days_in_month(int jy, int jm);
PcJalaliDate pc_gregorian_to_jalali(int gy, int gm, int gd);
void pc_jalali_to_gregorian(int jy, int jm, int jd, int *gy, int *gm, int *gd);

/* Writes a UTF-8 string of Persian digits into buf. Always NUL-terminates
 * when buflen > 0 and truncates safely on short buffers. */
void pc_to_persian_digits(int number, char *buf, size_t buflen);

#endif /* PC_JALALI_H */
