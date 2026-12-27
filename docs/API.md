# Persian Calendar frontend API

The calendar logic lives in the GUI-free `core/` static library. It is written
in portable C17 (only libc and libm) and is suitable for any desktop frontend,
CLI or test. The optional frontend helpers in `xfce/` use GLib/GTK.

## Linking

With Meson:

```meson
subdir('path/to/persian-calendar/core')
executable('my-calendar', 'main.c', dependencies: [pc_core_dep])
```

Or compile `core/*.c` and include `core/*.h` directly. The recommended entry
header is `pc-calendar.h`, which includes all core headers.

## Dates, events and month grids (`pc-dateinfo.h`)

```c
#include "pc-calendar.h"

/* Convert a Gregorian date to Jalali and Hijri (offset -2..+2 days). */
PcJalaliDate jd = pc_gregorian_to_jalali(2026, 12, 25);
PcHijriDate hd = pc_gregorian_to_hijri_offset(2026, 12, 25, 0);

/* Resolve one Jalali day, including weekday, holiday and events flags. */
PcDayInfo day;
if (pc_day_info(jd.year, jd.month, jd.day, 0, &day)) {
  /* day.gy/gm/gd, day.hijri, day.weekday (0 = Saturday),
     day.is_friday, day.is_holiday, day.has_events */
}

/* All official events for a date. */
PcResolvedEvent events[PC_MAX_EVENTS_PER_DAY];
size_t n = pc_events_for_jalali_date(1404, 1, 1, 0,
                                     events, PC_MAX_EVENTS_PER_DAY);
for (size_t i = 0; i < n; i++) {
  const PcEvent *ev = events[i].event;
  /* ev->title, ev->holiday, events[i].source */
}

/* Build a 6x7 month grid. Index 0 is the first displayed cell; cells that
 * belong to adjacent months have other_month == true. */
PcDayInfo grid[42];
if (pc_month_grid(1404, 1, 0, grid)) {
  /* Render 42 cells. */
}
```

Useful helpers:

- `pc_date_is_holiday(jy, jm, jd, offset)` and
  `pc_gregorian_date_is_holiday_offset(gy, gm, gd, offset)`.
- `pc_events_for_gregorian_date(gy, gm, gd, offset, out, max)`.
- `pc_jalali_days_in_month(year, month)`, `pc_jalali_is_leap(year)`.
- Low-level conversions in `pc-jalali.h` and `pc-hijri.h` (JDN and direct
  conversion functions).

## Formatting (`pc-format.h`)

- `pc_format_custom(fmt, out, out_size, &jd, &hd, gy, gm, gd)` supports
  `%A %d %m %B %Y %y`, Hijri `%hd %hm %hB %hY`, Gregorian
  `%gd %gm %gB %gY` and `%%`. `%gB` is the short English month name.
- `pc_format_panel_label(preset, custom, out, out_size, ...)` formats the
  preset panel labels or `PC_FORMAT_CUSTOM`.
- `pc_format_tooltip(out, out_size, ...)` builds the multi-line panel tooltip.

All functions accept `NULL`/small buffers safely and truncate on a UTF-8
character boundary.

## i18n (`pc-i18n.h`)

Source strings are Persian (msgids). Translation catalogs are gettext `.mo`
files built from `po/<lang>.po` by `tools/compile-mo.py`.

```c
pc_i18n_init("en", localedir); /* explicit runtime language selection */
const char *text = pc_tr("امروز"); /* "Today" when en.mo is loaded */
bool persian_digits = pc_i18n_use_persian_digits();
```

`pc_i18n_init` checks `<localedir>/<lang>/LC_MESSAGES/<lang>.mo`, then flat
`<localedir>/<lang>.mo` and `<localedir>/persian-calendar.mo`. The
`PERSIAN_CALENDAR_LOCALEDIR` environment variable overrides the compiled-in
`PC_LOCALEDIR` when `localedir == NULL`. To add a language, add its code to
`po/LINGUAS`, create `po/<lang>.po` with the UI msgids translated, and rebuild;
the catalog is compiled and installed automatically.

## Personal events (`xfce/pc-user-events.h`)

This GLib-only helper stores personal events and notes in
`$XDG_CONFIG_HOME/xfce4/persian-calendar/events.ini` using `GKeyFile`.

```c
PcUserEvents *events = pc_user_events_new();
pc_user_events_load(events, NULL);

/* calendar: JALALI, HIJRI or GREGORIAN; year == 0 repeats every year. */
PcUserEvent *e = pc_user_events_add(events, PC_USER_EVENT_JALALI,
                                    1404, 7, 15, "Trip", "Pack bags", FALSE);

PcDayInfo day;
if (pc_day_info(1404, 7, 15, 0, &day)) {
  const PcUserEvent *found[PC_MAX_EVENTS_PER_DAY];
  size_t n = pc_user_events_for_day(events, &day, found,
                                    PC_MAX_EVENTS_PER_DAY);
  bool holiday = pc_user_events_day_has_holiday(events, &day);
  (void)n; (void)holiday; (void)e;
}

pc_user_events_save(events, NULL);
g_ptr_array_unref(events);
```

Validation helpers `pc_user_event_is_valid`, `pc_user_event_max_day` and
`pc_user_event_calendar_label` are available for editors. Invalid entries in
the INI file are skipped with a warning.

## Date search parser (`xfce/pc-dateparse.h`)

`pc_date_parse(text, calendar, hijri_offset, &jy, &jm, &jd)` parses numeric
`Y/M/D` or `D/M/Y` dates with `/`, `-`, `.`, `,` or spaces (Persian, Arabic or
ASCII digits) and named-month forms such as `15 Tir 1404` or `2 July 2024`.
`PC_DATE_AUTO` detects Gregorian years `>= 1700` and Jalali/Hijri otherwise;
because Jalali and Hijri year ranges overlap, callers should let users choose
the calendar explicitly for Hijri input.

## Theme helper (`xfce/pc-theme.h`)

GTK frontends can call `pc_theme_init()` once and `pc_theme_apply(mode)` with
`PC_THEME_AUTO`, `PC_THEME_LIGHT` or `PC_THEME_DARK`. Automatic mode follows
`GtkSettings` and switches to a high-contrast palette when the GTK theme is a
high-contrast theme. `pc_theme_system_dark(settings)` and
`pc_theme_system_high_contrast(settings)` expose the detection helpers.
