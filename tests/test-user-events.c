/* test-user-events.c - Tests for user event storage and matching
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pc-user-events.h"

static int failures = 0;

#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      failures++; \
    } \
  } while (0)

static void
test_validation_and_matching(void)
{
  CHECK(pc_user_event_is_valid(PC_USER_EVENT_JALALI, 1404, 1, 31));
  CHECK(!pc_user_event_is_valid(PC_USER_EVENT_JALALI, 1404, 1, 32));
  CHECK(pc_user_event_is_valid(PC_USER_EVENT_JALALI, 1404, 12, 29));
  CHECK(!pc_user_event_is_valid(PC_USER_EVENT_JALALI, 1404, 12, 30));
  CHECK(pc_user_event_is_valid(PC_USER_EVENT_JALALI, 1403, 12, 30));
  CHECK(pc_user_event_is_valid(PC_USER_EVENT_JALALI, 0, 12, 30));
  CHECK(pc_user_event_is_valid(PC_USER_EVENT_HIJRI, 0, 9, 30));
  CHECK(!pc_user_event_is_valid(PC_USER_EVENT_HIJRI, 0, 9, 31));
  CHECK(pc_user_event_is_valid(PC_USER_EVENT_GREGORIAN, 2024, 2, 29));
  CHECK(!pc_user_event_is_valid(PC_USER_EVENT_GREGORIAN, 2025, 2, 29));
  CHECK(!pc_user_event_is_valid(PC_USER_EVENT_GREGORIAN, 0, 2, 30));

  PcDayInfo day;
  CHECK(pc_day_info(1404, 1, 1, 0, &day)); /* 2025-03-21, 1446-09-20 */

  PcUserEvents *events = pc_user_events_new();
  CHECK(events != NULL);

  PcUserEvent *e1 = pc_user_events_add(events, PC_USER_EVENT_JALALI, 0, 1, 1,
                                       "Birthday", "Every year", FALSE);
  PcUserEvent *e2 = pc_user_events_add(events, PC_USER_EVENT_JALALI, 1403, 1, 1,
                                       "Old", NULL, FALSE);
  PcUserEvent *e3 = pc_user_events_add(events, PC_USER_EVENT_HIJRI, 1446, 9, 20,
                                       "Hijri event", "Note", TRUE);
  PcUserEvent *e4 = pc_user_events_add(events, PC_USER_EVENT_GREGORIAN, 0, 3, 21,
                                       "Gregorian event", NULL, FALSE);
  CHECK(e1 != NULL && e2 != NULL && e3 != NULL && e4 != NULL);

  CHECK(pc_user_event_matches(e1, &day));
  CHECK(!pc_user_event_matches(e2, &day));
  CHECK(pc_user_event_matches(e3, &day));
  CHECK(pc_user_event_matches(e4, &day));
  CHECK(pc_user_events_day_has_holiday(events, &day));

  const PcUserEvent *out[8];
  CHECK(pc_user_events_for_day(events, &day, out, 8) == 3);
  CHECK(out[0] == e1 && out[1] == e3 && out[2] == e4);
  CHECK(pc_user_events_for_day(NULL, &day, out, 8) == 0);
  CHECK(pc_user_events_for_day(events, NULL, out, 8) == 0);

  pc_user_events_remove(events, 1); /* removes e2 */
  CHECK(events->len == 3);
  pc_user_events_remove(events, 99);
  CHECK(events->len == 3);
  pc_user_events_clear(events);
  CHECK(events->len == 0);
  g_ptr_array_unref(events);
}

