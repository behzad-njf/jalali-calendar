/* test-dateparse.c - Tests for date search input parsing
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>

#include "pc-dateparse.h"
#include "pc-i18n.h"

static int failures = 0;

#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      failures++; \
    } \
  } while (0)

static void
check_parse(const char *text, PcDateCalendar cal, int offset,
            int ey, int em, int ed)
{
  int y = 0, m = 0, d = 0;
  CHECK(pc_date_parse(text, cal, offset, &y, &m, &d));
  CHECK(y == ey && m == em && d == ed);
}

static void
test_parsing(void)
{
  /* Jalali: 1404/07/15 == 2025-10-07. */
  check_parse("1404/07/15", PC_DATE_JALALI, 0, 1404, 7, 15);
  check_parse("1404-7-15", PC_DATE_AUTO, 0, 1404, 7, 15);
  check_parse("15.07.1404", PC_DATE_JALALI, 0, 1404, 7, 15);
  check_parse("۱۵ مهر ۱۴۰۴", PC_DATE_JALALI, 0, 1404, 7, 15);
  check_parse("15 Mehr 1404", PC_DATE_JALALI, 0, 1404, 7, 15);

  /* Gregorian. */
  check_parse("2026-12-25", PC_DATE_GREGORIAN, 0, 1405, 10, 4);
  check_parse("2026/12/25", PC_DATE_AUTO, 0, 1405, 10, 4);
  check_parse("2024-07-02", PC_DATE_AUTO, 0, 1403, 4, 12);
  check_parse("2 July 2024", PC_DATE_GREGORIAN, 0, 1403, 4, 12);
  check_parse("July 2 2024", PC_DATE_GREGORIAN, 0, 1403, 4, 12);

  /* Hijri: 1448/07/14 == 2026-12-24 with offset 0. */
  check_parse("1448/07/14", PC_DATE_HIJRI, 0, 1405, 10, 3);
  check_parse("1448/07/14", PC_DATE_HIJRI, 1, 1405, 10, 2);
  check_parse("1448/07/14", PC_DATE_HIJRI, -1, 1405, 10, 4);
  check_parse("14 رجب 1448", PC_DATE_HIJRI, 0, 1405, 10, 3);
  check_parse("14 Rajab 1448", PC_DATE_HIJRI, 0, 1405, 10, 3);

  /* Invalid inputs. */
  int y = 0, m = 0, d = 0;
  CHECK(!pc_date_parse(NULL, PC_DATE_AUTO, 0, &y, &m, &d));
  CHECK(!pc_date_parse("", PC_DATE_AUTO, 0, &y, &m, &d));
  CHECK(!pc_date_parse("1404/13/01", PC_DATE_JALALI, 0, &y, &m, &d));
  CHECK(!pc_date_parse("1404/12/30", PC_DATE_JALALI, 0, &y, &m, &d));
  check_parse("1403/12/30", PC_DATE_JALALI, 0, 1403, 12, 30);
  CHECK(!pc_date_parse("2025-02-29", PC_DATE_GREGORIAN, 0, &y, &m, &d));
  check_parse("2024-02-29", PC_DATE_GREGORIAN, 0, 1402, 12, 10);
  CHECK(!pc_date_parse("1448/09/31", PC_DATE_HIJRI, 0, &y, &m, &d));
  CHECK(!pc_date_parse("1404/07", PC_DATE_AUTO, 0, &y, &m, &d));
  CHECK(!pc_date_parse("1404/07/15/1", PC_DATE_AUTO, 0, &y, &m, &d));
  CHECK(!pc_date_parse("abc/07/15", PC_DATE_AUTO, 0, &y, &m, &d));
  CHECK(pc_date_parse("1404 Tir 15", PC_DATE_JALALI, 0, &y, &m, &d));
  CHECK(!pc_date_parse("15 Tir", PC_DATE_JALALI, 0, &y, &m, &d));
  /* Month name from another calendar with an explicit calendar is rejected. */
  CHECK(!pc_date_parse("15 July 1404", PC_DATE_JALALI, 0, &y, &m, &d));
}

int
main(void)
{
  const char *localedir = getenv("PC_TEST_LOCALEDIR");
  if (localedir != NULL && localedir[0] != '\0')
    pc_i18n_init("en", localedir);
  test_parsing();
  if (failures != 0) {
    fprintf(stderr, "%d date-parse test(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("All date-parse tests passed.\n");
  return EXIT_SUCCESS;
}
