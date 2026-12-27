/* pc-user-events.c - User-defined events stored in an INI file
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-user-events.h"

#include <errno.h>
#include <string.h>

void
pc_user_event_free(gpointer data)
{
  PcUserEvent *event = data;
  if (event == NULL)
    return;
  g_free(event->title);
  g_free(event->note);
  g_free(event);
}

PcUserEvents *
pc_user_events_new(void)
{
  return g_ptr_array_new_with_free_func(pc_user_event_free);
}

void
pc_user_events_clear(PcUserEvents *events)
{
  if (events != NULL)
    g_ptr_array_set_size(events, 0);
}

char *
pc_user_events_default_path(void)
{
  return g_build_filename(g_get_user_config_dir(), "xfce4",
                          "persian-calendar", "events.ini", NULL);
}

const char *
pc_user_event_calendar_code(PcUserEventCalendar calendar)
{
  switch (calendar) {
    case PC_USER_EVENT_HIJRI:
      return "hijri";
    case PC_USER_EVENT_GREGORIAN:
      return "gregorian";
    case PC_USER_EVENT_JALALI:
    default:
      return "jalali";
  }
}

const char *
pc_user_event_calendar_label(PcUserEventCalendar calendar)
{
  switch (calendar) {
    case PC_USER_EVENT_HIJRI:
      return "قمری";
    case PC_USER_EVENT_GREGORIAN:
      return "میلادی";
    case PC_USER_EVENT_JALALI:
    default:
      return "شمسی";
  }
}

int
pc_user_event_max_day(PcUserEventCalendar calendar, int year, int month)
{
  if (month < 1 || month > 12)
    return 0;

  if (calendar == PC_USER_EVENT_HIJRI)
    return 30;

  if (calendar == PC_USER_EVENT_JALALI) {
    if (month >= 1 && month <= 6)
      return 31;
    if (month >= 7 && month <= 11)
      return 30;
    if (year == 0)
      return 30; /* allow day 30 for leap years when recurring */
    return pc_jalali_is_leap(year) ? 30 : 29;
  }

  static const int g_days[12] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31,
  };
  int max_day = g_days[month - 1];
  if (month == 2 && (year == 0
                     || (year % 4 == 0 && year % 100 != 0)
                     || year % 400 == 0))
    max_day = 29;
  return max_day;
}

gboolean
pc_user_event_is_valid(PcUserEventCalendar calendar, int year,
                       int month, int day)
{
  if (year < 0 || month < 1 || month > 12)
    return FALSE;
  const int max_day = pc_user_event_max_day(calendar, year, month);
  return day >= 1 && day <= max_day;
}

gboolean
pc_user_event_set(PcUserEvent *event, PcUserEventCalendar calendar,
                  int year, int month, int day,
                  const char *title, const char *note, gboolean holiday)
{
  if (event == NULL || title == NULL || title[0] == '\0')
    return FALSE;
  if (!pc_user_event_is_valid(calendar, year, month, day))
    return FALSE;

  event->calendar = calendar;
  event->year = year;
  event->month = month;
  event->day = day;
  g_free(event->title);
  event->title = g_strdup(title);
  g_free(event->note);
  event->note = (note != NULL && note[0] != '\0') ? g_strdup(note) : NULL;
  event->holiday = holiday ? TRUE : FALSE;
  return TRUE;
}

PcUserEvent *
pc_user_events_add(PcUserEvents *events, PcUserEventCalendar calendar,
                   int year, int month, int day,
                   const char *title, const char *note, gboolean holiday)
{
  if (events == NULL)
    return NULL;
  PcUserEvent *event = g_new0(PcUserEvent, 1);
  if (!pc_user_event_set(event, calendar, year, month, day,
                         title, note, holiday)) {
    pc_user_event_free(event);
    return NULL;
  }
  g_ptr_array_add(events, event);
  return event;
}

void
pc_user_events_remove(PcUserEvents *events, guint index)
{
  if (events == NULL || index >= events->len)
    return;
  g_ptr_array_remove_index(events, index);
}

static gboolean
event_date_is_separator(char c)
{
  return g_ascii_isspace(c) || c == '/' || c == '-' || c == '.'
         || c == ',';
}