static void
test_load_save_roundtrip(void)
{
  g_autofree gchar *dir = g_dir_make_tmp("pc-events-XXXXXX", NULL);
  CHECK(dir != NULL);
  if (dir == NULL)
    return;
  g_autofree gchar *path = g_build_filename(dir, "nested", "events.ini", NULL);

  PcUserEvents *events = pc_user_events_new();
  CHECK(pc_user_events_add(events, PC_USER_EVENT_JALALI, 1404, 7, 15,
                           "Anniversary", "Dinner", FALSE) != NULL);
  CHECK(pc_user_events_add(events, PC_USER_EVENT_HIJRI, 0, 1, 10,
                           "Ashura", NULL, TRUE) != NULL);
  CHECK(pc_user_events_add(events, PC_USER_EVENT_GREGORIAN, 2027, 12, 25,
                           "Christmas", "Family", FALSE) != NULL);

  GError *error = NULL;
  CHECK(pc_user_events_save_file(events, path, &error));
  CHECK(error == NULL);

  PcUserEvents *loaded = pc_user_events_new();
  CHECK(pc_user_events_load_file(loaded, path, &error));
  CHECK(error == NULL);
  CHECK(loaded->len == 3);
  if (loaded->len == 3) {
    const PcUserEvent *a = g_ptr_array_index(loaded, 0);
    const PcUserEvent *b = g_ptr_array_index(loaded, 1);
    const PcUserEvent *c = g_ptr_array_index(loaded, 2);
    CHECK(a->calendar == PC_USER_EVENT_JALALI && a->year == 1404
          && a->month == 7 && a->day == 15 && !a->holiday);
    CHECK(strcmp(a->title, "Anniversary") == 0);
    CHECK(strcmp(a->note, "Dinner") == 0);
    CHECK(b->calendar == PC_USER_EVENT_HIJRI && b->year == 0
          && b->month == 1 && b->day == 10 && b->holiday);
    CHECK(b->note == NULL);
    CHECK(c->calendar == PC_USER_EVENT_GREGORIAN && c->year == 2027
          && c->month == 12 && c->day == 25);
  }

  /* Missing file is an empty list, not an error. */
  pc_user_events_clear(loaded);
  g_autofree gchar *missing = g_build_filename(dir, "missing.ini", NULL);
  CHECK(pc_user_events_load_file(loaded, missing, &error));
  CHECK(loaded->len == 0);
  CHECK(error == NULL);

  /* Malformed file reports an error and leaves the list empty. */
  g_autofree gchar *bad = g_build_filename(dir, "bad.ini", NULL);
  CHECK(g_file_set_contents(bad, "[broken\nnot ini", -1, NULL));
  CHECK(!pc_user_events_load_file(loaded, bad, &error));
  CHECK(error != NULL);
  g_clear_error(&error);

  g_ptr_array_unref(events);
  g_ptr_array_unref(loaded);
}

