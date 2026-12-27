/* pc-format.c - Date text formatting for panel labels and tooltips
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-format.h"
#include "pc-i18n.h"

#include <stdio.h>
#include <string.h>

const char *const pc_preset_formats[PC_FORMAT_CUSTOM] = {
  "%d %B",                      /* PC_FORMAT_DAY_MONTH */
  "%d %B %Y",                   /* PC_FORMAT_DAY_MONTH_YEAR */
  "%A %d %B",                   /* PC_FORMAT_WEEKDAY_DAY_MONTH */
  "%A %d %B %Y",                /* PC_FORMAT_WEEKDAY_DAY_MONTH_YEAR */
  "%d %B | %hd %hB",            /* PC_FORMAT_JALALI_HIJRI */
  "%d",                         /* PC_FORMAT_DAY_ONLY */
  "%B",                         /* PC_FORMAT_MONTH_ONLY */
  "%d %B %Y | %gd %gB %gY",     /* PC_FORMAT_FULL_DATES */
  "%m-%d",                      /* PC_FORMAT_NUMERIC_DAY_MONTH */
};

const char *const pc_gregorian_month_names_short[12] = {
  "Jan", "Feb", "Mar", "Apr", "May", "Jun",
  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};

const char *const pc_gregorian_month_names_full[12] = {
  "January", "February", "March", "April", "May", "June",
  "July", "August", "September", "October", "November", "December",
};

static int
month_index(int month)
{
  return (month >= 1 && month <= 12) ? month - 1 : 0;
}

static int
weekday_index(int weekday)
{
  return (weekday >= 0 && weekday <= 6) ? weekday : 0;
}

static void
copy_text(char *dst, size_t dst_size, const char *src)
{
  if (dst_size == 0)
    return;
  if (src == NULL) {
    dst[0] = '\0';
    return;
  }
  const size_t len = strlen(src);
  const size_t n = (len < dst_size - 1) ? len : dst_size - 1;
  memcpy(dst, src, n);
  dst[n] = '\0';
}

static void
buf_append(char *out, size_t out_size, size_t *pos, const char *text)
{
  if (out == NULL || out_size == 0 || text == NULL)
    return;
  if (*pos >= out_size - 1)
    return;

  const size_t avail = out_size - 1 - *pos;
  const size_t len = strlen(text);
  size_t n = (len < avail) ? len : avail;
  if (n < len) {
    /* Do not split a UTF-8 multi-byte sequence at the truncation point. */
    while (n > 0 && ((unsigned char)text[n] & 0xC0) == 0x80)
      n--;
  }
  memcpy(out + *pos, text, n);
  *pos += n;
  out[*pos] = '\0';
}

static void
digits_two(int number, char *buf, size_t buflen)
{
  if (!pc_i18n_use_persian_digits()) {
    snprintf(buf, buflen, "%02d", number);
    return;
  }
  if (number >= 0 && number < 10) {
    char tmp[16];
    pc_to_persian_digits(number, tmp, sizeof(tmp));
    snprintf(buf, buflen, "۰%s", tmp);
  } else {
    pc_to_persian_digits(number, buf, buflen);
  }
}

void
pc_format_custom(const char *format, char *out, size_t out_size,
                 const PcJalaliDate *jd, const PcHijriDate *hd,
                 int gy, int gm, int gd)
{
  if (out == NULL || out_size == 0)
    return;

  out[0] = '\0';
  if (format == NULL || jd == NULL || hd == NULL)
    return;

  size_t pos = 0;

  for (const char *f = format; *f != '\0';) {
    if (*f == '%' && f[1] != '\0') {
      f++; /* skip '%' */
      char val[64];
      val[0] = '\0';

      if (*f == 'd') {
        pc_to_persian_digits(jd->day, val, sizeof(val));
      } else if (*f == 'm') {
        digits_two(jd->month, val, sizeof(val));
      } else if (*f == 'B') {
        copy_text(val, sizeof(val),
                  pc_tr(pc_jalali_month_names[month_index(jd->month)]));
      } else if (*f == 'Y') {
        pc_to_persian_digits(jd->year, val, sizeof(val));
      } else if (*f == 'y') {
        digits_two(jd->year % 100, val, sizeof(val));
      } else if (*f == 'A') {
        copy_text(val, sizeof(val),
                  pc_tr(pc_jalali_weekday_names[weekday_index(jd->weekday)]));
      } else if (*f == 'h' && f[1] != '\0') {
        f++; /* skip 'h' */
        if (*f == 'd') {
          pc_to_persian_digits(hd->day, val, sizeof(val));
        } else if (*f == 'm') {
          digits_two(hd->month, val, sizeof(val));
        } else if (*f == 'B') {
          copy_text(val, sizeof(val),
                    pc_tr(pc_hijri_month_names[month_index(hd->month)]));
        } else if (*f == 'Y') {
          pc_to_persian_digits(hd->year, val, sizeof(val));
        } else {
          snprintf(val, sizeof(val), "%%h%c", *f);
        }
      } else if (*f == 'g' && f[1] != '\0') {
        f++; /* skip 'g' */
        if (*f == 'd') {
          snprintf(val, sizeof(val), "%d", gd);
        } else if (*f == 'm') {
          snprintf(val, sizeof(val), "%02d", gm);
        } else if (*f == 'B') {
          copy_text(val, sizeof(val),
                    pc_gregorian_month_names_short[month_index(gm)]);
        } else if (*f == 'Y') {
          snprintf(val, sizeof(val), "%d", gy);
        } else {
          snprintf(val, sizeof(val), "%%g%c", *f);
        }
      } else if (*f == '%') {
        copy_text(val, sizeof(val), "%");
      } else {
        snprintf(val, sizeof(val), "%%%c", *f);
      }

      buf_append(out, out_size, &pos, val);
      f++;
    } else {
      const char literal[2] = { *f, '\0' };
      buf_append(out, out_size, &pos, literal);
      f++;
    }
  }
}

