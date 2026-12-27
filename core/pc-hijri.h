/* pc-hijri.h - Hijri (Islamic) calendar conversions
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_HIJRI_H
#define PC_HIJRI_H

typedef struct {
  int year;
  int month; /* 1..12 */
  int day;   /* 1..30 */
} PcHijriDate;

/* Index 0 = Muharram .. index 11 = Dhu al-Hijjah */
extern const char *const pc_hijri_month_names[12];

long pc_gregorian_to_jdn(int gy, int gm, int gd);
void pc_jdn_to_gregorian(long jdn, int *gy, int *gm, int *gd);

/* Table lookup for 1264..1449 AH, astronomical fallback outside that range. */
long pc_hijri_to_jdn(int year, int month, int day);
PcHijriDate pc_jdn_to_hijri(long jdn);
PcHijriDate pc_gregorian_to_hijri(int gy, int gm, int gd);
int pc_hijri_days_in_month(int year, int month);

#endif /* PC_HIJRI_H */