static void
test_editor_date_parsing(void)
{
  int y = 0, m = 0, d = 0;

  /* Non-recurring Jalali dates: Y/M/D, D/M/Y and localized digits. */
  y = 1400; m = 1; d = 1;
  CHECK(pc_user_event_parse_date("1404/07/15", PC_USER_EVENT_JALALI, FALSE,
                                 &y, &m, &d));
  CHECK(y == 1404 && m == 7 && d == 15);
  y = 1400; m = 1; d = 1;
  CHECK(pc_user_event_parse_date("15.07.1404", PC_USER_EVENT_JALALI, FALSE,
                                 &y, &m, &d));
  CHECK(y == 1404 && m == 7 && d == 15);
  y = 1400; m = 1; d = 1;
  CHECK(pc_user_event_parse_date("۱۴۰۴/۰۷/۱۵", PC_USER_EVENT_JALALI, FALSE,
                                 &y, &m, &d));
  CHECK(y == 1404 && m == 7 && d == 15);

  /* Calendar-specific validation is enforced. */
  y = 1400; m = 1; d = 1;
  CHECK(!pc_user_event_parse_date("1404/12/30", PC_USER_EVENT_JALALI, FALSE,
                                  &y, &m, &d));
  CHECK(pc_user_event_parse_date("1403/12/30", PC_USER_EVENT_JALALI, FALSE,
                                 &y, &m, &d));
  CHECK(y == 1403 && m == 12 && d == 30);
  y = 1; m = 1; d = 1;
  CHECK(!pc_user_event_parse_date("2025/02/29", PC_USER_EVENT_GREGORIAN, FALSE,
                                  &y, &m, &d));
  CHECK(pc_user_event_parse_date("2024/02/29", PC_USER_EVENT_GREGORIAN, FALSE,
                                 &y, &m, &d));
  CHECK(y == 2024 && m == 2 && d == 29);
  y = 1448; m = 1; d = 1;
  CHECK(pc_user_event_parse_date("1448/09/30", PC_USER_EVENT_HIJRI, FALSE,
                                 &y, &m, &d));
  CHECK(y == 1448 && m == 9 && d == 30);
  CHECK(!pc_user_event_parse_date("1448/09/31", PC_USER_EVENT_HIJRI, FALSE,
                                  &y, &m, &d));

  /* Recurring events accept MM/DD and preserve the display year. */
  y = 1405; m = 1; d = 1;
  CHECK(pc_user_event_parse_date("07/15", PC_USER_EVENT_JALALI, TRUE,
                                 &y, &m, &d));
  CHECK(y == 1405 && m == 7 && d == 15);
  y = 1405; m = 1; d = 1;
  CHECK(pc_user_event_parse_date("۱۲/۳۰", PC_USER_EVENT_JALALI, TRUE,
                                 &y, &m, &d));
  CHECK(y == 1405 && m == 12 && d == 30);
  y = 2025; m = 1; d = 1;
  CHECK(pc_user_event_parse_date("02/29", PC_USER_EVENT_GREGORIAN, TRUE,
                                 &y, &m, &d));
  CHECK(y == 2025 && m == 2 && d == 29);

  /* Invalid inputs. */
  y = 1400; m = 1; d = 1;
  CHECK(!pc_user_event_parse_date("07/15", PC_USER_EVENT_JALALI, FALSE,
                                  &y, &m, &d));
  CHECK(!pc_user_event_parse_date("1404/13/01", PC_USER_EVENT_JALALI, FALSE,
                                  &y, &m, &d));
  CHECK(!pc_user_event_parse_date("abc/07/15", PC_USER_EVENT_JALALI, FALSE,
                                  &y, &m, &d));
  CHECK(!pc_user_event_parse_date("1404/07/15/1", PC_USER_EVENT_JALALI, FALSE,
                                  &y, &m, &d));
  CHECK(!pc_user_event_parse_date("", PC_USER_EVENT_JALALI, TRUE,
                                  &y, &m, &d));
  CHECK(!pc_user_event_parse_date(NULL, PC_USER_EVENT_JALALI, TRUE,
                                  &y, &m, &d));
  CHECK(!pc_user_event_parse_date("07/15", PC_USER_EVENT_JALALI, TRUE,
                                  NULL, &m, &d));

  /* Year 0 in storage is the yearly recurrence marker. */
  PcUserEvents *events = pc_user_events_new();
  PcUserEvent *recurring = pc_user_events_add(
    events, PC_USER_EVENT_JALALI, 0, 12, 30, "Leap day", NULL, FALSE);
  CHECK(recurring != NULL && recurring->year == 0);
  CHECK(pc_user_event_set(recurring, PC_USER_EVENT_JALALI, 0, 7, 15,
                          "Edited", "note", TRUE));
  CHECK(recurring->year == 0 && recurring->holiday);
  CHECK(!pc_user_event_set(recurring, PC_USER_EVENT_JALALI, 0, 1, 32,
                           "Edited", NULL, FALSE));
  CHECK(recurring->month == 7 && recurring->day == 15);
  g_ptr_array_unref(events);
}

int
main(void)
{
  test_validation_and_matching();
  test_load_save_roundtrip();
  test_editor_date_parsing();

  if (failures != 0) {
    fprintf(stderr, "%d user-event test(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("All user-event tests passed.\n");
  return EXIT_SUCCESS;
}
