/* test-fuzz.c - Deterministic boundary and fuzz-style tests for the core
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pc-calendar.h"

static int failures = 0;
static uint64_t rng_state = 0x9e3779b97f4a7c15ULL;

#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      failures++; \
    } \
  } while (0)

static uint32_t
rng_next(void)
{
  uint64_t x = rng_state;
  x ^= x << 13;
  x ^= x >> 7;
  x ^= x << 17;
  rng_state = x;
  return (uint32_t)(x >> 16);
}

static void
test_date_boundaries(void)
{
  for (int gy = 1900; gy <= 2100; gy++) {
    for (int gm = 1; gm <= 12; gm++) {
      for (int gd = 1; gd <= 28; gd += 3) {
        const long jdn = pc_gregorian_to_jdn(gy, gm, gd);
        int rgy = 0, rgm = 0, rgd = 0;
        pc_jdn_to_gregorian(jdn, &rgy, &rgm, &rgd);
        CHECK(rgy == gy && rgm == gm && rgd == gd);

        const PcJalaliDate jd = pc_gregorian_to_jalali(gy, gm, gd);
        CHECK(jd.weekday == (int)((jdn + 2) % 7));
        CHECK(jd.month >= 1 && jd.month <= 12);
        CHECK(jd.day >= 1
              && jd.day <= pc_jalali_days_in_month(jd.year, jd.month));
        int tgy = 0, tgm = 0, tgd = 0;
        pc_jalali_to_gregorian(jd.year, jd.month, jd.day, &tgy, &tgm, &tgd);
        CHECK(tgy == gy && tgm == gm && tgd == gd);

        if (gy >= 1980 && gy <= 2080) {
          const PcHijriDate hd = pc_gregorian_to_hijri(gy, gm, gd);
          CHECK(hd.month >= 1 && hd.month <= 12);
          const int dim = pc_hijri_days_in_month(hd.year, hd.month);
          CHECK(dim == 29 || dim == 30);
          CHECK(hd.day >= 1 && hd.day <= dim);
        }
      }
    }
  }

  /* Astronomical fallback outside the 1264..1449 AH table must not crash and
   * should return a plausible date. */
  for (int year = 1200; year <= 1550; year += 17) {
    for (int month = 1; month <= 12; month++) {
      const PcHijriDate hd = pc_gregorian_to_hijri(
        (int)(622 + ((year - 1) * 354) / 365), month, 15);
      CHECK(hd.month >= 1 && hd.month <= 12);
      CHECK(hd.day >= 1 && hd.day <= 31);
    }
  }
}

static void
test_month_grids(void)
{
  PcDayInfo grid[42];

  for (int i = 0; i < 600; i++) {
    const int jy = 1380 + (int)(rng_next() % 150);
    const int jm = 1 + (int)(rng_next() % 12);
    const int offset = (int)(rng_next() % 5) - 2;
    CHECK(pc_month_grid(jy, jm, offset, grid));

    long prev_jdn = -1;
    int in_month = 0;
    for (int c = 0; c < 42; c++) {
      CHECK(grid[c].month >= 1 && grid[c].month <= 12);
      CHECK(grid[c].day >= 1
            && grid[c].day <= pc_jalali_days_in_month(grid[c].year,
                                                      grid[c].month));
      CHECK(grid[c].weekday >= 0 && grid[c].weekday <= 6);
      const long jdn = pc_gregorian_to_jdn(grid[c].gy, grid[c].gm,
                                            grid[c].gd);
      if (prev_jdn >= 0)
        CHECK(jdn == prev_jdn + 1);
      prev_jdn = jdn;
      if (!grid[c].other_month) {
        CHECK(grid[c].year == jy && grid[c].month == jm);
        in_month++;
      }
    }
    CHECK(in_month == pc_jalali_days_in_month(jy, jm));
  }
}

static void
test_digits_and_formatting(void)
{
  static const char *const tokens[] = {
    "%A", "%d", "%m", "%B", "%Y", "%y", "%hd", "%hB", "%hY",
    "%gd", "%gB", "%gY", "%%", "%q", "%h", "%g", " ", "|", "hello",
  };

  const PcJalaliDate jd = pc_gregorian_to_jalali(2024, 7, 2);
  const PcHijriDate hd = pc_gregorian_to_hijri(2024, 7, 2);

  for (int iter = 0; iter < 4000; iter++) {
    char fmt[128];
    size_t pos = 0;
    const int token_count = 1 + (int)(rng_next() % 12);
    for (int t = 0; t < token_count; t++) {
      const char *tok = tokens[rng_next() % (sizeof(tokens) / sizeof(tokens[0]))];
      const size_t len = strlen(tok);
      if (pos + len + 1 >= sizeof(fmt))
        break;
      memcpy(fmt + pos, tok, len);
      pos += len;
    }
    fmt[pos] = '\0';

    unsigned char storage[128];
    const size_t out_size = 1 + (rng_next() % (sizeof(storage) - 1));
    const unsigned char guard = 0xA5;
    memset(storage, guard, sizeof(storage));
    /* Variable-size buffer starts at index 0; bytes beyond out_size are
     * guards that must remain untouched. */
    char *out = (char *)storage;
    pc_format_custom(fmt, out, out_size, &jd, &hd, 2024, 7, 2);

    CHECK(memchr(out, '\0', out_size) != NULL);
    CHECK(strlen(out) < out_size);
    for (size_t i = out_size; i < sizeof(storage); i++)
      CHECK(storage[i] == guard);
  }

  for (int i = 0; i < 2000; i++) {
    unsigned char storage[32];
    memset(storage, 0x5A, sizeof(storage));
    const size_t n = 1 + (rng_next() % 24);
    const int value = (int)(rng_next() % 200000) - 100000;
    pc_to_persian_digits(value, (char *)storage, n);
    CHECK(memchr(storage, '\0', n) != NULL);
    CHECK(strlen((char *)storage) < n);
    for (size_t j = n; j < sizeof(storage); j++)
      CHECK(storage[j] == 0x5A);
  }

  /* Pathological inputs must be handled gracefully. */
  char buf[16];
  pc_format_custom(NULL, buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK(buf[0] == '\0');
  pc_format_custom("%d", buf, sizeof(buf), NULL, &hd, 2024, 7, 2);
  CHECK(buf[0] == '\0');
  pc_format_custom("%d", NULL, 10, &jd, &hd, 2024, 7, 2);
  pc_format_custom("%d", buf, 0, &jd, &hd, 2024, 7, 2);
  pc_format_panel_label(9999, "x", buf, sizeof(buf), &jd, &hd, 2024, 7, 2);
  CHECK(strlen(buf) > 0);
}

int
main(void)
{
  test_date_boundaries();
  test_month_grids();
  test_digits_and_formatting();

  if (failures != 0) {
    fprintf(stderr, "%d fuzz test(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("All fuzz boundary tests passed.\n");
  return EXIT_SUCCESS;
}