void
pc_format_panel_label(int display_format, const char *custom_format,
                      char *out, size_t out_size,
                      const PcJalaliDate *jd, const PcHijriDate *hd,
                      int gy, int gm, int gd)
{
  if (out == NULL || out_size == 0)
    return;

  out[0] = '\0';
  if (jd == NULL || hd == NULL)
    return;

  switch (display_format) {
    case PC_FORMAT_DAY_MONTH_YEAR:
      pc_format_custom("%d %B %Y", out, out_size, jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_WEEKDAY_DAY_MONTH:
      pc_format_custom("%A %d %B", out, out_size, jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_WEEKDAY_DAY_MONTH_YEAR:
      pc_format_custom("%A %d %B %Y", out, out_size, jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_JALALI_HIJRI:
      pc_format_custom("%d %B | %hd %hB", out, out_size, jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_DAY_ONLY:
      pc_format_custom("%d", out, out_size, jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_MONTH_ONLY:
      pc_format_custom("%B", out, out_size, jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_FULL_DATES:
      pc_format_custom("%d %B %Y | %gd %gB %gY", out, out_size,
                       jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_NUMERIC_DAY_MONTH: {
      char day_buf[16];
      char month_buf[16];
      char day_padded[32];
      char month_padded[32];

      pc_to_persian_digits(jd->day, day_buf, sizeof(day_buf));
      pc_to_persian_digits(jd->month, month_buf, sizeof(month_buf));
      const char *zero = pc_i18n_use_persian_digits() ? "۰" : "0";

      if (jd->day < 10)
        snprintf(day_padded, sizeof(day_padded), "%s%s", zero, day_buf);
      else
        copy_text(day_padded, sizeof(day_padded), day_buf);
      if (jd->month < 10)
        snprintf(month_padded, sizeof(month_padded), "%s%s", zero, month_buf);
      else
        copy_text(month_padded, sizeof(month_padded), month_buf);

      /* Month first in memory so RTL rendering shows day-month visually. */
      snprintf(out, out_size, "%s-%s", month_padded, day_padded);
      break;
    }

    case PC_FORMAT_CUSTOM:
      if (custom_format != NULL && custom_format[0] != '\0')
        pc_format_custom(custom_format, out, out_size, jd, hd, gy, gm, gd);
      else
        pc_format_custom("%d %B", out, out_size, jd, hd, gy, gm, gd);
      break;

    case PC_FORMAT_DAY_MONTH:
    default:
      pc_format_custom("%d %B", out, out_size, jd, hd, gy, gm, gd);
      break;
  }
}

void
pc_format_tooltip(char *out, size_t out_size,
                  const PcJalaliDate *jd, const PcHijriDate *hd,
                  int gy, int gm, int gd)
{
  char day_buf[16];
  char year_buf[16];
  char hd_day_buf[16];
  char hd_year_buf[16];

  if (out == NULL || out_size == 0)
    return;

  out[0] = '\0';
  if (jd == NULL || hd == NULL)
    return;

  pc_to_persian_digits(jd->day, day_buf, sizeof(day_buf));
  pc_to_persian_digits(jd->year, year_buf, sizeof(year_buf));
  pc_to_persian_digits(hd->day, hd_day_buf, sizeof(hd_day_buf));
  pc_to_persian_digits(hd->year, hd_year_buf, sizeof(hd_year_buf));

  snprintf(out, out_size,
           "%s: %s %s\n"
           "%s: %s %s %s %s\n"
           "%s: %d/%d/%d\n"
           "%s: %s %s %s",
           pc_tr("ماه جاری"),
           pc_tr(pc_jalali_month_names[month_index(jd->month)]), year_buf,
           pc_tr("تقویم خورشیدی"),
           pc_tr(pc_jalali_weekday_names[weekday_index(jd->weekday)]),
           day_buf,
           pc_tr(pc_jalali_month_names[month_index(jd->month)]),
           year_buf,
           pc_tr("تقویم میلادی"),
           gy, gm, gd,
           pc_tr("تقویم قمری"),
           hd_day_buf,
           pc_tr(pc_hijri_month_names[month_index(hd->month)]),
           hd_year_buf);
}
