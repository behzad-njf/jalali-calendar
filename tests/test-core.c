/* test-core.c - Unit tests for the Persian Calendar core library
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pc-calendar.h"

static int failures = 0;

#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      failures++; \
    } \
  } while (0)

#define CHECK_STR(actual, expected) \
  do { \
    const char *a_ = (actual); \
    const char *e_ = (expected); \
    if (strcmp(a_, e_) != 0) { \
      fprintf(stderr, "FAIL %s:%d: expected \"%s\", got \"%s\"\n", \
              __FILE__, __LINE__, e_, a_); \
      failures++; \
    } \
  } while (0)

static long
gregorian_to_jdn_local(int gy, int gm, int gd)
{
  return pc_gregorian_to_jdn(gy, gm, gd);
}

static void
test_jalali_known_dates(void)
{
  const PcJalaliDate jd1 = pc_gregorian_to_jalali(2024, 3, 20);
  CHECK(jd1.year == 1403 && jd1.month == 1 && jd1.day == 1);
  CHECK(jd1.weekday == 4); /* Wednesday, 0 = Saturday */

  const PcJalaliDate jd2 = pc_gregorian_to_jalali(2025, 3, 21);
  CHECK(jd2.year == 1404 && jd2.month == 1 && jd2.day == 1);
  CHECK(jd2.weekday == 6); /* Friday */

  const PcJalaliDate jd3 = pc_gregorian_to_jalali(2026, 12, 24);
  CHECK(jd3.year == 1405 && jd3.month == 10 && jd3.day == 3);

  int gy = 0, gm = 0, gd = 0;
  pc_jalali_to_gregorian(1403, 12, 30, &gy, &gm, &gd);
  CHECK(gy == 2025 && gm == 3 && gd == 20);

  pc_jalali_to_gregorian(1404, 1, 1, &gy, &gm, &gd);
  CHECK(gy == 2025 && gm == 3 && gd == 21);
}

static void
test_jalali_leap_and_days(void)
{
  CHECK(pc_jalali_is_leap(1399));
  CHECK(pc_jalali_is_leap(1403));
  CHECK(!pc_jalali_is_leap(1404));
  CHECK(!pc_jalali_is_leap(1405));
  CHECK(pc_jalali_days_in_month(1403, 12) == 30);
  CHECK(pc_jalali_days_in_month(1404, 12) == 29);
  CHECK(pc_jalali_days_in_month(1404, 1) == 31);
  CHECK(pc_jalali_days_in_month(1404, 7) == 30);
  CHECK(pc_jalali_days_in_month(1404, 13) == 0);
}

static void
test_jalali_round_trips(void)
{
  /* Every day for ~8 years: Gregorian -> Jalali -> Gregorian must round-trip
   * exactly, and day-of-month must never exceed the month length. */
  long jdn = gregorian_to_jdn_local(2020, 1, 1);
  const long end = gregorian_to_jdn_local(2028, 1, 1);

  for (; jdn < end; jdn++) {
    int gy = 0, gm = 0, gd = 0;
    pc_jdn_to_gregorian(jdn, &gy, &gm, &gd);

    const PcJalaliDate jd = pc_gregorian_to_jalali(gy, gm, gd);
    CHECK(jd.month >= 1 && jd.month <= 12);
    CHECK(jd.day >= 1 && jd.day <= pc_jalali_days_in_month(jd.year, jd.month));
    CHECK(jd.weekday >= 0 && jd.weekday <= 6);

    int rgy = 0, rgm = 0, rgd = 0;
    pc_jalali_to_gregorian(jd.year, jd.month, jd.day, &rgy, &rgm, &rgd);
    CHECK(rgy == gy && rgm == gm && rgd == gd);
  }
}

static void
test_persian_digits(void)
{
  char buf[32];

  pc_to_persian_digits(1405, buf, sizeof(buf));
  CHECK_STR(buf, "۱۴۰۵");

  pc_to_persian_digits(-12, buf, sizeof(buf));
  CHECK_STR(buf, "-۱۲");

  /* Truncation must always leave a valid NUL-terminated string. */
  pc_to_persian_digits(1405, buf, 4); /* room for one digit + NUL */
  CHECK_STR(buf, "۱");
  pc_to_persian_digits(1405, buf, 0);
  pc_to_persian_digits(1405, NULL, 0);
}

