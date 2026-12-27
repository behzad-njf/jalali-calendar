/* pc-jalali.c - Jalali (Persian) calendar conversions
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-jalali.h"
#include "pc-i18n.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const char *const pc_jalali_month_names[12] = {
  "فروردین", "اردیبهشت", "خرداد", "تیر", "مرداد", "شهریور",
  "مهر", "آبان", "آذر", "دی", "بهمن", "اسفند",
};

const char *const pc_jalali_weekday_names[7] = {
  "شنبه", "یکشنبه", "دوشنبه", "سه‌شنبه", "چهارشنبه", "پنج‌شنبه", "جمعه",
};

bool
pc_jalali_is_leap(int jy)
{
  /* Consistent with the 33-year cycle used by the conversion algorithm above:
   * eight leap years per cycle at remainders 0, 4, 8, 12, 16, 20, 24, 28. */
  int r = (jy - 979) % 33;
  if (r < 0)
    r += 33;
  /* Eight leap years per 33-year cycle: remainders 0, 4, ..., 28. */
  return (r % 4) == 0 && r != 32;
}

int
pc_jalali_days_in_month(int jy, int jm)
{
  if (jm >= 1 && jm <= 6)
    return 31;
  if (jm >= 7 && jm <= 11)
    return 30;
  if (jm == 12)
    return pc_jalali_is_leap(jy) ? 30 : 29;
  return 0;
}

PcJalaliDate
pc_gregorian_to_jalali(int gy, int gm, int gd)
{
  static const int g_days_in_month[12] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31,
  };
  PcJalaliDate jd = { 0 };

  const int64_t gy2 = (int64_t)gy - 1600;
  const int64_t gm2 = (int64_t)gm - 1;
  const int64_t gd2 = (int64_t)gd - 1;

  int64_t g_day_no = 365 * gy2 + (gy2 + 3) / 4 - (gy2 + 99) / 100
                     + (gy2 + 399) / 400;
  for (int i = 0; i < gm2 && i < 12; ++i)
    g_day_no += g_days_in_month[i];
  if (gm2 > 1 && ((gy % 4 == 0 && gy % 100 != 0) || gy % 400 == 0))
    g_day_no++;
  g_day_no += gd2;

  int64_t j_day_no = g_day_no - 79;
  const int64_t j_np = j_day_no / 12053; /* 12053 = 33 * 365 + 8 */
  j_day_no %= 12053;

  int64_t jy2 = 979 + 33 * j_np + 4 * (j_day_no / 1461);
  j_day_no %= 1461;

  if (j_day_no >= 366) {
    jy2 += (j_day_no - 1) / 365;
    j_day_no = (j_day_no - 1) % 365;
  }

  int jm2 = 0;
  for (int i = 0; i < 11; ++i) {
    const int days = (i < 6) ? 31 : 30;
    if (j_day_no < days)
      break;
    j_day_no -= days;
    jm2++;
  }

  jd.year = (int)jy2;
  jd.month = jm2 + 1;
  jd.day = (int)j_day_no + 1;

  /* Gregorian-to-JDN, then map to Saturday-first weekday. */
  const int64_t a = (14 - gm) / 12;
  const int64_t y = (int64_t)gy + 4800 - a;
  const int64_t m = (int64_t)gm + 12 * a - 3;
  const int64_t jdn = gd + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100
                      + y / 400 - 32045;
  jd.weekday = (int)((jdn + 2) % 7);

  return jd;
}

void
pc_jalali_to_gregorian(int jy, int jm, int jd, int *gy, int *gm, int *gd)
{
  const int64_t jy2 = (int64_t)jy - 979;
  const int64_t jm2 = (int64_t)jm - 1;
  const int64_t jd2 = (int64_t)jd - 1;

  int64_t j_day_no = 365 * jy2 + (jy2 / 33) * 8 + ((jy2 % 33) + 3) / 4;
  for (int i = 0; i < jm2; ++i)
    j_day_no += (i < 6) ? 31 : 30;
  j_day_no += jd2;

  int64_t g_day_no = j_day_no + 79;

  int64_t gy2 = 1600 + 400 * (g_day_no / 146097);
  g_day_no %= 146097;

  int64_t leap = 1;
  if (g_day_no >= 36525) {
    g_day_no--;
    gy2 += 100 * (g_day_no / 36524);
    g_day_no %= 36524;
    if (g_day_no >= 365)
      g_day_no++;
    else
      leap = 0;
  }

  gy2 += 4 * (g_day_no / 1461);
  g_day_no %= 1461;

  if (g_day_no >= 366) {
    leap = 0;
    g_day_no--;
    gy2 += g_day_no / 365;
    g_day_no %= 365;
  }

  int g_days_in_month[12] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31,
  };
  if (leap && ((gy2 % 4 == 0 && gy2 % 100 != 0) || gy2 % 400 == 0))
    g_days_in_month[1] = 29;

  int gm2 = 0;
  for (int i = 0; i < 12; ++i) {
    if (g_day_no < g_days_in_month[i])
      break;
    g_day_no -= g_days_in_month[i];
    gm2++;
  }

  if (gy != NULL)
    *gy = (int)gy2;
  if (gm != NULL)
    *gm = gm2 + 1;
  if (gd != NULL)
    *gd = (int)g_day_no + 1;
}

void
pc_to_persian_digits(int number, char *buf, size_t buflen)
{
  char temp[32];

  if (buf == NULL || buflen == 0)
    return;

  const int written = snprintf(temp, sizeof(temp), "%d", number);
  if (written < 0) {
    buf[0] = '\0';
    return;
  }

  if (!pc_i18n_use_persian_digits()) {
    const size_t len = strlen(temp);
    const size_t n = (len < buflen - 1) ? len : buflen - 1;
    memcpy(buf, temp, n);
    buf[n] = '\0';
    return;
  }

  size_t pos = 0;
  for (size_t i = 0; temp[i] != '\0'; i++) {
    const unsigned char c = (unsigned char)temp[i];
    if (c >= '0' && c <= '9') {
      /* Persian digits U+06F0..U+06F9 are UTF-8 DB B0..DB B9. */
      if (pos + 2 >= buflen)
        break;
      buf[pos++] = (char)0xDB;
      buf[pos++] = (char)(0xB0 + (c - '0'));
    } else {
      if (pos + 1 >= buflen)
        break;
      buf[pos++] = (char)c;
    }
  }
  buf[pos] = '\0';
}
