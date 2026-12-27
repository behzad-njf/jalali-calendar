/* pc-hijri.c - Hijri (Islamic) calendar conversions
 *
 * The 186-year month table (1264..1449 AH) is ported from the original
 * IranianIslamicDateConverter.kt used by R3ZARAHIMI/xfce-persian-calendar.
 * The generated offsets array replaces the original runtime initialisation,
 * so there is no mutable global state and lookups are thread-safe.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-hijri.h"
#include "pc-hijri-data.h"

#include <math.h>
#include <stddef.h>

const char *const pc_hijri_month_names[12] = {
  "محرم", "صفر", "ربیع‌الاول", "ربیع‌الثانی", "جمادی‌الاول", "جمادی‌الثانی",
  "رجب", "شعبان", "رمضان", "شوال", "ذیقعده", "ذیحجه",
};

#define PC_SUPPORTED_START_JDN 2396005L
#define PC_SUPPORTED_START_YEAR 1264
#define PC_SUPPORTED_YEARS_COUNT PC_HIJRI_YEARS
#define PC_TOTAL_MONTHS (PC_SUPPORTED_YEARS_COUNT * 12)
#define PC_TOTAL_DAYS PC_HIJRI_TOTAL_DAYS
#define PC_PI 3.14159265358979323846

long
pc_gregorian_to_jdn(int gy, int gm, int gd)
{
  const long a = (14 - gm) / 12;
  const long y = (long)gy + 4800 - a;
  const long m = (long)gm + 12 * a - 3;
  return gd + (153 * m + 2) / 5 + 365L * y + y / 4 - y / 100 + y / 400 - 32045;
}

void
pc_jdn_to_gregorian(long jdn, int *gy, int *gm, int *gd)
{
  const long a = jdn + 32044;
  const long b = (4 * a + 3) / 146097;
  const long c = a - (146097 * b) / 4;
  const long d = (4 * c + 3) / 1461;
  const long e = c - (1461 * d) / 4;
  const long m = (5 * e + 2) / 153;

  if (gd != NULL)
    *gd = (int)(e - (153 * m + 2) / 5 + 1);
  if (gm != NULL)
    *gm = (int)(m + 3 - 12 * (m / 10));
  if (gy != NULL)
    *gy = (int)(100 * b + d - 4800 + m / 10);
}

/* --- Astronomical fallback (outside the table range) --- */

static double
sin_of_degree(double degree)
{
  return sin(degree * PC_PI / 180.0);
}

static double
tmoonphase(long n, int nph)
{
  const double k = n + nph / 4.0;
  const double T = k / 1236.85;
  const double t2 = T * T;
  const double t3 = t2 * T;
  const double jd = 2415020.75933 + 29.53058868 * k - 0.0001178 * t2
                    - 0.000000155 * t3
                    + 0.00033 * sin_of_degree(166.56 + 132.87 * T - 0.009173 * t2);

  const double sa = (359.2242 + 29.10535608 * k - 0.0000333 * t2 - 0.00000347 * t3)
                    * PC_PI / 180.0;
  const double ma = (306.0253 + 385.81691806 * k + 0.0107306 * t2 + 0.00001236 * t3)
                    * PC_PI / 180.0;
  const double tf = (2 * (21.2964 + 390.67050646 * k - 0.0016528 * t2 - 0.00000239 * t3))
                    * PC_PI / 180.0;

  double xtra;
  if (nph == 0 || nph == 2) {
    xtra = (((0.1734 - 0.000393 * T) * sin(sa)) + (0.0021 * sin(sa * 2))
            - (0.4068 * sin(ma)) + (0.0161 * sin(2 * ma)) - (0.0004 * sin(3 * ma))
            + (0.0104 * sin(tf)))
           - (0.0051 * sin(sa + ma)) - (0.0074 * sin(sa - ma))
           + (0.0004 * sin(tf + sa)) - (0.0004 * sin(tf - sa))
           - (0.0006 * sin(tf + ma)) + (0.001 * sin(tf - ma))
           + (0.0005 * sin(sa + 2 * ma));
  } else if (nph == 1 || nph == 3) {
    xtra = (((0.1721 - 0.0004 * T) * sin(sa)) + (0.0021 * sin(sa * 2))
            - (0.628 * sin(ma)) + (0.0089 * sin(2 * ma)) - (0.0004 * sin(3 * ma))
            + (0.0079 * sin(tf)))
           - (0.0119 * sin(sa + ma)) - (0.0047 * sin(sa - ma))
           + (0.0003 * sin(tf + sa)) - (0.0004 * sin(tf - sa))
           - (0.0006 * sin(tf + ma)) + (0.0021 * sin(tf - ma))
           + (0.0003 * sin(sa + 2 * ma)) + (0.0004 * sin(sa - 2 * ma))
           - (0.0003 * sin(2 * sa + ma))
           + (nph == 1 ? (0.0028 - (0.0004 * cos(sa)) + (0.0003 * cos(ma)))
                       : (-0.0028 + (0.0004 * cos(sa)) - (0.0003 * cos(ma))));
  } else {
    return 0.0;
  }
  return jd + xtra - (0.41 + (1.2053 * T) + (0.4992 * t2)) / 1440.0;
}