static void
test_hijri(void)
{
  const PcHijriDate hd1 = pc_gregorian_to_hijri(2024, 7, 2);
  CHECK(hd1.year == 1445 && hd1.month == 12 && hd1.day == 25);

  const PcHijriDate hd2 = pc_gregorian_to_hijri(2026, 12, 24);
  CHECK(hd2.year == 1448 && hd2.month == 7 && hd2.day == 14);

  /* Round-trip through the JDN table for every day in the supported range. */
  const long start = pc_hijri_to_jdn(1264, 1, 1);
  CHECK(start == 2396005L);

  for (int year = 1264; year <= 1449; year++) {
    for (int month = 1; month <= 12; month++) {
      const int dim = pc_hijri_days_in_month(year, month);
      CHECK(dim == 29 || dim == 30);
      for (int day = 1; day <= dim; day++) {
        const long jdn = pc_hijri_to_jdn(year, month, day);
        CHECK(jdn >= start);
        const PcHijriDate back = pc_jdn_to_hijri(jdn);
        CHECK(back.year == year && back.month == month && back.day == day);
      }
      CHECK(pc_hijri_to_jdn(year, month, dim + 1) == -1);
    }
  }

  /* Continuity: each hijri day advances exactly one JDN. */
  long prev = pc_hijri_to_jdn(1264, 1, 1);
  for (int year = 1264; year <= 1449; year++) {
    for (int month = 1; month <= 12; month++) {
      const int dim = pc_hijri_days_in_month(year, month);
      for (int day = 1; day <= dim; day++) {
        const long jdn = pc_hijri_to_jdn(year, month, day);
        if (!(year == 1264 && month == 1 && day == 1))
          CHECK(jdn == prev + 1);
        prev = jdn;
      }
    }
  }
}

static void
test_events(void)
{
  const PcEvent *out[8];

  CHECK(pc_solar_events_count == 110);
  CHECK(pc_lunar_events_count == 49);
  CHECK(pc_gregorian_events_count == 105);

  size_t n = pc_events_find(pc_solar_events, pc_solar_events_count,
                            1, 1, out, 8);
  CHECK(n == 1 && out[0]->holiday);
  CHECK_STR(out[0]->title, "عید نوروز");

  /* 30 Safar event shifts to day 29 in a 29-day month. */
  n = pc_lunar_events_find(2, 29, 29, out, 8);
  CHECK(n == 1 && out[0]->holiday);
  n = pc_lunar_events_find(2, 30, 30, out, 8);
  CHECK(n == 1 && out[0]->holiday);

  /* Friday is a holiday. 2025-03-21 is a Friday (1404-01-01). */
  CHECK(pc_gregorian_is_holiday(2025, 3, 21));
  /* 2024-03-20 is Wednesday and 1403-01-01 is Nowruz -> holiday. */
  CHECK(pc_gregorian_is_holiday(2024, 3, 20));
  /* A regular day: 2026-12-24 is Thursday, 1405-10-03, no event. */
  CHECK(!pc_gregorian_is_holiday(2026, 12, 24));

  /* Bounds checks. */
  CHECK(pc_events_find(pc_solar_events, pc_solar_events_count,
                       1, 1, NULL, 8) == 0);
  CHECK(pc_lunar_events_find(1, 1, 0, out, 8) == 0);
}

