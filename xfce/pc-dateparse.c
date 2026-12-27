/* pc-dateparse.c - Parse Jalali, Gregorian and Hijri date input
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-dateparse.h"

#include <string.h>

#include "pc-calendar.h"

static gchar *
normalize_digits(const char *text)
{
  if (text == NULL)
    return g_strdup("");

  GString *out = g_string_new(NULL);
  const unsigned char *p = (const unsigned char *)text;
  while (*p != '\0') {
    if (p[0] == 0xDB && p[1] >= 0xB0 && p[1] <= 0xB9) {
      g_string_append_c(out, (char)('0' + (p[1] - 0xB0)));
      p += 2;
    } else if (p[0] == 0xD9 && p[1] >= 0xA0 && p[1] <= 0xA9) {
      g_string_append_c(out, (char)('0' + (p[1] - 0xA0)));
      p += 2;
    } else {
      g_string_append_c(out, (char)*p);
      p++;
    }
  }
  return g_string_free(out, FALSE);
}

static gboolean
is_separator(char c)
{
  return g_ascii_isspace(c) || c == '/' || c == '-' || c == '.' || c == ',';
}

static gboolean
is_number(const char *token)
{
  if (token == NULL || token[0] == '\0')
    return FALSE;
  for (const char *p = token; *p != '\0'; p++) {
    if (!g_ascii_isdigit(*p))
      return FALSE;
  }
  return TRUE;
}

static int
token_count(const char *text, char tokens[3][64])
{
  int count = 0;
  const char *p = text;
  while (*p != '\0') {
    while (*p != '\0' && is_separator(*p))
      p++;
    if (*p == '\0')
      break;
    if (count >= 3)
      return count + 1; /* too many fields */
    size_t len = 0;
    while (*p != '\0' && !is_separator(*p)) {
      if (len + 1 < sizeof(tokens[0]))
        tokens[count][len++] = *p;
      p++;
    }
    tokens[count][len] = '\0';
    count++;
  }
  return count;
}

static gboolean
name_matches(const char *token, const char *name)
{
  if (token == NULL || name == NULL)
    return FALSE;
  if (g_ascii_strcasecmp(token, name) == 0)
    return TRUE;
  const char *translated = pc_tr(name);
  return translated != NULL && g_ascii_strcasecmp(token, translated) == 0;
}

/* Returns calendar family and 1-based month for a month token. */
static gboolean
match_month_name(const char *token, PcDateCalendar *family, int *month)
{
  if (token == NULL)
    return FALSE;

  for (int m = 0; m < 12; m++) {
    if (name_matches(token, pc_jalali_month_names[m])) {
      if (family != NULL)
        *family = PC_DATE_JALALI;
      if (month != NULL)
        *month = m + 1;
      return TRUE;
    }
  }
  for (int m = 0; m < 12; m++) {
    if (name_matches(token, pc_hijri_month_names[m])) {
      if (family != NULL)
        *family = PC_DATE_HIJRI;
      if (month != NULL)
        *month = m + 1;
      return TRUE;
    }
  }
  for (int m = 0; m < 12; m++) {
    if (name_matches(token, pc_gregorian_month_names_full[m])
        || name_matches(token, pc_gregorian_month_names_short[m])) {
      if (family != NULL)
        *family = PC_DATE_GREGORIAN;
      if (month != NULL)
        *month = m + 1;
      return TRUE;
    }
  }
  return FALSE;
}

static gboolean
gregorian_is_leap(int year)
{
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int
gregorian_days_in_month(int year, int month)
{
  static const int days[12] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31,
  };
  if (month < 1 || month > 12)
    return 0;
  if (month == 2 && gregorian_is_leap(year))
    return 29;
  return days[month - 1];
}

static PcDateCalendar
detect_family(int year)
{
  if (year >= 1700)
    return PC_DATE_GREGORIAN;
  if (year >= 1300)
    return PC_DATE_JALALI;
  return PC_DATE_HIJRI;
}

