/* pc-user-events.h - User-defined events stored in an INI file
 *
 * Stored at $XDG_CONFIG_HOME/xfce4/persian-calendar/events.ini using GKeyFile.
 * Each event is a [eventN] group with calendar/year/month/day/title/note/
 * holiday keys. GLib-only so it can be unit-tested headlessly.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_USER_EVENTS_H
#define PC_USER_EVENTS_H

#include <glib.h>

#include "pc-dateinfo.h"

typedef enum {
  PC_USER_EVENT_JALALI = 0,
  PC_USER_EVENT_HIJRI,
  PC_USER_EVENT_GREGORIAN
} PcUserEventCalendar;

typedef struct {
  PcUserEventCalendar calendar;
  int year;  /* 0 means every year */
  int month; /* 1..12 */
  int day;   /* 1..31 */
  char *title;
  char *note;
  gboolean holiday;
} PcUserEvent;

typedef GPtrArray PcUserEvents;

PcUserEvents *pc_user_events_new(void);
void pc_user_event_free(gpointer data);
void pc_user_events_clear(PcUserEvents *events);

/* Default path: $XDG_CONFIG_HOME/xfce4/persian-calendar/events.ini. */
char *pc_user_events_default_path(void);

/* Load/save from explicit paths (testable). Missing file loads as empty. */
gboolean pc_user_events_load_file(PcUserEvents *events, const char *path,
                                  GError **error);
gboolean pc_user_events_save_file(const PcUserEvents *events, const char *path,
                                  GError **error);
gboolean pc_user_events_load(PcUserEvents *events, GError **error);
gboolean pc_user_events_save(const PcUserEvents *events, GError **error);

/* Adds a copied event; returns the new event pointer owned by events. */
PcUserEvent *pc_user_events_add(PcUserEvents *events,
                                PcUserEventCalendar calendar,
                                int year, int month, int day,
                                const char *title, const char *note,
                                gboolean holiday);

/* Removes an event by index; out-of-range index is ignored. */
void pc_user_events_remove(PcUserEvents *events, guint index);

/* Replaces fields of an existing event from values; returns FALSE if invalid. */
gboolean pc_user_event_set(PcUserEvent *event, PcUserEventCalendar calendar,
                           int year, int month, int day,
                           const char *title, const char *note,
                           gboolean holiday);

/* Validates calendar date ranges (year 0 means recurring every year). */
int pc_user_event_max_day(PcUserEventCalendar calendar, int year, int month);
gboolean pc_user_event_is_valid(PcUserEventCalendar calendar,
                                int year, int month, int day);

/* Parses event-editor date text for the selected calendar. Non-recurring
 * events use YYYY/MM/DD (or D/M/Y); recurring events accept MM/DD or a full
 * date. Localized Persian/Arabic digits and common separators are accepted.
 * On success writes year (preserving *year when recurring and >= 1), month
 * and day. */
gboolean pc_user_event_parse_date(const char *text,
                                  PcUserEventCalendar calendar,
                                  gboolean recurring,
                                  int *year, int *month, int *day);

/* Matching against a resolved day (with already-offset Hijri date). */
gboolean pc_user_event_matches(const PcUserEvent *event, const PcDayInfo *day);
gboolean pc_user_events_day_has_holiday(const PcUserEvents *events,
                                        const PcDayInfo *day);
size_t pc_user_events_for_day(const PcUserEvents *events,
                              const PcDayInfo *day,
                              const PcUserEvent **out, size_t max_out);

const char *pc_user_event_calendar_code(PcUserEventCalendar calendar);
const char *pc_user_event_calendar_label(PcUserEventCalendar calendar);

#endif /* PC_USER_EVENTS_H */