static void
test_formatting(void)
{
  const PcJalaliDate jd = pc_gregorian_to_jalali(2024, 7, 2); /* 1403-04-12, Tue */
  const PcHijriDate hd = pc_gregorian_to_hijri(2024, 7, 2);  /* 1445-12-25 */
  char buf[256];

  pc_to_persian_digits(1403, buf, sizeof(buf));
  CHECK_STR(buf, "۱۴۰۳");

  pc_format_custom("%d %B %Y", buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "۱۲ تیر ۱۴۰۳");

  pc_format_custom("%A %d %B %Y", buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "سه‌شنبه ۱۲ تیر ۱۴۰۳");

  pc_format_custom("%y %m", buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "۰۳ ۰۴");

  pc_format_custom("%hd %hB %hY", buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "۲۵ ذیحجه ۱۴۴۵");

  pc_format_custom("%gd %gB %gY", buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "2 Jul 2024");

  pc_format_custom("100%% %q %", buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "100% %q %");

  /* Short output buffer truncates cleanly. */
  char small[8];
  pc_format_custom("%d %B %Y", small, sizeof(small), &jd, &hd, 2024, 7, 2);
  CHECK(strlen(small) == sizeof(small) - 1);

  pc_format_panel_label(PC_FORMAT_DAY_MONTH, NULL, buf, sizeof(buf),
                        &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "۱۲ تیر");

  pc_format_panel_label(PC_FORMAT_WEEKDAY_DAY_MONTH_YEAR, NULL, buf, sizeof(buf),
                        &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "سه‌شنبه ۱۲ تیر ۱۴۰۳");

  pc_format_panel_label(PC_FORMAT_FULL_DATES, NULL, buf, sizeof(buf),
                        &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "۱۲ تیر ۱۴۰۳ | 2 Jul 2024");

  pc_format_panel_label(PC_FORMAT_NUMERIC_DAY_MONTH, NULL, buf, sizeof(buf),
                        &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "۰۴-۱۲");

  pc_format_panel_label(PC_FORMAT_CUSTOM, "%A", buf, sizeof(buf),
                        &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "سه‌شنبه");

  pc_format_panel_label(PC_FORMAT_CUSTOM, "", buf, sizeof(buf),
                        &jd, &hd, 2024, 7, 2);
  CHECK_STR(buf, "۱۲ تیر");

  pc_format_tooltip(buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK(strstr(buf, "ماه جاری: تیر ۱۴۰۳") != NULL);
  CHECK(strstr(buf, "تقویم خورشیدی: سه‌شنبه ۱۲ تیر ۱۴۰۳") != NULL);
  CHECK(strstr(buf, "تقویم میلادی: 2024/7/2") != NULL);
  CHECK(strstr(buf, "تقویم قمری: ۲۵ ذیحجه ۱۴۴۵") != NULL);

  /* Tiny output buffers must stay NUL-terminated and not split UTF-8. */
  char tiny[6];
  memset(tiny, 'X', sizeof(tiny));
  pc_format_custom("%B", tiny, sizeof(tiny), &jd, &hd, 2024, 7, 2);
  CHECK(tiny[sizeof(tiny) - 1] == '\0' || strlen(tiny) < sizeof(tiny));
  for (size_t i = 0; i < strlen(tiny); i++) {
    const unsigned char c = (unsigned char)tiny[i];
    CHECK(c < 0x80 || c >= 0xC0);
    if (c >= 0xC0) {
      /* Lead byte must have its continuation bytes inside the string. */
      const size_t need = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
      CHECK(i + need < strlen(tiny));
      i += need;
    }
  }
  pc_format_tooltip(NULL, 10, &jd, &hd, 2024, 7, 2);
  pc_format_tooltip(tiny, 0, &jd, &hd, 2024, 7, 2);
  pc_format_panel_label(PC_FORMAT_DAY_MONTH, NULL, NULL, 10,
                        &jd, &hd, 2024, 7, 2);
  pc_format_panel_label(PC_FORMAT_DAY_MONTH, NULL, buf, sizeof(buf),
                        NULL, &hd, 2024, 7, 2);
  CHECK_STR(buf, "");

  CHECK(pc_preset_formats[PC_FORMAT_DAY_MONTH] != NULL);
  CHECK(PC_FORMAT_COUNT == 10);
}


static void
test_dateinfo_api(void)
{
  const PcHijriDate base = pc_gregorian_to_hijri(2026, 12, 24);
  CHECK(base.year == 1448 && base.month == 7 && base.day == 14);

  const PcHijriDate plus = pc_gregorian_to_hijri_offset(2026, 12, 24, 1);
  const PcHijriDate minus = pc_gregorian_to_hijri_offset(2026, 12, 24, -1);
  CHECK(plus.year == 1448 && plus.month == 7 && plus.day == 15);
  CHECK(minus.year == 1448 && minus.month == 7 && minus.day == 13);

  PcResolvedEvent events[PC_MAX_EVENTS_PER_DAY];
  size_t n = pc_events_for_jalali_date(1404, 1, 1, 0,
                                       events, PC_MAX_EVENTS_PER_DAY);
  CHECK(n >= 1);
  bool found_nowruz = false;
  for (size_t i = 0; i < n; i++) {
    if (events[i].source == PC_EVENT_SOURCE_SOLAR
        && events[i].event->month == 1 && events[i].event->day == 1
        && events[i].event->holiday)
      found_nowruz = true;
  }
  CHECK(found_nowruz);

  n = pc_events_for_gregorian_date(2024, 3, 20, 0,
                                   events, PC_MAX_EVENTS_PER_DAY);
  CHECK(n >= 1);
  CHECK(pc_events_for_jalali_date(1404, 1, 1, 0, NULL, 0) == 0);

  PcDayInfo info;
  CHECK(pc_day_info(1404, 1, 1, 0, &info));
  CHECK(info.year == 1404 && info.month == 1 && info.day == 1);
  CHECK(info.gy == 2025 && info.gm == 3 && info.gd == 21);
  CHECK(info.weekday == 6 && info.is_friday && info.is_holiday);
  CHECK(info.has_events);
  CHECK(info.hijri.month >= 1 && info.hijri.month <= 12);

  CHECK(!pc_day_info(1404, 0, 1, 0, &info));
  CHECK(!pc_day_info(1404, 1, 32, 0, &info));
  CHECK(!pc_day_info(1404, 12, 30, 0, &info)); /* 1404 is not leap */
  CHECK(!pc_day_info(1404, 1, 1, 0, NULL));
  CHECK(pc_date_is_holiday(1404, 1, 1, 0));
  CHECK(!pc_gregorian_date_is_holiday_offset(2026, 12, 24, 0));

  PcDayInfo grid[42];
  CHECK(pc_month_grid(1404, 1, 0, grid));
  CHECK(grid[0].other_month && grid[0].year == 1403
        && grid[0].month == 12 && grid[0].day == 25);
  CHECK(grid[5].year == 1403 && grid[5].month == 12 && grid[5].day == 30);
  CHECK(!grid[6].other_month && grid[6].year == 1404
        && grid[6].month == 1 && grid[6].day == 1);
  CHECK(grid[6].is_friday && grid[6].is_holiday);
  CHECK(grid[41].other_month && grid[41].month == 2);

  for (int i = 0; i < 42; i++) {
    CHECK(grid[i].month >= 1 && grid[i].month <= 12);
    CHECK(grid[i].day >= 1
          && grid[i].day <= pc_jalali_days_in_month(grid[i].year,
                                                    grid[i].month));
    CHECK(grid[i].weekday >= 0 && grid[i].weekday <= 6);
  }

  /* Esfand 1404 has 29 days. */
  CHECK(pc_month_grid(1404, 12, 0, grid));
  int esfand_days = 0;
  for (int i = 0; i < 42; i++) {
    if (!grid[i].other_month && grid[i].month == 12
        && grid[i].year == 1404)
      esfand_days++;
  }
  CHECK(esfand_days == 29);

  CHECK(!pc_month_grid(1404, 13, 0, grid));
  CHECK(!pc_month_grid(1404, 1, 0, NULL));
}

static void
test_i18n(void)
{
  pc_i18n_init("fa", NULL);
  CHECK_STR(pc_i18n_get_language(), "fa");
  CHECK(pc_i18n_use_persian_digits());
  CHECK_STR(pc_tr("امروز"), "امروز");

  const char *localedir = getenv("PC_TEST_LOCALEDIR");
  if (localedir != NULL && localedir[0] != '\0') {
    pc_i18n_init("en", localedir);
    CHECK_STR(pc_i18n_get_language(), "en");
    CHECK(!pc_i18n_use_persian_digits());
    CHECK_STR(pc_tr("امروز"), "Today");
    CHECK_STR(pc_tr("فروردین"), "Farvardin");
    CHECK_STR(pc_tr("شنبه"), "Saturday");
    CHECK_STR(pc_tr("تقویم خورشیدی"), "Jalali calendar");

    char digits[32];
    pc_to_persian_digits(1405, digits, sizeof(digits));
    CHECK_STR(digits, "1405");

    const PcJalaliDate jd = pc_gregorian_to_jalali(2024, 7, 2);
    const PcHijriDate hd = pc_gregorian_to_hijri(2024, 7, 2);
    char buf[256];
    pc_format_custom("%A %d %B %Y", buf, sizeof(buf),
                     &jd, &hd, 2024, 7, 2);
    CHECK_STR(buf, "Tuesday 12 Tir 1403");

    pc_format_custom("%hm/%hd %gm/%gd", buf, sizeof(buf),
                     &jd, &hd, 2024, 7, 2);
    CHECK_STR(buf, "12/25 07/2");

    pc_format_panel_label(PC_FORMAT_NUMERIC_DAY_MONTH, NULL, buf,
                          sizeof(buf), &jd, &hd, 2024, 7, 2);
    CHECK_STR(buf, "04-12");

    pc_format_tooltip(buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
    CHECK(strstr(buf, "Current month: Tir 1403") != NULL);
    CHECK(strstr(buf, "Jalali calendar: Tuesday 12 Tir 1403") != NULL);
    CHECK(strstr(buf, "Dhu al-Hijjah") != NULL);
  }

  /* Unknown language falls back to source strings cleanly. */
  pc_i18n_init("zz", "/nonexistent-locale-dir");
  CHECK_STR(pc_i18n_get_language(), "zz");
  CHECK_STR(pc_tr("امروز"), "امروز");

  pc_i18n_init("fa", NULL);
  CHECK(pc_i18n_use_persian_digits());
  CHECK(pc_i18n_language_count() >= 2);
  CHECK_STR(pc_i18n_language_code(0), "fa");
  CHECK_STR(pc_i18n_language_code(1), "en");
  CHECK(pc_tr(NULL) == NULL);
}

int
main(void)
{
  test_jalali_known_dates();
  test_jalali_leap_and_days();
  test_jalali_round_trips();
  test_persian_digits();
  test_hijri();
  test_events();
  test_formatting();
  test_dateinfo_api();
  test_i18n();

  if (failures != 0) {
    fprintf(stderr, "%d test(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("All core tests passed.\n");
  return EXIT_SUCCESS;
}