static gboolean
convert_to_jalali(PcDateCalendar family, int year, int month, int day,
                  int hijri_offset, int *jy, int *jm, int *jd)
{
  if (family == PC_DATE_JALALI) {
    if (year < 1 || year > 9999 || month < 1 || month > 12)
      return FALSE;
    if (day < 1 || day > pc_jalali_days_in_month(year, month))
      return FALSE;
    if (jy != NULL)
      *jy = year;
    if (jm != NULL)
      *jm = month;
    if (jd != NULL)
      *jd = day;
    return TRUE;
  }

  if (family == PC_DATE_GREGORIAN) {
    if (year < 1 || year > 9999 || month < 1 || month > 12)
      return FALSE;
    if (day < 1 || day > gregorian_days_in_month(year, month))
      return FALSE;
    const PcJalaliDate j = pc_gregorian_to_jalali(year, month, day);
    if (jy != NULL)
      *jy = j.year;
    if (jm != NULL)
      *jm = j.month;
    if (jd != NULL)
      *jd = j.day;
    return TRUE;
  }

  if (family == PC_DATE_HIJRI) {
    if (year < 1 || year > 3000 || month < 1 || month > 12)
      return FALSE;
    if (day < 1 || day > pc_hijri_days_in_month(year, month))
      return FALSE;
    const long hijri_jdn = pc_hijri_to_jdn(year, month, day);
    const long greg_jdn = hijri_jdn - (long)hijri_offset;
    int gy = 0, gm = 0, gd = 0;
    pc_jdn_to_gregorian(greg_jdn, &gy, &gm, &gd);
    const PcJalaliDate j = pc_gregorian_to_jalali(gy, gm, gd);
    if (jy != NULL)
      *jy = j.year;
    if (jm != NULL)
      *jm = j.month;
    if (jd != NULL)
      *jd = j.day;
    return TRUE;
  }

  return FALSE;
}

gboolean
pc_date_parse(const char *text, PcDateCalendar calendar, int hijri_offset,
              int *jy, int *jm, int *jd)
{
  if (text == NULL || text[0] == '\0')
    return FALSE;

  g_autofree gchar *normalized = normalize_digits(text);
  g_autofree gchar *trimmed = g_strstrip(g_strdup(normalized));
  if (trimmed[0] == '\0')
    return FALSE;

  char tokens[3][64];
  if (token_count(trimmed, tokens) != 3)
    return FALSE;

  int year = 0, month = 0, day = 0;
  PcDateCalendar named_family = PC_DATE_AUTO;
  gboolean has_name = FALSE;
  int name_index = -1;
  int numeric[3] = { 0, 0, 0 };
  gboolean numeric_valid[3] = { FALSE, FALSE, FALSE };

  for (int i = 0; i < 3; i++) {
    if (is_number(tokens[i])) {
      if (strlen(tokens[i]) > 4)
        return FALSE;
      numeric[i] = (int)g_ascii_strtoll(tokens[i], NULL, 10);
      numeric_valid[i] = TRUE;
    } else if (match_month_name(tokens[i], &named_family, &month)) {
      has_name = TRUE;
      name_index = i;
    } else {
      return FALSE;
    }
  }

  if (has_name) {
    if (calendar != PC_DATE_AUTO && calendar != named_family)
      return FALSE;
    const int first = (name_index == 0) ? 1 : 0;
    const int second = (name_index == 2) ? 1 : 2;
    if (!numeric_valid[first] || !numeric_valid[second])
      return FALSE;
    const int a = numeric[first];
    const int b = numeric[second];
    if (a > 31) {
      year = a;
      day = b;
    } else if (b > 31) {
      year = b;
      day = a;
    } else {
      return FALSE;
    }
    PcDateCalendar family = calendar != PC_DATE_AUTO ? calendar : named_family;
    return convert_to_jalali(family, year, month, day, hijri_offset,
                             jy, jm, jd);
  }

  for (int i = 0; i < 3; i++) {
    if (!numeric_valid[i])
      return FALSE;
  }

  /* Year-first Y/M/D is the common case; also accept D/M/Y when the first
   * field cannot be a year. */
  if (numeric[0] > 31) {
    year = numeric[0];
    month = numeric[1];
    day = numeric[2];
  } else if (numeric[2] > 31) {
    year = numeric[2];
    month = numeric[1];
    day = numeric[0];
  } else {
    return FALSE;
  }

  PcDateCalendar family = calendar != PC_DATE_AUTO ? calendar
                                                   : detect_family(year);
  return convert_to_jalali(family, year, month, day, hijri_offset,
                           jy, jm, jd);
}