static gboolean
event_date_tokens(const char *text, char tokens[3][32], int *count)
{
  if (text == NULL)
    return FALSE;

  GString *normalized = g_string_new(NULL);
  const unsigned char *p = (const unsigned char *)text;
  while (*p != '\0') {
    if (p[0] == 0xDB && p[1] >= 0xB0 && p[1] <= 0xB9) {
      g_string_append_c(normalized, (char)('0' + (p[1] - 0xB0)));
      p += 2;
    } else if (p[0] == 0xD9 && p[1] >= 0xA0 && p[1] <= 0xA9) {
      g_string_append_c(normalized, (char)('0' + (p[1] - 0xA0)));
      p += 2;
    } else {
      g_string_append_c(normalized, (char)*p);
      p++;
    }
  }

  int n = 0;
  const char *q = normalized->str;
  while (*q != '\0') {
    while (*q != '\0' && event_date_is_separator(*q))
      q++;
    if (*q == '\0')
      break;
    if (n >= 3) {
      g_string_free(normalized, TRUE);
      return FALSE;
    }
    size_t len = 0;
    while (*q != '\0' && !event_date_is_separator(*q)) {
      if (!g_ascii_isdigit(*q) || len + 1 >= 32) {
        g_string_free(normalized, TRUE);
        return FALSE;
      }
      tokens[n][len++] = *q++;
    }
    tokens[n][len] = '\0';
    n++;
  }
  g_string_free(normalized, TRUE);

  if (n < 2 || n > 3)
    return FALSE;
  *count = n;
  return TRUE;
}

gboolean
pc_user_event_parse_date(const char *text, PcUserEventCalendar calendar,
                         gboolean recurring, int *year, int *month, int *day)
{
  if (year == NULL || month == NULL || day == NULL)
    return FALSE;

  char tokens[3][32];
  int count = 0;
  if (!event_date_tokens(text, tokens, &count))
    return FALSE;

  if (count == 2) {
    if (!recurring)
      return FALSE;
    const int m = (int)g_ascii_strtoll(tokens[0], NULL, 10);
    const int d = (int)g_ascii_strtoll(tokens[1], NULL, 10);
    if (m < 1 || m > 12)
      return FALSE;
    if (!pc_user_event_is_valid(calendar, 0, m, d))
      return FALSE;
    if (*year < 1)
      *year = 1;
    *month = m;
    *day = d;
    return TRUE;
  }

  const long v0 = g_ascii_strtoll(tokens[0], NULL, 10);
  const long v1 = g_ascii_strtoll(tokens[1], NULL, 10);
  const long v2 = g_ascii_strtoll(tokens[2], NULL, 10);
  int p_year = 0;
  int m = 0;
  int d = 0;
  if (v0 > 31) {
    p_year = (int)v0;
    m = (int)v1;
    d = (int)v2;
  } else if (v2 > 31) {
    d = (int)v0;
    m = (int)v1;
    p_year = (int)v2;
  } else {
    return FALSE;
  }
  if (m < 1 || m > 12)
    return FALSE;

  if (recurring) {
    if (!pc_user_event_is_valid(calendar, 0, m, d))
      return FALSE;
    if (*year < 1)
      *year = (p_year >= 1 && p_year <= 9999) ? p_year : 1;
    *month = m;
    *day = d;
    return TRUE;
  }

  if (p_year < 1 || p_year > 9999)
    return FALSE;
  if (!pc_user_event_is_valid(calendar, p_year, m, d))
    return FALSE;
  *year = p_year;
  *month = m;
  *day = d;
  return TRUE;
}

static PcUserEventCalendar
parse_calendar(const char *code)
{
  if (code != NULL) {
    if (g_ascii_strcasecmp(code, "hijri") == 0)
      return PC_USER_EVENT_HIJRI;
    if (g_ascii_strcasecmp(code, "gregorian") == 0)
      return PC_USER_EVENT_GREGORIAN;
  }
  return PC_USER_EVENT_JALALI;
}