static double
visibility(long n)
{
  const double timz = 3.0;
  const double minage = 13.5;
  const double sunset = 19.5;
  const double timdif = sunset - minage;
  const double jd = tmoonphase(n, 0);
  const double d = floor(jd);
  double tf = jd - d;

  if (tf <= 0.5)
    return jd + 1.0;
  tf = (tf - 0.5) * 24 + timz;
  return (tf > timdif) ? jd + 1.0 : jd;
}

static long
hijri_to_jdn_astronomical(int year, int month, int day)
{
  if (month < 1 || month > 12 || day < 1 || day > 30)
    return -1;
  const long hm = (long)(year - 1405) * 12L + (month - 1);
  const double mjd = visibility(hm + 1048);
  return (long)floor(mjd + day - 0.5);
}

static PcHijriDate
jdn_to_hijri_astronomical(long jd)
{
  PcHijriDate result = { 0, 1, 1 };

  int gy = 0, gm = 1, gd = 1;
  pc_jdn_to_gregorian(jd, &gy, &gm, &gd);

  const double year_d = gy;
  const double month_d = gm;
  const double day_d = gd;

  long k = (long)floor(0.6 + (year_d + (((gm % 2 == 0) ? month_d : month_d - 1) / 12.0)
                              + day_d / 365.0 - 1900) * 12.3685);

  double mjd;
  do {
    mjd = visibility(k);
    k -= 1;
  } while (mjd > jd - 0.5);
  k += 1;

  const long hm = k - 1048;
  int year = 1405 + (int)(hm / 12);
  int month = (int)(hm % 12) + 1;
  if (hm != 0 && month <= 0) {
    month += 12;
    year -= 1;
  }
  if (year <= 0)
    year -= 1;

  result.year = year;
  result.month = month;
  result.day = (int)floor(jd - mjd + 0.5);

  /* The astronomical approximation can land on a day past the end of the
   * month at the edge of the table range; normalise so every returned date
   * is valid according to pc_hijri_days_in_month(). */
  int guard = 0;
  while (result.day > pc_hijri_days_in_month(result.year, result.month)
         && guard++ < 4) {
    result.day -= pc_hijri_days_in_month(result.year, result.month);
    result.month++;
    if (result.month > 12) {
      result.month = 1;
      result.year++;
    }
  }
  if (result.day < 1)
    result.day = 1;
  return result;
}

static int
hijri_days_in_month_astronomical(int year, int month)
{
  const long start = hijri_to_jdn_astronomical(year, month, 1);
  int next_month = month + 1;
  int next_year = year;
  if (next_month > 12) {
    next_month = 1;
    next_year += 1;
  }
  const long next_start = hijri_to_jdn_astronomical(next_year, next_month, 1);
  if (start < 0 || next_start < 0)
    return 30;
  return (int)(next_start - start);
}

/* --- Public API --- */

long
pc_hijri_to_jdn(int year, int month, int day)
{
  const int year_index = year - PC_SUPPORTED_START_YEAR;
  const int month_index = month - 1;

  if (year_index >= 0 && year_index < PC_SUPPORTED_YEARS_COUNT
      && month_index >= 0 && month_index < 12) {
    const int index = year_index * 12 + month_index;
    const int month_len = (int)(pc_hijri_month_offsets[index + 1]
                                - pc_hijri_month_offsets[index]);
    if (day >= 1 && day <= month_len)
      return PC_SUPPORTED_START_JDN + (long)pc_hijri_month_offsets[index] + day - 1;
    return -1;
  }

  return hijri_to_jdn_astronomical(year, month, day);
}

PcHijriDate
pc_jdn_to_hijri(long jd)
{
  if (jd >= PC_SUPPORTED_START_JDN && jd < PC_SUPPORTED_START_JDN + PC_TOTAL_DAYS) {
    const int days = (int)(jd - PC_SUPPORTED_START_JDN);
    int index = days / 30;
    while (index + 1 < PC_TOTAL_MONTHS
           && pc_hijri_month_offsets[index + 1] <= (unsigned int)days) {
      ++index;
    }
    const int year_index = index / 12;
    const int month = index % 12;
    const int day = days - (int)pc_hijri_month_offsets[index];

    PcHijriDate result;
    result.year = year_index + PC_SUPPORTED_START_YEAR;
    result.month = month + 1;
    result.day = day + 1;
    return result;
  }

  return jdn_to_hijri_astronomical(jd);
}

PcHijriDate
pc_gregorian_to_hijri(int gy, int gm, int gd)
{
  return pc_jdn_to_hijri(pc_gregorian_to_jdn(gy, gm, gd));
}

int
pc_hijri_days_in_month(int year, int month)
{
  const int year_index = year - PC_SUPPORTED_START_YEAR;
  const int month_index = month - 1;

  if (year_index >= 0 && year_index < PC_SUPPORTED_YEARS_COUNT
      && month_index >= 0 && month_index < 12) {
    const int index = year_index * 12 + month_index;
    return (int)(pc_hijri_month_offsets[index + 1] - pc_hijri_month_offsets[index]);
  }

  return hijri_days_in_month_astronomical(year, month);
}