gboolean
pc_user_events_load_file(PcUserEvents *events, const char *path,
                         GError **error)
{
  if (events == NULL || path == NULL) {
    g_set_error(error, G_FILE_ERROR, G_FILE_ERROR_INVAL,
                "Invalid user events path");
    return FALSE;
  }

  pc_user_events_clear(events);
  if (!g_file_test(path, G_FILE_TEST_EXISTS))
    return TRUE;

  g_autoptr(GKeyFile) kf = g_key_file_new();
  if (!g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, error))
    return FALSE;

  g_auto(GStrv) groups = g_key_file_get_groups(kf, NULL);
  for (size_t i = 0; groups != NULL && groups[i] != NULL; i++) {
    if (!g_str_has_prefix(groups[i], "event"))
      continue;

    g_autofree gchar *cal = g_key_file_get_string(kf, groups[i],
                                                  "calendar", NULL);
    g_autofree gchar *title = g_key_file_get_string(kf, groups[i],
                                                    "title", NULL);
    g_autofree gchar *note = g_key_file_get_string(kf, groups[i],
                                                   "note", NULL);
    const PcUserEventCalendar calendar = parse_calendar(cal);
    const int year = g_key_file_get_integer(kf, groups[i], "year", NULL);
    const int month = g_key_file_get_integer(kf, groups[i], "month", NULL);
    const int day = g_key_file_get_integer(kf, groups[i], "day", NULL);
    const gboolean holiday = g_key_file_get_boolean(kf, groups[i],
                                                    "holiday", NULL);

    if (title == NULL || title[0] == '\0')
      continue;
    if (!pc_user_events_add(events, calendar, year, month, day,
                            title, note, holiday)) {
      g_warning("Persian Calendar: ignoring invalid user event in %s (%s)",
                path, groups[i]);
    }
  }
  return TRUE;
}

gboolean
pc_user_events_save_file(const PcUserEvents *events, const char *path,
                         GError **error)
{
  if (events == NULL || path == NULL) {
    g_set_error(error, G_FILE_ERROR, G_FILE_ERROR_INVAL,
                "Invalid user events path");
    return FALSE;
  }

  g_autoptr(GKeyFile) kf = g_key_file_new();
  for (guint i = 0; i < events->len; i++) {
    const PcUserEvent *event = g_ptr_array_index(events, i);
    g_autofree gchar *group = g_strdup_printf("event%u", i + 1);
    g_key_file_set_string(kf, group, "calendar",
                          pc_user_event_calendar_code(event->calendar));
    g_key_file_set_integer(kf, group, "year", event->year);
    g_key_file_set_integer(kf, group, "month", event->month);
    g_key_file_set_integer(kf, group, "day", event->day);
    g_key_file_set_string(kf, group, "title", event->title);
    g_key_file_set_string(kf, group, "note",
                          event->note != NULL ? event->note : "");
    g_key_file_set_boolean(kf, group, "holiday", event->holiday);
  }

  g_autofree gchar *dir = g_path_get_dirname(path);
  if (g_mkdir_with_parents(dir, 0700) != 0) {
    g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno),
                "Could not create directory %s", dir);
    return FALSE;
  }

  gsize length = 0;
  g_autofree gchar *data = g_key_file_to_data(kf, &length, error);
  if (data == NULL)
    return FALSE;
  return g_file_set_contents(path, data, (gssize)length, error);
}

gboolean
pc_user_events_load(PcUserEvents *events, GError **error)
{
  g_autofree gchar *path = pc_user_events_default_path();
  return pc_user_events_load_file(events, path, error);
}

gboolean
pc_user_events_save(const PcUserEvents *events, GError **error)
{
  g_autofree gchar *path = pc_user_events_default_path();
  return pc_user_events_save_file(events, path, error);
}

gboolean
pc_user_event_matches(const PcUserEvent *event, const PcDayInfo *day)
{
  if (event == NULL || day == NULL)
    return FALSE;

  switch (event->calendar) {
    case PC_USER_EVENT_JALALI:
      if (event->month != day->month || event->day != day->day)
        return FALSE;
      return event->year == 0 || event->year == day->year;

    case PC_USER_EVENT_HIJRI:
      if (event->month != day->hijri.month || event->day != day->hijri.day)
        return FALSE;
      return event->year == 0 || event->year == day->hijri.year;

    case PC_USER_EVENT_GREGORIAN:
      if (event->month != day->gm || event->day != day->gd)
        return FALSE;
      return event->year == 0 || event->year == day->gy;
  }
  return FALSE;
}

gboolean
pc_user_events_day_has_holiday(const PcUserEvents *events,
                               const PcDayInfo *day)
{
  if (events == NULL || day == NULL)
    return FALSE;
  for (guint i = 0; i < events->len; i++) {
    const PcUserEvent *event = g_ptr_array_index(events, i);
    if (event->holiday && pc_user_event_matches(event, day))
      return TRUE;
  }
  return FALSE;
}

size_t
pc_user_events_for_day(const PcUserEvents *events, const PcDayInfo *day,
                       const PcUserEvent **out, size_t max_out)
{
  if (events == NULL || day == NULL || (out == NULL && max_out > 0))
    return 0;

  size_t found = 0;
  for (guint i = 0; i < events->len && found < max_out; i++) {
    const PcUserEvent *event = g_ptr_array_index(events, i);
    if (pc_user_event_matches(event, day))
      out[found++] = event;
  }
  return found;
}
