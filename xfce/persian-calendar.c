/* persian-calendar.c - Xfce panel plugin for the Persian (Jalali) calendar
 *
 * Pure C17 Xfce panel plugin for the Persian (Jalali) calendar.
 * Uses xfconf channel "persian-calendar" and keeps existing property names
 * compatible while providing i18n, themes, personal events, reminders,
 * date search, copy actions, accessibility support and reusable core APIs.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include <gtk/gtk.h>
#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#endif
#include <gio/gio.h>
#include <libxfce4panel/libxfce4panel.h>
#include <libxfce4ui/libxfce4ui.h>
#include <xfconf/xfconf.h>

#include "pc-calendar.h"
#include "pc-theme.h"
#include "pc-user-events.h"
#include "pc-dateparse.h"

/* Declare the type manually instead of G_DECLARE_FINAL_TYPE: older
 * libxfce4panel releases (such as 4.18) do not define an autoptr cleanup
 * function for XfcePanelPlugin, which the G_DECLARE macro chain requires. */
typedef struct _PersianCalendar PersianCalendar;
typedef struct _PersianCalendarClass PersianCalendarClass;

GType persian_calendar_get_type(void);

#define PERSIAN_TYPE_CALENDAR (persian_calendar_get_type())
#define PERSIAN_CALENDAR(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj), PERSIAN_TYPE_CALENDAR, PersianCalendar))
#define PERSIAN_IS_CALENDAR(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE((obj), PERSIAN_TYPE_CALENDAR))
#define PERSIAN_CALENDAR_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass), PERSIAN_TYPE_CALENDAR, \
                           PersianCalendarClass))
#define PERSIAN_IS_CALENDAR_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE((klass), PERSIAN_TYPE_CALENDAR))
#define PERSIAN_CALENDAR_GET_CLASS(obj) \
  (G_TYPE_INSTANCE_GET_CLASS((obj), PERSIAN_TYPE_CALENDAR, \
                             PersianCalendarClass))

struct _PersianCalendarClass {
  XfcePanelPluginClass parent_class;
};

#define XFCONF_CHANNEL_NAME "persian-calendar"
#define PROP_DISPLAY_FORMAT "/displayFormat"
#define PROP_CUSTOM_FONT "/customFont"
#define PROP_CUSTOM_FORMAT "/customFormat"
#define PROP_HOLIDAY_COLOR "/holidayColor"
#define PROP_NORMAL_COLOR "/normalColor"
#define PROP_HIJRI_OFFSET "/hijriOffset"
#define PROP_THEME "/theme"
#define PROP_LANGUAGE "/language"
#define PROP_REMINDERS_ENABLED "/remindersEnabled"
#define PROP_REMINDER_DAYS "/reminderDays"
#define PROP_SHOW_ICON "/showIcon"
#define PROP_SHOW_THEME_BUTTON "/showThemeButton"

#define DEFAULT_HOLIDAY_COLOR "#f38ba8"
#define DEFAULT_NORMAL_COLOR "#cdd6f4"
#define DEFAULT_CUSTOM_FORMAT "%d %B"
#define DEFAULT_FONT_FAMILY "Vazirmatn"
#define DEFAULT_FONT "Vazirmatn 13"
#define DEFAULT_FONT_SIZE (13 * PANGO_SCALE)
#define DEFAULT_THEME "auto"
#define DEFAULT_LANGUAGE "fa"
#define UPDATE_INTERVAL_SECONDS 60
#define HIJRI_OFFSET_LIMIT 2
#define REMINDER_DAYS_MAX 30
#define NOTIFICATION_TIMEOUT_MS 2000

#define WINDOW_MONTH_WIDTH 500
#define WINDOW_MONTH_HEIGHT 438
#define WINDOW_YEAR_WIDTH 540
#define WINDOW_YEAR_HEIGHT 630
#define WINDOW_CONFIG_WIDTH 430
#define WINDOW_CONFIG_HEIGHT 620

#ifndef PC_VERSION
#define PC_VERSION "1.0.0"
#endif

#define PC_(s) pc_tr(s)

typedef struct _CalendarWindow CalendarWindow;

struct _PersianCalendar {
  XfcePanelPlugin parent_instance;

  GtkWidget *content_box;
  GtkWidget *icon;
  GtkWidget *label;
  GtkWidget *window;

  XfconfChannel *channel;
  GtkSettings *gtk_settings;
  guint update_timer_id;
  int display_format;
  gchar *custom_font;   /* Pango font description, or NULL */
  gchar *custom_format; /* format string, never NULL after construct */
  gchar *holiday_color; /* "#rrggbb" */
  gchar *normal_color;  /* "#rrggbb" */
  int hijri_offset;
  PcThemeMode theme_mode;
  gchar *language; /* "auto", "fa", "en" */
  gboolean reminders_enabled;
  int reminder_days;
  gboolean show_icon;
  gboolean show_theme_button;

  PcUserEvents *user_events;
  GHashTable *reminded;
  guint event_generation;

  /* State remembered while the popup is closed. */
  gboolean state_valid;
  int last_view_year;
  int last_view_month;
  int last_sel_year;
  int last_sel_month;
  int last_sel_day;
  gboolean last_year_view;

  int dialog_depth;
  gint64 last_destroy_time; /* monotonic ms, avoids focus-out reopen loops */
};

typedef struct {
  GtkWidget *button;
  GtkWidget *main_lbl;
  GtkWidget *greg_lbl;
  GtkWidget *hijri_lbl;

  int year;  /* Jalali */
  int month; /* Jalali */
  int day;   /* Jalali */
  gboolean other_month;
  gboolean is_holiday;
  int index;
} DayCell;

typedef struct {
  GtkWidget *button;
  GtkWidget *label;

  int year;  /* Jalali */
  int month; /* Jalali */
  int day;   /* Jalali */
  gboolean in_month;
  gboolean is_holiday;
  int index;
} YearDayCell;

typedef struct {
  GtkWidget *box;
  GtkWidget *title_button;
  GtkWidget *title_label;
  GtkWidget *sub_label;
  GtkWidget *grid;
  YearDayCell cells[42];
} MiniMonth;

struct _CalendarWindow {
  PersianCalendar *calendar;
  GtkWidget *window;

  int view_year;
  int view_month;

  int sel_year;
  int sel_month;
  int sel_day;

  int today_year;
  int today_month;
  int today_day;

  GtkWidget *title_button;
  GtkWidget *title_label;
  GtkWidget *hijri_greg_label;
  GtkWidget *month_page;
  GtkWidget *year_scroll;
  GtkWidget *year_legend;
  GtkWidget *year_grid;
  GtkWidget *view_toggle;
  GtkWidget *today_button;
  GtkWidget *search_button;
  GtkWidget *events_button;
  GtkWidget *settings_button;
  GtkWidget *theme_button;
  GtkWidget *grid;
  GtkWidget *sidebar;
  GtkWidget *details_title;
  GtkWidget *details_date;
  GtkWidget *events_list_box;
  GtkWidget *upcoming_box;

  gboolean year_view;
  gboolean year_built;

  DayCell cells[42];
  MiniMonth months[12];

  /* Cached resolved day information; invalidated via event_generation. */
  PcDayInfo month_cache[42];
  int month_cache_year;
  int month_cache_month;
  guint month_cache_generation;
  gboolean month_cache_valid;

  PcDayInfo year_cache[12][42];
  int year_cache_year;
  guint year_cache_generation;
  gboolean year_cache_valid;
};

typedef struct {
  PcJalaliDate jd;
  PcHijriDate hd;
  int gy;
  int gm;
  int gd;
} ResolvedDate;

/* Generated by XFCE_PANEL_DEFINE_PLUGIN below; declare it for -Wmissing-prototypes. */
void persian_calendar_register_type(XfcePanelTypeModule *type_module);

/* Register the plugin with the Xfce panel. */
XFCE_PANEL_DEFINE_PLUGIN(PersianCalendar, persian_calendar)

/* Forward declarations for functions used across sections. */
static gboolean persian_calendar_update_label(gpointer user_data);
static void persian_calendar_update_icon_layout(PersianCalendar *calendar);
static void persian_calendar_events_changed(PersianCalendar *calendar);
static void persian_calendar_refresh_open_window(PersianCalendar *calendar);
static void persian_calendar_destroy_window(PersianCalendar *calendar);
static GtkWidget *create_calendar_window(PersianCalendar *calendar);
static void run_event_manager_dialog(PersianCalendar *calendar, GtkWindow *parent);
static void run_search_dialog(PersianCalendar *calendar, GtkWindow *parent);
static void run_config_dialog(PersianCalendar *plugin);
static gboolean pc_ui_is_rtl(void);
static void fit_and_position_popup(CalendarWindow *win);
static void schedule_popup_reposition(CalendarWindow *win);

/* --- Small helpers ------------------------------------------------------- */

static gboolean
pc_ui_is_rtl(void)
{
  return strcmp(pc_i18n_get_language(), "fa") == 0;
}

static GtkTextDirection
pc_ui_direction(void)
{
  return pc_ui_is_rtl() ? GTK_TEXT_DIR_RTL : GTK_TEXT_DIR_LTR;
}

static void
set_optional_string(gchar **field, const char *value, const char *fallback)
{
  g_free(*field);
  if (value != NULL && value[0] != '\0')
    *field = g_strdup(value);
  else if (fallback != NULL)
    *field = g_strdup(fallback);
  else
    *field = NULL;
}

static void
destroy_widget_cb(gpointer widget)
{
  gtk_widget_destroy(GTK_WIDGET(widget));
}

static void
css_provider_load(GtkCssProvider *provider, const char *css)
{
  g_autoptr(GError) error = NULL;
  if (!gtk_css_provider_load_from_data(provider, css, -1, &error))
    g_warning("Persian Calendar: CSS parse error: %s",
              error != NULL ? error->message : "unknown error");
}

static void
add_style_class(GtkWidget *widget, const char *name)
{
  if (widget != NULL)
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), name);
}

static void
remove_style_class(GtkWidget *widget, const char *name)
{
  if (widget != NULL)
    gtk_style_context_remove_class(gtk_widget_get_style_context(widget), name);
}

static void
set_accessible_name(GtkWidget *widget, const char *name)
{
  if (widget == NULL || name == NULL)
    return;
  AtkObject *accessible = gtk_widget_get_accessible(widget);
  if (accessible != NULL)
    atk_object_set_name(accessible, name);
}

static void
set_button_a11y(GtkWidget *widget, const char *name, const char *tooltip)
{
  set_accessible_name(widget, name);
  if (tooltip != NULL)
    gtk_widget_set_tooltip_text(widget, tooltip);
}

static gchar *
normalize_color(const char *input, const char *fallback)
{
  GdkRGBA rgba;

  if (input == NULL || input[0] == '\0' || !gdk_rgba_parse(&rgba, input)) {
    if (fallback == NULL || !gdk_rgba_parse(&rgba, fallback))
      return g_strdup(DEFAULT_NORMAL_COLOR);
  }

  const int r = CLAMP((int)(rgba.red * 255.0 + 0.5), 0, 255);
  const int g = CLAMP((int)(rgba.green * 255.0 + 0.5), 0, 255);
  const int b = CLAMP((int)(rgba.blue * 255.0 + 0.5), 0, 255);
  return g_strdup_printf("#%02x%02x%02x", r, g, b);
}

static gchar *
css_quote_family(const char *family)
{
  GString *s = g_string_new("\"");

  if (family != NULL) {
    for (const char *p = family; *p != '\0'; p++) {
      if (*p == '"' || *p == '\\')
        g_string_append_c(s, '\\');
      else if (*p == '\n' || *p == '\r')
        continue;
      g_string_append_c(s, *p);
    }
  }
  g_string_append_c(s, '"');
  return g_string_free(s, FALSE);
}

static gchar *
digits_str(int value)
{
  char buf[32];
  pc_to_persian_digits(value, buf, sizeof(buf));
  return g_strdup(buf);
}

static gchar *
resolve_language(const char *requested)
{
  if (requested != NULL && requested[0] != '\0'
      && g_ascii_strcasecmp(requested, "auto") != 0) {
    if (g_ascii_strcasecmp(requested, "fa") == 0
        || g_ascii_strcasecmp(requested, "en") == 0)
      return g_ascii_strdown(requested, -1);
    return g_strdup("en");
  }

  const gchar *const *names = g_get_language_names();
  for (size_t i = 0; names != NULL && names[i] != NULL; i++) {
    if (g_str_has_prefix(names[i], "fa"))
      return g_strdup("fa");
  }
  return g_strdup("en");
}

static void
persian_calendar_reload_language(PersianCalendar *calendar)
{
  g_autofree gchar *resolved = resolve_language(calendar->language);
  const char *localedir = g_getenv("PERSIAN_CALENDAR_LOCALEDIR");
  pc_i18n_init(resolved, localedir);
}

static void
persian_calendar_bump_events(PersianCalendar *calendar)
{
  calendar->event_generation++;
}

static gchar *
format_jalali_accessible(const PcDayInfo *info, gboolean holiday)
{
  g_autofree gchar *day = digits_str(info->day);
  g_autofree gchar *year = digits_str(info->year);
  g_autofree gchar *hday = digits_str(info->hijri.day);
  g_autofree gchar *hyear = digits_str(info->hijri.year);
  g_autofree gchar *greg = g_strdup_printf("%d/%d/%d", info->gy,
                                           info->gm, info->gd);
  /* Return an owned string; do not use g_autofree here because the caller
   * takes ownership of the returned accessibility label. */
  return g_strdup_printf(
    "%s %s %s %s، %s %s، %s %s %s %s%s",
    PC_(pc_jalali_weekday_names[info->weekday]), day,
    PC_(pc_jalali_month_names[info->month - 1]), year,
    PC_("میلادی"), greg,
    PC_("قمری"), hday, PC_(pc_hijri_month_names[info->hijri.month - 1]),
    hyear, holiday ? PC_("، تعطیل") : "");
}

static gboolean
day_has_custom_holiday(PersianCalendar *calendar, const PcDayInfo *info)
{
  return calendar->user_events != NULL
         && pc_user_events_day_has_holiday(calendar->user_events, info);
}

#define UPCOMING_HOLIDAY_LIMIT 3

typedef struct {
  int days_ahead;
  int year;
  int month;
  int day;
  gchar *title;
} UpcomingHoliday;

static int
collect_upcoming_holidays(PersianCalendar *calendar, int gy, int gm, int gd,
                          UpcomingHoliday *out, int max_count)
{
  if (max_count <= 0)
    return 0;

  const long start = pc_gregorian_to_jdn(gy, gm, gd);
  int count = 0;
  gboolean added_friday = FALSE;

  for (int ahead = 0; ahead <= 370 && count < max_count; ahead++) {
    int tgy = 0, tgm = 0, tgd = 0;
    pc_jdn_to_gregorian(start + ahead, &tgy, &tgm, &tgd);
    const PcJalaliDate jd = pc_gregorian_to_jalali(tgy, tgm, tgd);
    PcDayInfo info;
    if (!pc_day_info(jd.year, jd.month, jd.day, calendar->hijri_offset,
                     &info))
      continue;

    const gchar *found = NULL;
    PcResolvedEvent resolved[PC_MAX_EVENTS_PER_DAY];
    const size_t n = pc_events_for_jalali_date(
      jd.year, jd.month, jd.day, calendar->hijri_offset, resolved,
      PC_MAX_EVENTS_PER_DAY);
    for (size_t i = 0; i < n && found == NULL; i++) {
      if (resolved[i].event->holiday)
        found = resolved[i].event->title;
    }

    if (found == NULL && calendar->user_events != NULL) {
      const PcUserEvent *events[PC_MAX_EVENTS_PER_DAY];
      const size_t un = pc_user_events_for_day(
        calendar->user_events, &info, events, PC_MAX_EVENTS_PER_DAY);
      for (size_t i = 0; i < un && found == NULL; i++) {
        if (events[i]->holiday)
          found = events[i]->title;
      }
    }

    gboolean friday_fallback = FALSE;
    if (found == NULL && info.is_friday && !added_friday) {
      found = "جمعه";
      friday_fallback = TRUE;
    }
    if (found == NULL)
      continue;

    out[count].days_ahead = ahead;
    out[count].year = jd.year;
    out[count].month = jd.month;
    out[count].day = jd.day;
    out[count].title = g_strdup(PC_(found));
    count++;
    if (friday_fallback)
      added_friday = TRUE;
  }
  return count;
}

/* --- Cached day information ---------------------------------------------- */

static void
fill_month_info(CalendarWindow *win, int year, int month, PcDayInfo out[42])
{
  if (!pc_month_grid(year, month, win->calendar->hijri_offset, out)) {
    memset(out, 0, sizeof(PcDayInfo) * 42);
    return;
  }
  for (int i = 0; i < 42; i++) {
    if (day_has_custom_holiday(win->calendar, &out[i]))
      out[i].is_holiday = true;
  }
}

static const PcDayInfo *
get_month_grid(CalendarWindow *win, int year, int month)
{
  const guint generation = win->calendar->event_generation;
  if (win->month_cache_valid && win->month_cache_generation == generation
      && win->month_cache_year == year && win->month_cache_month == month)
    return win->month_cache;

  fill_month_info(win, year, month, win->month_cache);
  win->month_cache_year = year;
  win->month_cache_month = month;
  win->month_cache_generation = generation;
  win->month_cache_valid = TRUE;
  return win->month_cache;
}

static void
ensure_year_cache(CalendarWindow *win, int year)
{
  const guint generation = win->calendar->event_generation;
  if (win->year_cache_valid && win->year_cache_generation == generation
      && win->year_cache_year == year)
    return;

  for (int m = 0; m < 12; m++)
    fill_month_info(win, year, m + 1, win->year_cache[m]);
  win->year_cache_year = year;
  win->year_cache_generation = generation;
  win->year_cache_valid = TRUE;
}

/* --- Sidebar event list and details -------------------------------------- */

static void
add_event_widget(GtkWidget *container, const char *title, const char *note,
                 bool holiday, const char *type, gboolean user_event)
{
  GtkWidget *item = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  GtkStyleContext *item_ctx = gtk_widget_get_style_context(item);
  gtk_style_context_add_class(item_ctx, "event-item");
  if (holiday)
    gtk_style_context_add_class(item_ctx, "holiday");
  if (user_event)
    gtk_style_context_add_class(item_ctx, "user-event");

  GtkWidget *top_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);

  GtkWidget *title_lbl = gtk_label_new(title);
  gtk_label_set_line_wrap(GTK_LABEL(title_lbl), TRUE);
  gtk_label_set_xalign(GTK_LABEL(title_lbl), pc_ui_is_rtl() ? 1.0 : 0.0);
  gtk_style_context_add_class(gtk_widget_get_style_context(title_lbl),
                              "event-title");
  gtk_box_pack_start(GTK_BOX(top_row), title_lbl, TRUE, TRUE, 0);

  if (holiday) {
    GtkWidget *badge = gtk_label_new(PC_("تعطیل"));
    gtk_style_context_add_class(gtk_widget_get_style_context(badge),
                                "event-badge");
    gtk_box_pack_end(GTK_BOX(top_row), badge, FALSE, FALSE, 0);
  }

  gtk_box_pack_start(GTK_BOX(item), top_row, FALSE, FALSE, 0);

  if (note != NULL && note[0] != '\0') {
    GtkWidget *note_lbl = gtk_label_new(note);
    gtk_label_set_line_wrap(GTK_LABEL(note_lbl), TRUE);
    gtk_label_set_xalign(GTK_LABEL(note_lbl), pc_ui_is_rtl() ? 1.0 : 0.0);
    gtk_style_context_add_class(gtk_widget_get_style_context(note_lbl),
                                "event-note");
    gtk_box_pack_start(GTK_BOX(item), note_lbl, FALSE, FALSE, 0);
  }

  GtkWidget *type_lbl = gtk_label_new(type);
  gtk_label_set_xalign(GTK_LABEL(type_lbl), pc_ui_is_rtl() ? 1.0 : 0.0);
  gtk_style_context_add_class(gtk_widget_get_style_context(type_lbl),
                              "event-type");
  if (user_event)
    gtk_style_context_add_class(gtk_widget_get_style_context(type_lbl),
                                "user-event-type");
  gtk_box_pack_end(GTK_BOX(item), type_lbl, FALSE, FALSE, 0);

  gtk_box_pack_start(GTK_BOX(container), item, FALSE, FALSE, 0);
  gtk_widget_show_all(item);
}

static void
calendar_window_update_details(CalendarWindow *win)
{
  PcDayInfo info;
  if (!pc_day_info(win->sel_year, win->sel_month, win->sel_day,
                   win->calendar->hijri_offset, &info)) {
    return;
  }

  g_autofree gchar *sel_day = digits_str(win->sel_day);
  g_autofree gchar *sel_year = digits_str(win->sel_year);

  char title_text[256];
  g_snprintf(title_text, sizeof(title_text), "%s %s %s %s",
             PC_(pc_jalali_weekday_names[info.weekday]), sel_day,
             PC_(pc_jalali_month_names[win->sel_month - 1]), sel_year);
  gtk_label_set_text(GTK_LABEL(win->details_title), title_text);

  g_autofree gchar *hd_day = digits_str(info.hijri.day);
  g_autofree gchar *hd_year = digits_str(info.hijri.year);

  char date_text[256];
  g_snprintf(date_text, sizeof(date_text), "%d %s %d\n%s %s %s",
             info.gd, pc_gregorian_month_names_full[info.gm - 1], info.gy,
             hd_day, PC_(pc_hijri_month_names[info.hijri.month - 1]),
             hd_year);
  gtk_label_set_text(GTK_LABEL(win->details_date), date_text);

  /* Clear the events list. */
  GList *children = gtk_container_get_children(
    GTK_CONTAINER(win->events_list_box));
  g_list_free_full(children, destroy_widget_cb);

  size_t total_events = 0;
  PcResolvedEvent resolved[PC_MAX_EVENTS_PER_DAY];
  const size_t n = pc_events_for_jalali_date(
    win->sel_year, win->sel_month, win->sel_day,
    win->calendar->hijri_offset, resolved, PC_MAX_EVENTS_PER_DAY);
  for (size_t i = 0; i < n; i++) {
    const char *type = PC_("خورشیدی");
    if (resolved[i].source == PC_EVENT_SOURCE_LUNAR)
      type = PC_("قمری");
    else if (resolved[i].source == PC_EVENT_SOURCE_GREGORIAN)
      type = PC_("میلادی");
    add_event_widget(win->events_list_box, PC_(resolved[i].event->title), NULL,
                     resolved[i].event->holiday, type, FALSE);
    total_events++;
  }

  const PcUserEvent *user_events[PC_MAX_EVENTS_PER_DAY];
  const size_t user_count = pc_user_events_for_day(
    win->calendar->user_events, &info, user_events,
    PC_MAX_EVENTS_PER_DAY);
  for (size_t i = 0; i < user_count; i++) {
    const PcUserEvent *event = user_events[i];
    g_autofree gchar *type = g_strdup_printf(
      "%s • %s", PC_("شخصی"),
      PC_(pc_user_event_calendar_label(event->calendar)));
    add_event_widget(win->events_list_box, event->title, event->note,
                     event->holiday, type, TRUE);
    total_events++;
  }

  if (total_events == 0) {
    GtkWidget *no_event_lbl = gtk_label_new(
      PC_("مناسبتی برای این روز ثبت نشده است."));
    gtk_widget_set_halign(no_event_lbl, GTK_ALIGN_CENTER);
    gtk_label_set_line_wrap(GTK_LABEL(no_event_lbl), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(no_event_lbl),
                                "empty-events");
    gtk_box_pack_start(GTK_BOX(win->events_list_box), no_event_lbl,
                       FALSE, FALSE, 16);
    gtk_widget_show(no_event_lbl);
  }

  if (win->upcoming_box != NULL) {
    GList *upcoming_children = gtk_container_get_children(
      GTK_CONTAINER(win->upcoming_box));
    g_list_free_full(upcoming_children, destroy_widget_cb);

    int tgy = 0, tgm = 0, tgd = 0;
    pc_jalali_to_gregorian(win->today_year, win->today_month, win->today_day,
                           &tgy, &tgm, &tgd);
    UpcomingHoliday upcoming[UPCOMING_HOLIDAY_LIMIT];
    const int upcoming_count = collect_upcoming_holidays(
      win->calendar, tgy, tgm, tgd, upcoming, UPCOMING_HOLIDAY_LIMIT);
    const gboolean rtl = pc_ui_is_rtl();

    for (int i = 0; i < upcoming_count; i++) {
      const UpcomingHoliday *entry = &upcoming[i];
      GtkWidget *item = gtk_box_new(GTK_ORIENTATION_VERTICAL, 1);
      add_style_class(item, "upcoming-item");

      GtkWidget *name_lbl = gtk_label_new(entry->title);
      gtk_label_set_line_wrap(GTK_LABEL(name_lbl), TRUE);
      gtk_widget_set_halign(name_lbl, GTK_ALIGN_FILL);
      gtk_label_set_xalign(GTK_LABEL(name_lbl), rtl ? 1.0 : 0.0);
      add_style_class(name_lbl, "upcoming-name");
      gtk_box_pack_start(GTK_BOX(item), name_lbl, FALSE, FALSE, 0);

      g_autofree gchar *day_buf = digits_str(entry->day);
      g_autofree gchar *date_buf = g_strdup_printf(
        "%s %s", day_buf, PC_(pc_jalali_month_names[entry->month - 1]));
      g_autofree gchar *meta_buf = NULL;
      if (entry->days_ahead == 0) {
        meta_buf = g_strdup_printf("%s • %s", PC_("امروز"), date_buf);
      } else {
        g_autofree gchar *days_buf = digits_str(entry->days_ahead);
        meta_buf = g_strdup_printf("%s %s • %s", days_buf,
                                   PC_("روز دیگر"), date_buf);
      }
      GtkWidget *meta_lbl = gtk_label_new(meta_buf);
      gtk_label_set_line_wrap(GTK_LABEL(meta_lbl), TRUE);
      gtk_widget_set_halign(meta_lbl, GTK_ALIGN_FILL);
      gtk_label_set_xalign(GTK_LABEL(meta_lbl), rtl ? 1.0 : 0.0);
      add_style_class(meta_lbl, "upcoming-meta");
      gtk_box_pack_start(GTK_BOX(item), meta_lbl, FALSE, FALSE, 0);

      gtk_widget_show_all(item);
      gtk_box_pack_start(GTK_BOX(win->upcoming_box), item, FALSE, FALSE, 0);
      g_free(entry->title);
    }
  }
}

/* --- Month view rendering ------------------------------------------------ */

static void
calendar_window_render(CalendarWindow *win)
{
  g_autofree gchar *year_buf = digits_str(win->view_year);
  g_autofree gchar *title_text = g_strdup_printf(
    "%s %s", PC_(pc_jalali_month_names[win->view_month - 1]), year_buf);
  gtk_label_set_text(GTK_LABEL(win->title_label), title_text);
  if (!win->year_view) {
    gtk_widget_set_tooltip_text(win->title_button, NULL);
    set_accessible_name(win->title_button, title_text);
  }

  int gy1 = 0, gm1 = 0, gd1 = 0;
  int gy2 = 0, gm2 = 0, gd2 = 0;
  pc_jalali_to_gregorian(win->view_year, win->view_month, 1,
                         &gy1, &gm1, &gd1);
  const int cur_days = pc_jalali_days_in_month(win->view_year, win->view_month);
  pc_jalali_to_gregorian(win->view_year, win->view_month, cur_days,
                         &gy2, &gm2, &gd2);

  const PcHijriDate h1 = pc_gregorian_to_hijri_offset(
    gy1, gm1, gd1, win->calendar->hijri_offset);
  const PcHijriDate h2 = pc_gregorian_to_hijri_offset(
    gy2, gm2, gd2, win->calendar->hijri_offset);
  g_autofree gchar *hy1 = digits_str(h1.year);
  g_autofree gchar *hy2 = digits_str(h2.year);

  char hg_text[256];
  if (gy1 == gy2) {
    if (gm1 == gm2) {
      g_snprintf(hg_text, sizeof(hg_text), "%s %d  |  %s %s",
                 pc_gregorian_month_names_short[gm1 - 1], gy1,
                 PC_(pc_hijri_month_names[h1.month - 1]), hy1);
    } else {
      g_snprintf(hg_text, sizeof(hg_text), "%s - %s %d  |  %s - %s %s",
                 pc_gregorian_month_names_short[gm1 - 1],
                 pc_gregorian_month_names_short[gm2 - 1], gy1,
                 PC_(pc_hijri_month_names[h1.month - 1]),
                 PC_(pc_hijri_month_names[h2.month - 1]), hy1);
    }
  } else {
    g_snprintf(hg_text, sizeof(hg_text),
               "%s %d - %s %d  |  %s %s - %s %s",
               pc_gregorian_month_names_short[gm1 - 1], gy1,
               pc_gregorian_month_names_short[gm2 - 1], gy2,
               PC_(pc_hijri_month_names[h1.month - 1]), hy1,
               PC_(pc_hijri_month_names[h2.month - 1]), hy2);
  }
  gtk_label_set_text(GTK_LABEL(win->hijri_greg_label), hg_text);

  const PcDayInfo *grid = get_month_grid(win, win->view_year,
                                         win->view_month);

  for (int i = 0; i < 42; i++) {
    DayCell *cell = &win->cells[i];
    const PcDayInfo *info = &grid[i];
    cell->year = info->year;
    cell->month = info->month;
    cell->day = info->day;
    cell->other_month = info->other_month;
    cell->is_holiday = info->is_holiday
                       || day_has_custom_holiday(win->calendar, info);

    g_autofree gchar *main_buf = digits_str(cell->day);
    gtk_label_set_text(GTK_LABEL(cell->main_lbl), main_buf);

    char greg_buf[16];
    g_snprintf(greg_buf, sizeof(greg_buf), "%d", info->gd);
    gtk_label_set_text(GTK_LABEL(cell->greg_lbl), greg_buf);

    g_autofree gchar *hijri_buf = digits_str(info->hijri.day);
    gtk_label_set_text(GTK_LABEL(cell->hijri_lbl), hijri_buf);

    GtkStyleContext *ctx = gtk_widget_get_style_context(cell->button);
    gtk_style_context_remove_class(ctx, "other-month");
    gtk_style_context_remove_class(ctx, "holiday");
    gtk_style_context_remove_class(ctx, "current-day");
    gtk_style_context_remove_class(ctx, "selected");

    if (cell->other_month)
      gtk_style_context_add_class(ctx, "other-month");
    if (cell->is_holiday)
      gtk_style_context_add_class(ctx, "holiday");
    if (cell->year == win->today_year && cell->month == win->today_month
        && cell->day == win->today_day)
      gtk_style_context_add_class(ctx, "current-day");
    if (cell->year == win->sel_year && cell->month == win->sel_month
        && cell->day == win->sel_day)
      gtk_style_context_add_class(ctx, "selected");

    g_autofree gchar *a11y = format_jalali_accessible(info,
                                                      cell->is_holiday);
    set_accessible_name(cell->button, a11y);
    gtk_widget_set_tooltip_text(cell->button, a11y);
  }
}

/* --- Right-click copy menu ----------------------------------------------- */

typedef struct {
  PersianCalendar *calendar;
  int year;
  int month;
  int day;
} CopyContext;

static void
copy_context_free(gpointer data)
{
  CopyContext *ctx = data;
  if (ctx == NULL)
    return;
  if (ctx->calendar != NULL && ctx->calendar->dialog_depth > 0)
    ctx->calendar->dialog_depth--;
  g_free(ctx);
}

static void
on_copy_menu_item_activate(GtkMenuItem *item, gpointer user_data)
{
  (void)user_data;
  GtkWidget *menu = g_object_get_data(G_OBJECT(item), "copy-menu");
  CopyContext *ctx = menu != NULL
                       ? g_object_get_data(G_OBJECT(menu), "copy-context")
                       : NULL;
  if (ctx == NULL)
    return;

  const int kind = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(item),
                                                    "copy-kind"));
  int gy = 0, gm = 0, gd = 0;
  pc_jalali_to_gregorian(ctx->year, ctx->month, ctx->day, &gy, &gm, &gd);
  const PcJalaliDate jd = pc_gregorian_to_jalali(gy, gm, gd);
  const PcHijriDate hd = pc_gregorian_to_hijri_offset(
    gy, gm, gd, ctx->calendar->hijri_offset);

  char text[256];
  text[0] = '\0';
  switch (kind) {
    case 0:
      pc_format_custom("%Y/%m/%d", text, sizeof(text), &jd, &hd, gy, gm, gd);
      break;
    case 1:
      pc_format_custom("%hY/%hm/%hd", text, sizeof(text), &jd, &hd,
                       gy, gm, gd);
      break;
    case 2:
      pc_format_custom("%gY/%gm/%gd", text, sizeof(text), &jd, &hd,
                       gy, gm, gd);
      break;
    case 3:
    default: {
      const char *custom = ctx->calendar->custom_format;
      if (custom == NULL || custom[0] == '\0')
        custom = "%d %B %Y";
      pc_format_custom(custom, text, sizeof(text), &jd, &hd, gy, gm, gd);
      break;
    }
  }

  if (text[0] != '\0') {
    GtkClipboard *clipboard = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    if (clipboard != NULL)
      gtk_clipboard_set_text(clipboard, text, -1);
  }
  if (menu != NULL)
    gtk_menu_popdown(GTK_MENU(menu));
}

static void
on_copy_menu_deactivate(GtkMenuShell *menu, gpointer user_data)
{
  (void)menu;
  gtk_widget_destroy(GTK_WIDGET(user_data));
}

static gboolean
on_day_button_press(GtkWidget *button, GdkEventButton *event,
                    gpointer user_data)
{
  CalendarWindow *win = user_data;
  if (event->type != GDK_BUTTON_PRESS || event->button != 3)
    return FALSE;

  int year = 0, month = 0, day = 0;
  DayCell *cell = g_object_get_data(G_OBJECT(button), "day-cell");
  if (cell != NULL) {
    year = cell->year;
    month = cell->month;
    day = cell->day;
  } else {
    YearDayCell *ycell = g_object_get_data(G_OBJECT(button), "year-cell");
    if (ycell == NULL)
      return FALSE;
    year = ycell->year;
    month = ycell->month;
    day = ycell->day;
  }

  CopyContext *ctx = g_new0(CopyContext, 1);
  ctx->calendar = win->calendar;
  ctx->year = year;
  ctx->month = month;
  ctx->day = day;
  win->calendar->dialog_depth++;

  GtkWidget *menu = gtk_menu_new();
  g_object_set_data_full(G_OBJECT(menu), "copy-context", ctx,
                         copy_context_free);
  static const char *const labels[] = {
    N_("کپی تاریخ شمسی"),
    N_("کپی تاریخ قمری"),
    N_("کپی تاریخ میلادی"),
    N_("کپی با قالب سفارشی"),
  };
  for (int kind = 0; kind < 4; kind++) {
    GtkWidget *item = gtk_menu_item_new_with_label(pc_tr(labels[kind]));
    g_object_set_data(G_OBJECT(item), "copy-kind", GINT_TO_POINTER(kind));
    g_object_set_data(G_OBJECT(item), "copy-menu", menu);
    g_signal_connect(item, "activate",
                     G_CALLBACK(on_copy_menu_item_activate), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
  }
  gtk_widget_show_all(menu);
  gtk_menu_attach_to_widget(GTK_MENU(menu), button, NULL);
  g_signal_connect(menu, "deactivate",
                   G_CALLBACK(on_copy_menu_deactivate), menu);
  gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)event);
  return TRUE;
}

/* --- Full-year view ------------------------------------------------------ */

static void
update_view_toggle(CalendarWindow *win)
{
  if (win->view_toggle == NULL)
    return;

  const char *label = win->year_view ? PC_("ماه") : PC_("سال");
  const char *tip = win->year_view ? PC_("بازگشت به نمای ماه")
                                   : PC_("نمایش سال کامل");
  gtk_button_set_label(GTK_BUTTON(win->view_toggle), label);
  set_accessible_name(win->view_toggle, tip);
  gtk_widget_set_tooltip_text(win->view_toggle, tip);
}

static void
calendar_focus_selected(CalendarWindow *win)
{
  if (win == NULL || win->window == NULL)
    return;

  if (win->year_view) {
    for (int m = 0; m < 12; m++) {
      MiniMonth *mm = &win->months[m];
      for (int i = 0; i < 42; i++) {
        YearDayCell *cell = &mm->cells[i];
        if (cell->year == win->sel_year && cell->month == win->sel_month
            && cell->day == win->sel_day) {
          gtk_widget_grab_focus(cell->button);
          /* Focusing a day cell makes GtkScrolledWindow align that cell with
           * the top edge, hiding the month title. Keep the selected month's
           * card (or the top of the view for the first row) in view instead. */
          if (win->year_scroll != NULL) {
            GtkWidget *child = gtk_bin_get_child(
              GTK_BIN(win->year_scroll));
            int tx = 0, ty = 0;
            if (child != NULL
                && gtk_widget_translate_coordinates(
                     mm->box, child, 0, 0, &tx, &ty)) {
              GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(
                GTK_SCROLLED_WINDOW(win->year_scroll));
              const double page = gtk_adjustment_get_page_size(adj);
              double max = gtk_adjustment_get_upper(adj) - page;
              if (max < 0.0)
                max = 0.0;
              double target = (m < 4) ? 0.0 : (double)ty - 6.0;
              gtk_adjustment_set_value(adj, CLAMP(target, 0.0, max));
            }
          }
          return;
        }
      }
    }
    return;
  }

  for (int i = 0; i < 42; i++) {
    DayCell *cell = &win->cells[i];
    if (cell->year == win->sel_year && cell->month == win->sel_month
        && cell->day == win->sel_day) {
      gtk_widget_grab_focus(cell->button);
      return;
    }
  }
}

static void
calendar_switch_to_month(CalendarWindow *win, int year, int month)
{
  win->view_year = year;
  win->view_month = month;
  win->year_view = FALSE;

  if (win->year_scroll != NULL)
    gtk_widget_hide(win->year_scroll);
  if (win->month_page != NULL)
    gtk_widget_show(win->month_page);
  if (win->sidebar != NULL)
    gtk_widget_show(win->sidebar);

  update_view_toggle(win);
  calendar_window_render(win);
  calendar_window_update_details(win);
  fit_and_position_popup(win);
  schedule_popup_reposition(win);
}

static void
on_year_month_clicked(GtkButton *button, gpointer user_data)
{
  CalendarWindow *win = user_data;
  const int month = GPOINTER_TO_INT(
    g_object_get_data(G_OBJECT(button), "month-index"));

  if (month >= 1 && month <= 12)
    calendar_switch_to_month(win, win->view_year, month);
}

static void
on_year_day_clicked(GtkWidget *button, gpointer user_data)
{
  CalendarWindow *win = user_data;
  YearDayCell *cell = g_object_get_data(G_OBJECT(button), "year-cell");
  if (cell == NULL)
    return;

  win->sel_year = cell->year;
  win->sel_month = cell->month;
  win->sel_day = cell->day;
  calendar_switch_to_month(win, cell->year, cell->month);
  calendar_focus_selected(win);
}

static void
build_year_view(CalendarWindow *win)
{
  static const char *const weekday_short[7] = {
    "ش", "ی", "د", "س", "چ", "پ", "ج",
  };

  if (win->year_built)
    return;
  win->year_built = TRUE;

  for (int m = 0; m < 12; m++) {
    MiniMonth *mm = &win->months[m];

    mm->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_style_context_add_class(gtk_widget_get_style_context(mm->box),
                                "year-month-card");

    mm->title_button = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(mm->title_button), GTK_RELIEF_NONE);
    gtk_style_context_add_class(
      gtk_widget_get_style_context(mm->title_button), "year-month-title");
    mm->title_label = gtk_label_new(PC_(pc_jalali_month_names[m]));
    gtk_container_add(GTK_CONTAINER(mm->title_button), mm->title_label);
    g_object_set_data(G_OBJECT(mm->title_button), "month-index",
                      GINT_TO_POINTER(m + 1));
    g_signal_connect(mm->title_button, "clicked",
                     G_CALLBACK(on_year_month_clicked), win);
    gtk_box_pack_start(GTK_BOX(mm->box), mm->title_button, FALSE, FALSE, 0);

    mm->sub_label = gtk_label_new("");
    gtk_style_context_add_class(gtk_widget_get_style_context(mm->sub_label),
                                "year-month-sub");
    gtk_box_pack_start(GTK_BOX(mm->box), mm->sub_label, FALSE, FALSE, 0);

    mm->grid = gtk_grid_new();
    gtk_grid_set_row_homogeneous(GTK_GRID(mm->grid), TRUE);
    gtk_grid_set_column_homogeneous(GTK_GRID(mm->grid), TRUE);
    gtk_widget_set_direction(mm->grid, GTK_TEXT_DIR_LTR);

    for (int i = 0; i < 7; i++) {
      GtkWidget *lbl = gtk_label_new(PC_(weekday_short[i]));
      GtkStyleContext *ctx = gtk_widget_get_style_context(lbl);
      gtk_style_context_add_class(ctx, "year-weekday");
      if (i == 6)
        gtk_style_context_add_class(ctx, "weekend");
      /* Saturday at the far right (column 6), Friday at the far left. */
      gtk_grid_attach(GTK_GRID(mm->grid), lbl, 6 - i, 0, 1, 1);
    }

    for (int row = 0; row < 6; row++) {
      for (int col = 0; col < 7; col++) {
        const int index = row * 7 + col;
        YearDayCell *cell = &mm->cells[index];
        cell->index = index;
        cell->button = gtk_button_new();
        gtk_button_set_relief(GTK_BUTTON(cell->button), GTK_RELIEF_NONE);
        gtk_widget_set_can_focus(cell->button, TRUE);
        gtk_style_context_add_class(gtk_widget_get_style_context(cell->button),
                                    "year-day");

        cell->label = gtk_label_new("");
        gtk_style_context_add_class(gtk_widget_get_style_context(cell->label),
                                    "year-day-label");
        gtk_container_add(GTK_CONTAINER(cell->button), cell->label);

        g_object_set_data(G_OBJECT(cell->button), "year-cell", cell);
        g_signal_connect(cell->button, "clicked",
                         G_CALLBACK(on_year_day_clicked), win);
        g_signal_connect(cell->button, "button-press-event",
                         G_CALLBACK(on_day_button_press), win);
        gtk_grid_attach(GTK_GRID(mm->grid), cell->button, 6 - col,
                        row + 1, 1, 1);
      }
    }

    gtk_box_pack_start(GTK_BOX(mm->box), mm->grid, FALSE, FALSE, 0);
    /* Months flow right-to-left, Farvardin at the top-right. */
    gtk_grid_attach(GTK_GRID(win->year_grid), mm->box, 3 - (m % 4),
                    m / 4, 1, 1);
  }

  gtk_widget_show_all(win->year_grid);
}

static void
update_mini_month_subtitle(CalendarWindow *win, MiniMonth *mm, int month)
{
  int gy1 = 0, gm1 = 0, gd1 = 0;
  int gy2 = 0, gm2 = 0, gd2 = 0;
  const int last_day = pc_jalali_days_in_month(win->view_year, month);
  pc_jalali_to_gregorian(win->view_year, month, 1, &gy1, &gm1, &gd1);
  pc_jalali_to_gregorian(win->view_year, month, last_day, &gy2, &gm2, &gd2);

  char sub[128];
  if (gy1 == gy2 && gm1 == gm2)
    g_snprintf(sub, sizeof(sub), "%s %d",
               pc_gregorian_month_names_short[gm1 - 1], gy1);
  else if (gy1 == gy2)
    g_snprintf(sub, sizeof(sub), "%s – %s %d",
               pc_gregorian_month_names_short[gm1 - 1],
               pc_gregorian_month_names_short[gm2 - 1], gy1);
  else
    g_snprintf(sub, sizeof(sub), "%s %d – %s %d",
               pc_gregorian_month_names_short[gm1 - 1], gy1,
               pc_gregorian_month_names_short[gm2 - 1], gy2);
  gtk_label_set_text(GTK_LABEL(mm->sub_label), sub);
}

static void
calendar_window_render_year(CalendarWindow *win)
{
  g_autofree gchar *year_buf = digits_str(win->view_year);
  g_autofree gchar *title_text = g_strdup_printf("%s %s", PC_("سال"),
                                                 year_buf);
  gtk_label_set_text(GTK_LABEL(win->title_label), title_text);
  set_accessible_name(win->title_button, PC_("رفتن به ماه جاری"));
  gtk_widget_set_tooltip_text(win->title_button, PC_("رفتن به ماه جاری"));

  int gy1 = 0, gm1 = 0, gd1 = 0;
  int gy2 = 0, gm2 = 0, gd2 = 0;
  pc_jalali_to_gregorian(win->view_year, 1, 1, &gy1, &gm1, &gd1);
  const int last_days = pc_jalali_days_in_month(win->view_year, 12);
  pc_jalali_to_gregorian(win->view_year, 12, last_days, &gy2, &gm2, &gd2);

  const PcHijriDate h1 = pc_gregorian_to_hijri_offset(
    gy1, gm1, gd1, win->calendar->hijri_offset);
  const PcHijriDate h2 = pc_gregorian_to_hijri_offset(
    gy2, gm2, gd2, win->calendar->hijri_offset);
  g_autofree gchar *hy1 = digits_str(h1.year);
  g_autofree gchar *hy2 = digits_str(h2.year);
  char hg_text[256];
  g_snprintf(hg_text, sizeof(hg_text),
             "%s %d – %s %d  |  %s %s – %s %s",
             pc_gregorian_month_names_short[gm1 - 1], gy1,
             pc_gregorian_month_names_short[gm2 - 1], gy2,
             PC_(pc_hijri_month_names[h1.month - 1]), hy1,
             PC_(pc_hijri_month_names[h2.month - 1]), hy2);
  gtk_label_set_text(GTK_LABEL(win->hijri_greg_label), hg_text);

  ensure_year_cache(win, win->view_year);

  for (int m = 0; m < 12; m++) {
    MiniMonth *mm = &win->months[m];
    const int month = m + 1;
    const PcDayInfo *grid = win->year_cache[m];

    gtk_label_set_text(GTK_LABEL(mm->title_label),
                       PC_(pc_jalali_month_names[m]));
    g_autofree gchar *month_tip = g_strdup_printf(
      "%s %s", PC_("نمایش ماه"), PC_(pc_jalali_month_names[m]));
    set_accessible_name(mm->title_button, month_tip);
    gtk_widget_set_tooltip_text(mm->title_button, month_tip);
    update_mini_month_subtitle(win, mm, month);

    remove_style_class(mm->box, "current-month");
    if (win->view_year == win->today_year
        && month == win->today_month)
      add_style_class(mm->box, "current-month");

    for (int i = 0; i < 42; i++) {
      YearDayCell *cell = &mm->cells[i];
      const PcDayInfo *info = &grid[i];
      cell->year = info->year;
      cell->month = info->month;
      cell->day = info->day;
      cell->in_month = !info->other_month;
      cell->is_holiday = info->is_holiday
                         || day_has_custom_holiday(win->calendar, info);

      g_autofree gchar *day_buf = digits_str(cell->day);
      gtk_label_set_text(GTK_LABEL(cell->label), day_buf);

      GtkStyleContext *ctx = gtk_widget_get_style_context(cell->button);
      gtk_style_context_remove_class(ctx, "other-month");
      gtk_style_context_remove_class(ctx, "holiday");
      gtk_style_context_remove_class(ctx, "today");
      gtk_style_context_remove_class(ctx, "selected");

      if (!cell->in_month)
        gtk_style_context_add_class(ctx, "other-month");
      if (cell->is_holiday)
        gtk_style_context_add_class(ctx, "holiday");
      if (cell->year == win->today_year && cell->month == win->today_month
          && cell->day == win->today_day)
        gtk_style_context_add_class(ctx, "today");
      if (cell->year == win->sel_year && cell->month == win->sel_month
          && cell->day == win->sel_day)
        gtk_style_context_add_class(ctx, "selected");

      g_autofree gchar *a11y = format_jalali_accessible(info,
                                                        cell->is_holiday);
      set_accessible_name(cell->button, a11y);
      gtk_widget_set_tooltip_text(cell->button, a11y);
    }
  }
}

/* --- Navigation and activation ------------------------------------------- */

static void
jump_to_today(CalendarWindow *win)
{
  win->sel_year = win->today_year;
  win->sel_month = win->today_month;
  win->sel_day = win->today_day;
  calendar_switch_to_month(win, win->today_year, win->today_month);
  calendar_focus_selected(win);
}

static void
on_view_toggle_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;

  win->year_view = !win->year_view;

  if (win->year_view) {
    if (!win->year_built)
      build_year_view(win);
    gtk_widget_hide(win->month_page);
    if (win->sidebar != NULL)
      gtk_widget_hide(win->sidebar);
    gtk_widget_show_all(win->year_scroll);
    update_view_toggle(win);
    calendar_window_render_year(win);
  } else {
    gtk_widget_hide(win->year_scroll);
    gtk_widget_show(win->month_page);
    if (win->sidebar != NULL)
      gtk_widget_show(win->sidebar);
    update_view_toggle(win);
    calendar_window_render(win);
    calendar_window_update_details(win);
  }
  fit_and_position_popup(win);
  schedule_popup_reposition(win);
  calendar_focus_selected(win);
}

static void
on_day_clicked(GtkWidget *button, gpointer user_data)
{
  CalendarWindow *win = user_data;

  for (int i = 0; i < 42; i++) {
    DayCell *cell = &win->cells[i];
    if (cell->button != button)
      continue;

    win->sel_year = cell->year;
    win->sel_month = cell->month;
    win->sel_day = cell->day;

    /* Clicking a faded day from an adjacent month jumps to that month. */
    if (cell->other_month) {
      win->view_year = cell->year;
      win->view_month = cell->month;
      calendar_window_render(win);
      calendar_focus_selected(win);
    } else {
      for (int j = 0; j < 42; j++) {
        if (j == i)
          add_style_class(win->cells[j].button, "selected");
        else
          remove_style_class(win->cells[j].button, "selected");
      }
    }

    calendar_window_update_details(win);
    return;
  }
}

static void
on_prev_month_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;

  if (win->year_view) {
    win->view_year--;
    calendar_window_render_year(win);
    return;
  }

  win->view_month--;
  if (win->view_month == 0) {
    win->view_month = 12;
    win->view_year--;
  }
  calendar_window_render(win);
}

static void
on_next_month_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;

  if (win->year_view) {
    win->view_year++;
    calendar_window_render_year(win);
    return;
  }

  win->view_month++;
  if (win->view_month == 13) {
    win->view_month = 1;
    win->view_year++;
  }
  calendar_window_render(win);
}

static void
on_today_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  jump_to_today(user_data);
}

static void
on_title_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;
  if (win->year_view)
    jump_to_today(win);
}

static gboolean
on_window_key_press(GtkWidget *widget, GdkEventKey *event, gpointer user_data)
{
  CalendarWindow *win = user_data;

  if (event->keyval == GDK_KEY_Escape) {
    gtk_widget_destroy(widget);
    return TRUE;
  }
  if ((event->state & (GDK_CONTROL_MASK | GDK_MOD1_MASK)) != 0)
    return FALSE;

  if (event->keyval == GDK_KEY_t || event->keyval == GDK_KEY_T
      || event->keyval == GDK_KEY_Home) {
    jump_to_today(win);
    return TRUE;
  }
  if (event->keyval == GDK_KEY_Page_Up) {
    on_prev_month_clicked(NULL, win);
    return TRUE;
  }
  if (event->keyval == GDK_KEY_Page_Down) {
    on_next_month_clicked(NULL, win);
    return TRUE;
  }

  int drow = 0, dcol = 0;
  if (event->keyval == GDK_KEY_Up)
    drow = -1;
  else if (event->keyval == GDK_KEY_Down)
    drow = 1;
  else if (event->keyval == GDK_KEY_Left)
    dcol = 1; /* visual left in the LTR grid is a higher column index */
  else if (event->keyval == GDK_KEY_Right)
    dcol = -1;
  else
    return FALSE;

  GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(win->window));
  if (focus == NULL)
    return FALSE;

  if (!win->year_view) {
    for (int i = 0; i < 42; i++) {
      if (win->cells[i].button != focus)
        continue;
      const int row = i / 7 + drow;
      const int col = i % 7 + dcol;
      if (row < 0 || row >= 6 || col < 0 || col >= 7)
        return TRUE;
      gtk_widget_grab_focus(win->cells[row * 7 + col].button);
      return TRUE;
    }
    return FALSE;
  }

  for (int m = 0; m < 12; m++) {
    MiniMonth *mm = &win->months[m];
    for (int i = 0; i < 42; i++) {
      if (mm->cells[i].button != focus)
        continue;
      const int row = i / 7 + drow;
      const int col = i % 7 + dcol;
      if (row < 0 || row >= 6 || col < 0 || col >= 7)
        return TRUE;
      gtk_widget_grab_focus(mm->cells[row * 7 + col].button);
      return TRUE;
    }
  }
  return FALSE;
}

/* --- Theme button and popup lifecycle ------------------------------------ */

static const char *
theme_mode_label(PcThemeMode mode)
{
  switch (mode) {
    case PC_THEME_LIGHT:
      return PC_("روشن");
    case PC_THEME_DARK:
      return PC_("تیره");
    case PC_THEME_AUTO:
    default:
      return PC_("خودکار");
  }
}

static const char *
theme_mode_symbol(PcThemeMode mode)
{
  switch (mode) {
    case PC_THEME_LIGHT:
      return "☀";
    case PC_THEME_DARK:
      return "☾";
    case PC_THEME_AUTO:
    default:
      return "◐";
  }
}

static void
update_theme_button(CalendarWindow *win)
{
  if (win == NULL || win->theme_button == NULL)
    return;
  PersianCalendar *calendar = win->calendar;
  gtk_button_set_label(GTK_BUTTON(win->theme_button),
                       theme_mode_symbol(calendar->theme_mode));
  g_autofree gchar *tip = g_strdup_printf("%s: %s", PC_("پوسته"),
                                          theme_mode_label(calendar->theme_mode));
  set_accessible_name(win->theme_button, tip);
  gtk_widget_set_tooltip_text(win->theme_button, tip);
  gtk_widget_set_visible(win->theme_button, calendar->show_theme_button);
}

static void
persian_calendar_set_theme_mode(PersianCalendar *calendar, PcThemeMode mode,
                                gboolean persist)
{
  calendar->theme_mode = mode;
  pc_theme_apply(mode);
  if (persist && calendar->channel != NULL)
    xfconf_channel_set_string(calendar->channel, PROP_THEME,
                              pc_theme_mode_to_string(mode));
  if (calendar->window != NULL) {
    CalendarWindow *win = g_object_get_data(G_OBJECT(calendar->window),
                                            "calendar-window");
    update_theme_button(win);
  }
}

static void
on_theme_button_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;
  PcThemeMode next = PC_THEME_AUTO;
  switch (win->calendar->theme_mode) {
    case PC_THEME_AUTO:
      next = PC_THEME_LIGHT;
      break;
    case PC_THEME_LIGHT:
      next = PC_THEME_DARK;
      break;
    case PC_THEME_DARK:
    default:
      next = PC_THEME_AUTO;
      break;
  }
  persian_calendar_set_theme_mode(win->calendar, next, TRUE);
}

static void
persian_calendar_destroy_window(PersianCalendar *calendar)
{
  if (calendar == NULL)
    return;
  if (calendar->window != NULL) {
    GtkWidget *window = calendar->window;
    calendar->window = NULL;
    gtk_widget_destroy(window);
  }
}

static void
on_window_destroy(GtkWidget *widget, gpointer user_data)
{
  PersianCalendar *calendar = PERSIAN_CALENDAR(user_data);
  CalendarWindow *win = g_object_get_data(G_OBJECT(widget), "calendar-window");

  if (win != NULL) {
    calendar->state_valid = TRUE;
    calendar->last_view_year = win->view_year;
    calendar->last_view_month = win->view_month;
    calendar->last_sel_year = win->sel_year;
    calendar->last_sel_month = win->sel_month;
    calendar->last_sel_day = win->sel_day;
    calendar->last_year_view = win->year_view;
    win->window = NULL;
  }
  if (calendar->window == widget)
    calendar->window = NULL;
  calendar->last_destroy_time = g_get_monotonic_time() / 1000;
}

static gboolean
on_window_focus_out(GtkWidget *widget, GdkEventFocus *event, gpointer user_data)
{
  (void)event;
  PersianCalendar *calendar = PERSIAN_CALENDAR(user_data);

  if (calendar->dialog_depth > 0)
    return FALSE;
  if (calendar->window == widget)
    gtk_widget_destroy(widget);
  return FALSE;
}

static gboolean
popup_anchor_rect(PersianCalendar *calendar, GdkRectangle *rect)
{
  if (calendar == NULL || rect == NULL)
    return FALSE;

  GtkWidget *anchor = calendar->content_box != NULL
                        ? calendar->content_box : GTK_WIDGET(calendar);
  if (anchor == NULL || !gtk_widget_get_realized(anchor))
    return FALSE;

  GtkWidget *toplevel = gtk_widget_get_toplevel(anchor);
  if (toplevel == NULL || !gtk_widget_get_realized(toplevel))
    return FALSE;

  GdkWindow *top_window = gtk_widget_get_window(toplevel);
  if (top_window == NULL)
    return FALSE;

  int tx = 0, ty = 0;
  if (!gtk_widget_translate_coordinates(anchor, toplevel, 0, 0, &tx, &ty))
    return FALSE;

  int ox = 0, oy = 0;
  gdk_window_get_origin(top_window, &ox, &oy);

  GtkAllocation alloc;
  gtk_widget_get_allocation(anchor, &alloc);
  int width = alloc.width > 0 ? alloc.width
                              : gtk_widget_get_allocated_width(anchor);
  int height = alloc.height > 0 ? alloc.height
                                : gtk_widget_get_allocated_height(anchor);
  if (width <= 0 || height <= 0) {
    GtkRequisition req;
    gtk_widget_get_preferred_size(anchor, NULL, &req);
    width = req.width;
    height = req.height;
  }
  if (width <= 0 || height <= 0)
    return FALSE;

  rect->x = ox + tx;
  rect->y = oy + ty;
  rect->width = width;
  rect->height = height;
  return TRUE;
}

static void
fit_and_position_popup(CalendarWindow *win)
{
  if (win == NULL || win->window == NULL
      || !GTK_IS_WINDOW(win->window))
    return;

  GtkWindow *window = GTK_WINDOW(win->window);
  GdkDisplay *display = gtk_widget_get_display(win->window);
  if (display == NULL)
    return;

  GdkRectangle anchor = {0};
  const gboolean have_anchor = popup_anchor_rect(win->calendar, &anchor);

  GdkMonitor *monitor = NULL;
  if (have_anchor) {
    monitor = gdk_display_get_monitor_at_point(
      display, anchor.x + anchor.width / 2,
      anchor.y + anchor.height / 2);
  }
  if (monitor == NULL)
    monitor = gdk_display_get_primary_monitor(display);
  if (monitor == NULL && gdk_display_get_n_monitors(display) > 0)
    monitor = gdk_display_get_monitor(display, 0);
  if (monitor == NULL)
    return;

  GdkRectangle workarea;
  gdk_monitor_get_workarea(monitor, &workarea);
  if (workarea.width <= 0 || workarea.height <= 0)
    return;

  int width = 0;
  int height = 0;
  if (win->year_view) {
    /* The year view lives inside a scrolled window, whose preferred height
     * is only a tiny minimum. Use explicit dimensions so the popup does not
     * shrink to a strip or get positioned using stale geometry. */
    width = WINDOW_YEAR_WIDTH;
    height = WINDOW_YEAR_HEIGHT;
    if (win->year_grid != NULL) {
      int min_w = 0, nat_w = 0;
      gtk_widget_get_preferred_width(win->year_grid, &min_w, &nat_w);
      width = MAX(width, nat_w);
    }
  } else {
    GtkRequisition req;
    gtk_widget_get_preferred_size(win->window, NULL, &req);
    width = MAX(WINDOW_MONTH_WIDTH, req.width);
    height = MAX(WINDOW_MONTH_HEIGHT, req.height);
  }

  const int margin = 8;
  int avail_w = workarea.width - margin * 2;
  int avail_h = workarea.height - margin * 2;
  if (avail_w < 160)
    avail_w = workarea.width;
  if (avail_h < 160)
    avail_h = workarea.height;
  if (width > avail_w)
    width = avail_w;
  if (height > avail_h)
    height = avail_h;
  if (width < 1)
    width = 1;
  if (height < 1)
    height = 1;

  int cur_w = 0, cur_h = 0;
  gtk_window_get_size(window, &cur_w, &cur_h);
  if (cur_w != width || cur_h != height)
    gtk_window_resize(window, width, height);

  const int min_x = workarea.x + margin;
  const int max_x = workarea.x + workarea.width - margin - width;
  const int min_y = workarea.y + margin;
  const int max_y = workarea.y + workarea.height - margin - height;

  int x = 0;
  int y = 0;
  if (have_anchor) {
    const int gap = 2;
    const gboolean vertical =
      win->calendar != NULL
      && xfce_panel_plugin_get_orientation(
           XFCE_PANEL_PLUGIN(win->calendar)) == GTK_ORIENTATION_VERTICAL;
    if (vertical) {
      const gboolean panel_on_left =
        anchor.x + anchor.width / 2
        <= workarea.x + workarea.width / 2;
      x = panel_on_left
            ? anchor.x + anchor.width + gap
            : anchor.x - width - gap;
      y = anchor.y + (anchor.height - height) / 2;
    } else {
      /* Horizontal panel: always attach below the clicked plugin widget,
       * falling back above only when the panel is at the bottom edge. */
      x = anchor.x + (anchor.width - width) / 2;
      const int below_y = anchor.y + anchor.height + gap;
      const int above_y = anchor.y - height - gap;
      y = below_y;
      if (below_y + height > workarea.y + workarea.height - margin
          && above_y >= min_y)
        y = above_y;
    }
  } else {
    /* No realized anchor widget: place below the top of the work area. */
    x = workarea.x + (workarea.width - width) / 2;
    y = workarea.y + margin;
  }

  if (max_x >= min_x)
    x = CLAMP(x, min_x, max_x);
  else
    x = workarea.x;
  if (max_y >= min_y)
    y = CLAMP(y, min_y, max_y);
  else
    y = workarea.y;

  int cur_x = 0, cur_y = 0;
  gtk_window_get_position(window, &cur_x, &cur_y);
  if (cur_x != x || cur_y != y)
    gtk_window_move(window, x, y);
}

static void
focus_popup_window(GtkWidget *window)
{
  if (window == NULL)
    return;
  GdkWindow *gdk_window = gtk_widget_get_window(window);
  if (gdk_window == NULL)
    return;

#ifdef GDK_WINDOWING_X11
  if (GDK_IS_X11_WINDOW(gdk_window)) {
    GdkDisplay *display = gdk_window_get_display(gdk_window);
    Display *xdisplay = GDK_DISPLAY_XDISPLAY(display);
    XSetInputFocus(xdisplay, gdk_x11_window_get_xid(gdk_window),
                   RevertToParent, CurrentTime);
    XFlush(xdisplay);
    return;
  }
#endif
  gdk_window_focus(gdk_window, GDK_CURRENT_TIME);
}

static gboolean
reposition_popup_idle(gpointer data)
{
  GtkWidget *window = data;
  if (GTK_IS_WINDOW(window) && gtk_widget_get_visible(window)) {
    CalendarWindow *win = g_object_get_data(G_OBJECT(window),
                                            "calendar-window");
    if (win != NULL && win->window == window)
      fit_and_position_popup(win);
  }
  g_object_unref(window);
  return G_SOURCE_REMOVE;
}

static void
schedule_popup_reposition(CalendarWindow *win)
{
  if (win != NULL && win->window != NULL)
    g_idle_add(reposition_popup_idle, g_object_ref(win->window));
}

static GtkWidget *
create_icon_button(const char *icon_name, const char *fallback_icon,
                   const char *fallback_text)
{
  GtkWidget *button = gtk_button_new();
  GtkIconTheme *icon_theme = gtk_icon_theme_get_default();
  const char *chosen = NULL;

  if (icon_theme != NULL) {
    if (icon_name != NULL && gtk_icon_theme_has_icon(icon_theme, icon_name))
      chosen = icon_name;
    else if (fallback_icon != NULL
             && gtk_icon_theme_has_icon(icon_theme, fallback_icon))
      chosen = fallback_icon;
  }

  if (chosen != NULL) {
    GtkWidget *image = gtk_image_new_from_icon_name(chosen,
                                                    GTK_ICON_SIZE_BUTTON);
    gtk_widget_set_valign(image, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(image, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(button), image);
  } else {
    gtk_button_set_label(GTK_BUTTON(button),
                         fallback_text != NULL ? fallback_text : "•");
  }
  return button;
}

static void
on_popup_search_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;
  PersianCalendar *calendar = win->calendar;
  GtkWindow *parent = NULL;
  GtkWidget *toplevel = gtk_widget_get_toplevel(GTK_WIDGET(calendar));
  if (GTK_IS_WINDOW(toplevel))
    parent = GTK_WINDOW(toplevel);
  persian_calendar_destroy_window(calendar);
  run_search_dialog(calendar, parent);
}

static void
on_popup_events_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;
  PersianCalendar *calendar = win->calendar;
  GtkWindow *parent = NULL;
  GtkWidget *toplevel = gtk_widget_get_toplevel(GTK_WIDGET(calendar));
  if (GTK_IS_WINDOW(toplevel))
    parent = GTK_WINDOW(toplevel);
  persian_calendar_destroy_window(calendar);
  run_event_manager_dialog(calendar, parent);
}

static void
on_popup_settings_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  CalendarWindow *win = user_data;
  PersianCalendar *calendar = win->calendar;
  persian_calendar_destroy_window(calendar);
  run_config_dialog(calendar);
}

static GtkWidget *
create_day_cell(GtkWidget **main_lbl, GtkWidget **greg_lbl,
                GtkWidget **hijri_lbl)
{
  GtkWidget *btn = gtk_button_new();
  gtk_style_context_add_class(gtk_widget_get_style_context(btn), "day-btn");

  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);

  *main_lbl = gtk_label_new("");
  gtk_style_context_add_class(gtk_widget_get_style_context(*main_lbl),
                              "main-text");
  gtk_box_pack_start(GTK_BOX(box), *main_lbl, TRUE, TRUE, 0);

  GtkWidget *sub_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

  *hijri_lbl = gtk_label_new("");
  gtk_style_context_add_class(gtk_widget_get_style_context(*hijri_lbl),
                              "sub-text");
  gtk_box_pack_start(GTK_BOX(sub_box), *hijri_lbl, FALSE, FALSE, 0);

  GtkWidget *spacer = gtk_label_new("");
  gtk_box_pack_start(GTK_BOX(sub_box), spacer, TRUE, TRUE, 0);

  *greg_lbl = gtk_label_new("");
  gtk_style_context_add_class(gtk_widget_get_style_context(*greg_lbl),
                              "sub-text");
  gtk_box_pack_end(GTK_BOX(sub_box), *greg_lbl, FALSE, FALSE, 0);

  gtk_box_pack_end(GTK_BOX(box), sub_box, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(btn), box);
  return btn;
}

static GtkWidget *
create_calendar_window(PersianCalendar *calendar)
{
  pc_theme_apply(calendar->theme_mode);

  CalendarWindow *win = g_new0(CalendarWindow, 1);
  win->calendar = calendar;

  g_autoptr(GDateTime) now = g_date_time_new_now_local();
  if (now == NULL)
    now = g_date_time_new_utc(2024, 1, 1, 0, 0, 0);
  const int gy = g_date_time_get_year(now);
  const int gm = g_date_time_get_month(now);
  const int gd = g_date_time_get_day_of_month(now);
  const PcJalaliDate today = pc_gregorian_to_jalali(gy, gm, gd);

  win->today_year = today.year;
  win->today_month = today.month;
  win->today_day = today.day;

  win->view_year = today.year;
  win->view_month = today.month;
  win->sel_year = today.year;
  win->sel_month = today.month;
  win->sel_day = today.day;
  win->year_view = FALSE;

  if (calendar->state_valid
      && pc_jalali_days_in_month(calendar->last_view_year,
                                 calendar->last_view_month) > 0
      && pc_jalali_days_in_month(calendar->last_sel_year,
                                 calendar->last_sel_month) > 0
      && calendar->last_sel_day >= 1
      && calendar->last_sel_day <= pc_jalali_days_in_month(
           calendar->last_sel_year, calendar->last_sel_month)) {
    win->view_year = calendar->last_view_year;
    win->view_month = calendar->last_view_month;
    win->sel_year = calendar->last_sel_year;
    win->sel_month = calendar->last_sel_month;
    win->sel_day = calendar->last_sel_day;
    win->year_view = calendar->last_year_view;
  }

  /* Use an override-redirect popup window for the panel dropdown. A managed
   * toplevel window (especially a transient utility window) is placed and
   * periodically constrained by the window manager, which caused the popup
   * to appear at the left screen edge and only sometimes jump under the panel
   * widget. An override-redirect popup is positioned directly by this plugin
   * at map time and is never moved by the WM. */
  win->window = gtk_window_new(GTK_WINDOW_POPUP);
  gtk_window_set_title(GTK_WINDOW(win->window), PC_("تقویم جلالی"));
  gtk_window_set_default_size(GTK_WINDOW(win->window),
                              win->year_view ? WINDOW_YEAR_WIDTH
                                             : WINDOW_MONTH_WIDTH,
                              win->year_view ? WINDOW_YEAR_HEIGHT
                                             : WINDOW_MONTH_HEIGHT);
  gtk_window_set_resizable(GTK_WINDOW(win->window), TRUE);
  gtk_window_set_type_hint(GTK_WINDOW(win->window),
                           GDK_WINDOW_TYPE_HINT_POPUP_MENU);
  gtk_window_set_position(GTK_WINDOW(win->window), GTK_WIN_POS_NONE);

  gtk_style_context_add_class(gtk_widget_get_style_context(win->window),
                              "calendar-window");
  gtk_widget_set_direction(win->window, pc_ui_direction());

  g_object_set_data_full(G_OBJECT(win->window), "calendar-window", win,
                         g_free);

  GtkWidget *main_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_container_add(GTK_CONTAINER(win->window), main_hbox);

  GtkWidget *cal_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_pack_start(GTK_BOX(main_hbox), cal_vbox, TRUE, TRUE, 0);

  GtkWidget *header_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  add_style_class(header_vbox, "calendar-header");
  gtk_box_pack_start(GTK_BOX(cal_vbox), header_vbox, FALSE, FALSE, 0);

  GtkWidget *header_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(header_vbox), header_hbox, FALSE, FALSE, 0);
  gtk_widget_set_direction(header_hbox, GTK_TEXT_DIR_LTR);

  /* Left arrow advances (RTL calendar), right arrow goes back. */
  GtkWidget *left_btn = gtk_button_new_with_label("◀");
  add_style_class(left_btn, "nav-button");
  set_button_a11y(left_btn, PC_("ماه بعد"), PC_("ماه بعد"));
  gtk_box_pack_start(GTK_BOX(header_hbox), left_btn, FALSE, FALSE, 0);

  GtkWidget *title_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_pack_start(GTK_BOX(header_hbox), title_vbox, TRUE, TRUE, 0);

  win->title_button = gtk_button_new();
  gtk_button_set_relief(GTK_BUTTON(win->title_button), GTK_RELIEF_NONE);
  add_style_class(win->title_button, "title-button");
  win->title_label = gtk_label_new("");
  gtk_widget_set_halign(win->title_label, GTK_ALIGN_CENTER);
  add_style_class(win->title_label, "calendar-title");
  gtk_container_add(GTK_CONTAINER(win->title_button), win->title_label);
  g_signal_connect(win->title_button, "clicked",
                   G_CALLBACK(on_title_clicked), win);
  gtk_box_pack_start(GTK_BOX(title_vbox), win->title_button,
                     FALSE, FALSE, 0);

  win->hijri_greg_label = gtk_label_new("");
  gtk_widget_set_halign(win->hijri_greg_label, GTK_ALIGN_CENTER);
  add_style_class(win->hijri_greg_label, "calendar-subtitle");
  gtk_box_pack_start(GTK_BOX(title_vbox), win->hijri_greg_label,
                     FALSE, FALSE, 0);

  GtkWidget *right_btn = gtk_button_new_with_label("▶");
  add_style_class(right_btn, "nav-button");
  set_button_a11y(right_btn, PC_("ماه قبل"), PC_("ماه قبل"));
  gtk_box_pack_start(GTK_BOX(header_hbox), right_btn, FALSE, FALSE, 0);

  win->view_toggle = gtk_button_new_with_label(PC_("سال"));
  add_style_class(win->view_toggle, "view-toggle");
  set_button_a11y(win->view_toggle, PC_("نمایش سال کامل"),
                  PC_("نمایش سال کامل"));
  gtk_box_pack_start(GTK_BOX(header_hbox), win->view_toggle,
                     FALSE, FALSE, 0);

  GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
  add_style_class(toolbar, "calendar-toolbar");
  gtk_widget_set_direction(toolbar, GTK_TEXT_DIR_LTR);
  gtk_box_pack_start(GTK_BOX(header_vbox), toolbar, FALSE, FALSE, 0);

  win->today_button = create_icon_button("go-home-symbolic",
                                         "user-home-symbolic", "⌂");
  add_style_class(win->today_button, "icon-button");
  set_button_a11y(win->today_button, PC_("رفتن به امروز"),
                  PC_("رفتن به امروز"));
  gtk_box_pack_start(GTK_BOX(toolbar), win->today_button, FALSE, FALSE, 0);

  win->search_button = create_icon_button("edit-find-symbolic",
                                          "system-search-symbolic", "⌕");
  add_style_class(win->search_button, "icon-button");
  set_button_a11y(win->search_button, PC_("پرش به تاریخ"),
                  PC_("پرش به تاریخ"));
  gtk_box_pack_start(GTK_BOX(toolbar), win->search_button, FALSE, FALSE, 0);

  win->events_button = create_icon_button("view-list-symbolic",
                                          "x-office-calendar-symbolic", "☰");
  add_style_class(win->events_button, "icon-button");
  set_button_a11y(win->events_button, PC_("مدیریت رخدادهای شخصی"),
                  PC_("مدیریت رخدادهای شخصی"));
  gtk_box_pack_start(GTK_BOX(toolbar), win->events_button, FALSE, FALSE, 0);

  win->settings_button = create_icon_button("preferences-system-symbolic",
                                            "document-properties-symbolic",
                                            "⚙");
  add_style_class(win->settings_button, "icon-button");
  set_button_a11y(win->settings_button, PC_("تنظیمات تقویم جلالی"),
                  PC_("تنظیمات تقویم جلالی"));
  gtk_box_pack_start(GTK_BOX(toolbar), win->settings_button, FALSE, FALSE, 0);

  win->theme_button = gtk_button_new_with_label("◐");
  add_style_class(win->theme_button, "icon-button");
  gtk_box_pack_end(GTK_BOX(toolbar), win->theme_button, FALSE, FALSE, 0);

  GtkWidget *grid_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  add_style_class(grid_container, "calendar-grid-area");
  gtk_box_pack_start(GTK_BOX(cal_vbox), grid_container, TRUE, TRUE, 0);
  win->month_page = grid_container;

  win->grid = gtk_grid_new();
  gtk_grid_set_row_homogeneous(GTK_GRID(win->grid), TRUE);
  gtk_grid_set_column_homogeneous(GTK_GRID(win->grid), TRUE);
  gtk_box_pack_start(GTK_BOX(grid_container), win->grid, TRUE, TRUE, 0);
  gtk_widget_set_direction(win->grid, GTK_TEXT_DIR_LTR);

  for (int i = 0; i < 7; i++) {
    GtkWidget *lbl = gtk_label_new(PC_(pc_jalali_weekday_names[i]));
    GtkStyleContext *lbl_ctx = gtk_widget_get_style_context(lbl);
    gtk_style_context_add_class(lbl_ctx, "weekday-header");
    if (i == 6)
      gtk_style_context_add_class(lbl_ctx, "weekend");
    /* Saturday at the far right (column 6), Friday at the far left. */
    gtk_grid_attach(GTK_GRID(win->grid), lbl, 6 - i, 0, 1, 1);
  }

  for (int row = 0; row < 6; row++) {
    for (int col = 0; col < 7; col++) {
      const int idx = row * 7 + col;
      DayCell *cell = &win->cells[idx];
      cell->index = idx;
      cell->button = create_day_cell(&cell->main_lbl, &cell->greg_lbl,
                                     &cell->hijri_lbl);
      gtk_widget_set_direction(cell->button, GTK_TEXT_DIR_LTR);
      g_object_set_data(G_OBJECT(cell->button), "day-cell", cell);
      gtk_grid_attach(GTK_GRID(win->grid), cell->button, 6 - col,
                      row + 1, 1, 1);
      g_signal_connect(cell->button, "clicked",
                       G_CALLBACK(on_day_clicked), win);
      g_signal_connect(cell->button, "button-press-event",
                       G_CALLBACK(on_day_button_press), win);
    }
  }

  win->year_scroll = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(win->year_scroll),
                                 GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  add_style_class(win->year_scroll, "year-scroll");
  gtk_box_pack_start(GTK_BOX(cal_vbox), win->year_scroll, TRUE, TRUE, 0);

  GtkWidget *year_area = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  add_style_class(year_area, "year-grid-area");
  gtk_container_add(GTK_CONTAINER(win->year_scroll), year_area);

  win->year_legend = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  add_style_class(win->year_legend, "year-legend");
  gtk_widget_set_direction(win->year_legend, GTK_TEXT_DIR_LTR);
  gtk_widget_set_halign(win->year_legend, GTK_ALIGN_CENTER);
  gtk_box_pack_start(GTK_BOX(year_area), win->year_legend, FALSE, FALSE, 0);
  g_autofree gchar *legend_today = g_strdup_printf("● %s", PC_("امروز"));
  g_autofree gchar *legend_holiday = g_strdup_printf("● %s", PC_("تعطیل"));
  g_autofree gchar *legend_selected = g_strdup_printf("◆ %s", PC_("انتخاب"));
  GtkWidget *lt = gtk_label_new(legend_today);
  add_style_class(lt, "year-legend-item");
  add_style_class(lt, "today");
  GtkWidget *lh = gtk_label_new(legend_holiday);
  add_style_class(lh, "year-legend-item");
  add_style_class(lh, "holiday");
  GtkWidget *ls = gtk_label_new(legend_selected);
  add_style_class(ls, "year-legend-item");
  gtk_box_pack_start(GTK_BOX(win->year_legend), lt, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(win->year_legend), lh, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(win->year_legend), ls, FALSE, FALSE, 0);

  win->year_grid = gtk_grid_new();
  gtk_grid_set_row_homogeneous(GTK_GRID(win->year_grid), TRUE);
  gtk_grid_set_column_homogeneous(GTK_GRID(win->year_grid), TRUE);
  gtk_grid_set_row_spacing(GTK_GRID(win->year_grid), 6);
  gtk_grid_set_column_spacing(GTK_GRID(win->year_grid), 6);
  gtk_widget_set_direction(win->year_grid, GTK_TEXT_DIR_LTR);
  gtk_box_pack_start(GTK_BOX(year_area), win->year_grid, TRUE, TRUE, 0);

  GtkWidget *sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_size_request(sidebar, 200, -1);
  win->sidebar = sidebar;
  add_style_class(sidebar, "sidebar");
  gtk_box_pack_end(GTK_BOX(main_hbox), sidebar, FALSE, FALSE, 0);

  win->details_title = gtk_label_new("");
  gtk_widget_set_halign(win->details_title, GTK_ALIGN_CENTER);
  gtk_label_set_justify(GTK_LABEL(win->details_title), GTK_JUSTIFY_CENTER);
  add_style_class(win->details_title, "sidebar-title");
  gtk_box_pack_start(GTK_BOX(sidebar), win->details_title, FALSE, FALSE, 0);

  win->details_date = gtk_label_new("");
  gtk_widget_set_halign(win->details_date, GTK_ALIGN_CENTER);
  gtk_label_set_justify(GTK_LABEL(win->details_date), GTK_JUSTIFY_CENTER);
  add_style_class(win->details_date, "sidebar-subtitle");
  gtk_box_pack_start(GTK_BOX(sidebar), win->details_date, FALSE, FALSE, 0);

  GtkWidget *sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
  add_style_class(sep, "sidebar-sep");
  gtk_box_pack_start(GTK_BOX(sidebar), sep, FALSE, FALSE, 0);

  GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                 GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  add_style_class(scroll, "events-scroll");
  gtk_box_pack_start(GTK_BOX(sidebar), scroll, TRUE, TRUE, 0);

  win->events_list_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  add_style_class(win->events_list_box, "events-list");
  gtk_container_add(GTK_CONTAINER(scroll), win->events_list_box);

  GtkWidget *upcoming_sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
  add_style_class(upcoming_sep, "sidebar-sep");
  gtk_box_pack_start(GTK_BOX(sidebar), upcoming_sep, FALSE, FALSE, 0);

  GtkWidget *upcoming_title = gtk_label_new(PC_("تعطیلات پیش رو"));
  gtk_widget_set_halign(upcoming_title, GTK_ALIGN_FILL);
  gtk_label_set_xalign(GTK_LABEL(upcoming_title),
                       pc_ui_is_rtl() ? 1.0 : 0.0);
  add_style_class(upcoming_title, "upcoming-title");
  gtk_box_pack_start(GTK_BOX(sidebar), upcoming_title, FALSE, FALSE, 0);

  win->upcoming_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
  add_style_class(win->upcoming_box, "upcoming-list");
  gtk_box_pack_start(GTK_BOX(sidebar), win->upcoming_box, FALSE, FALSE, 0);

  g_signal_connect(left_btn, "clicked",
                   G_CALLBACK(on_next_month_clicked), win);
  g_signal_connect(right_btn, "clicked",
                   G_CALLBACK(on_prev_month_clicked), win);
  g_signal_connect(win->view_toggle, "clicked",
                   G_CALLBACK(on_view_toggle_clicked), win);
  g_signal_connect(win->today_button, "clicked",
                   G_CALLBACK(on_today_clicked), win);
  g_signal_connect(win->search_button, "clicked",
                   G_CALLBACK(on_popup_search_clicked), win);
  g_signal_connect(win->events_button, "clicked",
                   G_CALLBACK(on_popup_events_clicked), win);
  g_signal_connect(win->settings_button, "clicked",
                   G_CALLBACK(on_popup_settings_clicked), win);
  g_signal_connect(win->theme_button, "clicked",
                   G_CALLBACK(on_theme_button_clicked), win);
  calendar->window = win->window;
  g_signal_connect(win->window, "destroy",
                   G_CALLBACK(on_window_destroy), calendar);
  g_signal_connect(win->window, "focus-out-event",
                   G_CALLBACK(on_window_focus_out), calendar);
  g_signal_connect(win->window, "key-press-event",
                   G_CALLBACK(on_window_key_press), win);
  update_theme_button(win);
  update_view_toggle(win);

  if (win->year_view) {
    build_year_view(win);
    calendar_window_render_year(win);
  } else {
    calendar_window_render(win);
    calendar_window_update_details(win);
  }

  /* Show children while the popup is still hidden, apply the correct view
   * visibility, then realize, size and position the popup before mapping so
   * its very first frame appears directly below the panel widget. */
  GtkWidget *content = gtk_bin_get_child(GTK_BIN(win->window));
  if (content != NULL)
    gtk_widget_show_all(content);
  if (win->year_view) {
    gtk_widget_hide(win->month_page);
    gtk_widget_hide(win->sidebar);
    gtk_widget_show(win->year_scroll);
  } else {
    gtk_widget_hide(win->year_scroll);
    gtk_widget_show(win->month_page);
    if (win->sidebar != NULL)
      gtk_widget_show(win->sidebar);
  }
  gtk_widget_realize(win->window);
  fit_and_position_popup(win);
  gtk_widget_show(win->window);
  /* Override-redirect popup windows are not focused by the window manager,
   * so raise and focus this popup explicitly for Esc/T/Home and so that
   * clicking anywhere outside delivers focus-out and closes it. */
  GdkWindow *popup_gdk = gtk_widget_get_window(win->window);
  if (popup_gdk != NULL)
    gdk_window_raise(popup_gdk);
  focus_popup_window(win->window);

  /* Re-anchor once after GTK assigns the final allocation; the anchor is
   * always the panel widget, never the pointer. */
  schedule_popup_reposition(win);
  calendar_focus_selected(win);
  return win->window;
}

/* --- Panel label, tooltip and reminders ---------------------------------- */

static void
apply_label_font(PersianCalendar *calendar)
{
  if (calendar->label == NULL)
    return;

  GtkStyleContext *ctx = gtk_widget_get_style_context(calendar->label);
  GtkCssProvider *old = g_object_get_data(G_OBJECT(calendar->label),
                                          "font-provider");
  if (old != NULL) {
    gtk_style_context_remove_provider(ctx, GTK_STYLE_PROVIDER(old));
    g_object_set_data(G_OBJECT(calendar->label), "font-provider", NULL);
  }

  const char *font_name =
    (calendar->custom_font != NULL && calendar->custom_font[0] != '\0')
      ? calendar->custom_font
      : DEFAULT_FONT;

  g_autoptr(PangoFontDescription) desc =
    pango_font_description_from_string(font_name);
  if (desc == NULL)
    return;

  const gchar *family = pango_font_description_get_family(desc);
  if (family == NULL || family[0] == '\0')
    family = DEFAULT_FONT_FAMILY;

  gint size = pango_font_description_get_size(desc);
  gboolean size_is_absolute = pango_font_description_get_size_is_absolute(desc);
  if (size <= 0) {
    size = DEFAULT_FONT_SIZE;
    size_is_absolute = FALSE;
  }

  const PangoStyle style = pango_font_description_get_style(desc);
  const char *style_str = "normal";
  if (style == PANGO_STYLE_ITALIC)
    style_str = "italic";
  else if (style == PANGO_STYLE_OBLIQUE)
    style_str = "oblique";

  g_autofree gchar *quoted_family = css_quote_family(family);
  g_autofree gchar *css = g_strdup_printf(
    "label { font-family: %s; font-size: %d%s; font-weight: %d; font-style: %s; }",
    quoted_family, (int)(size / PANGO_SCALE),
    size_is_absolute ? "px" : "pt",
    (int)pango_font_description_get_weight(desc), style_str);

  g_autoptr(GtkCssProvider) provider = gtk_css_provider_new();
  css_provider_load(provider, css);
  gtk_style_context_add_provider(ctx, GTK_STYLE_PROVIDER(provider),
                                 GTK_STYLE_PROVIDER_PRIORITY_USER);
  g_object_set_data_full(G_OBJECT(calendar->label), "font-provider",
                         g_object_ref(provider), g_object_unref);
}

static void
apply_label_color(PersianCalendar *calendar, gboolean is_holiday)
{
  if (calendar->label == NULL)
    return;

  GtkStyleContext *ctx = gtk_widget_get_style_context(calendar->label);
  GtkCssProvider *old = g_object_get_data(G_OBJECT(calendar->label),
                                          "color-provider");
  if (old != NULL) {
    gtk_style_context_remove_provider(ctx, GTK_STYLE_PROVIDER(old));
    g_object_set_data(G_OBJECT(calendar->label), "color-provider", NULL);
  }

  const char *source = is_holiday ? calendar->holiday_color
                                  : calendar->normal_color;
  const char *fallback = is_holiday ? DEFAULT_HOLIDAY_COLOR
                                    : DEFAULT_NORMAL_COLOR;
  g_autofree gchar *color = normalize_color(source, fallback);
  g_autofree gchar *css = g_strdup_printf("label { color: %s; }", color);

  g_autoptr(GtkCssProvider) provider = gtk_css_provider_new();
  css_provider_load(provider, css);
  gtk_style_context_add_provider(ctx, GTK_STYLE_PROVIDER(provider),
                                 GTK_STYLE_PROVIDER_PRIORITY_USER);
  g_object_set_data_full(G_OBJECT(calendar->label), "color-provider",
                         g_object_ref(provider), g_object_unref);
}

static gboolean
find_next_holiday(PersianCalendar *calendar, int gy, int gm, int gd,
                  int *days_ahead, gchar **title)
{
  const long start = pc_gregorian_to_jdn(gy, gm, gd);
  for (int ahead = 0; ahead <= 370; ahead++) {
    int tgy = 0, tgm = 0, tgd = 0;
    pc_jdn_to_gregorian(start + ahead, &tgy, &tgm, &tgd);
    const PcJalaliDate jd = pc_gregorian_to_jalali(tgy, tgm, tgd);
    PcDayInfo info;
    if (!pc_day_info(jd.year, jd.month, jd.day, calendar->hijri_offset,
                     &info))
      continue;

    const gchar *found = NULL;
    PcResolvedEvent resolved[PC_MAX_EVENTS_PER_DAY];
    const size_t n = pc_events_for_jalali_date(
      jd.year, jd.month, jd.day, calendar->hijri_offset, resolved,
      PC_MAX_EVENTS_PER_DAY);
    for (size_t i = 0; i < n && found == NULL; i++) {
      if (resolved[i].event->holiday)
        found = resolved[i].event->title;
    }

    if (found == NULL && calendar->user_events != NULL) {
      const PcUserEvent *events[PC_MAX_EVENTS_PER_DAY];
      const size_t un = pc_user_events_for_day(
        calendar->user_events, &info, events, PC_MAX_EVENTS_PER_DAY);
      for (size_t i = 0; i < un && found == NULL; i++) {
        if (events[i]->holiday)
          found = events[i]->title;
      }
    }

    if (found == NULL && info.is_friday)
      found = "جمعه";

    if (found != NULL) {
      if (days_ahead != NULL)
        *days_ahead = ahead;
      if (title != NULL)
        *title = g_strdup(PC_(found));
      return TRUE;
    }
  }
  return FALSE;
}

typedef struct {
  gchar *summary;
  gchar *body;
} NotifyPayload;

static void
notify_payload_free(gpointer data)
{
  NotifyPayload *payload = data;
  if (payload == NULL)
    return;
  g_free(payload->summary);
  g_free(payload->body);
  g_free(payload);
}

static void
on_notify_bus_ready(GObject *source, GAsyncResult *result, gpointer user_data)
{
  (void)source;
  NotifyPayload *payload = user_data;
  g_autoptr(GError) error = NULL;
  GDBusConnection *connection = g_bus_get_finish(result, &error);
  if (connection == NULL) {
    g_debug("Persian Calendar: no session bus for notifications: %s",
            error != NULL ? error->message : "unknown error");
    notify_payload_free(payload);
    return;
  }

  GVariantBuilder hints_builder;
  g_variant_builder_init(&hints_builder, G_VARIANT_TYPE_VARDICT);
  GVariant *hints = g_variant_builder_end(&hints_builder);
  GVariant *params = g_variant_new(
    "(susss@asa{sv}i)", PC_("تقویم جلالی"), (guint32)0, "persian-calendar",
    payload->summary, payload->body, g_variant_new_strv(NULL, 0), hints,
    (gint32)-1);
  g_dbus_connection_call(connection,
                         "org.freedesktop.Notifications",
                         "/org/freedesktop/Notifications",
                         "org.freedesktop.Notifications",
                         "Notify", params, NULL,
                         G_DBUS_CALL_FLAGS_NONE, NOTIFICATION_TIMEOUT_MS,
                         NULL, NULL, NULL);
  g_object_unref(connection);
  notify_payload_free(payload);
}

static void
send_desktop_notification(const char *summary, const char *body)
{
  NotifyPayload *payload = g_new0(NotifyPayload, 1);
  payload->summary = g_strdup(summary);
  payload->body = g_strdup(body);
  g_bus_get(G_BUS_TYPE_SESSION, NULL, on_notify_bus_ready, payload);
}

static void
check_reminders(PersianCalendar *calendar, int gy, int gm, int gd)
{
  if (!calendar->reminders_enabled)
    return;
  if (calendar->reminded == NULL) {
    calendar->reminded = g_hash_table_new_full(g_str_hash, g_str_equal,
                                               g_free, NULL);
  }

  const int max_days = CLAMP(calendar->reminder_days, 0, REMINDER_DAYS_MAX);
  const long today_jdn = pc_gregorian_to_jdn(gy, gm, gd);

  for (int ahead = 0; ahead <= max_days; ahead++) {
    int tgy = 0, tgm = 0, tgd = 0;
    pc_jdn_to_gregorian(today_jdn + ahead, &tgy, &tgm, &tgd);
    const PcJalaliDate jd = pc_gregorian_to_jalali(tgy, tgm, tgd);
    PcDayInfo info;
    if (!pc_day_info(jd.year, jd.month, jd.day, calendar->hijri_offset,
                     &info))
      continue;

    GString *titles = g_string_new(NULL);
    PcResolvedEvent resolved[PC_MAX_EVENTS_PER_DAY];
    const size_t n = pc_events_for_jalali_date(
      jd.year, jd.month, jd.day, calendar->hijri_offset, resolved,
      PC_MAX_EVENTS_PER_DAY);
    for (size_t i = 0; i < n; i++) {
      if (!resolved[i].event->holiday)
        continue;
      if (titles->len > 0)
        g_string_append(titles, " • ");
      g_string_append(titles, PC_(resolved[i].event->title));
    }

    if (calendar->user_events != NULL) {
      const PcUserEvent *events[PC_MAX_EVENTS_PER_DAY];
      const size_t un = pc_user_events_for_day(
        calendar->user_events, &info, events, PC_MAX_EVENTS_PER_DAY);
      for (size_t i = 0; i < un; i++) {
        if (titles->len > 0)
          g_string_append(titles, " • ");
        g_string_append(titles, events[i]->title);
      }
    }

    if (titles->len == 0) {
      g_string_free(titles, TRUE);
      continue;
    }

    g_autofree gchar *key = g_strdup_printf("%04d-%02d-%02d",
                                            info.gy, info.gm, info.gd);
    if (g_hash_table_contains(calendar->reminded, key)) {
      g_string_free(titles, TRUE);
      continue;
    }
    g_hash_table_add(calendar->reminded, g_strdup(key));

    const PcHijriDate hd = pc_gregorian_to_hijri_offset(
      info.gy, info.gm, info.gd, calendar->hijri_offset);
    char date_text[256];
    pc_format_custom("%A %d %B %Y", date_text, sizeof(date_text),
                     &jd, &hd, info.gy, info.gm, info.gd);
    g_autofree gchar *body = g_strdup_printf("%s\n%s", date_text,
                                             titles->str);
    send_desktop_notification(ahead == 0 ? PC_("رخداد امروز")
                                         : PC_("رخداد پیش رو"),
                              body);
    g_string_free(titles, TRUE);
  }
}

static gboolean
persian_calendar_update_label(gpointer user_data)
{
  PersianCalendar *calendar = PERSIAN_CALENDAR(user_data);
  if (calendar->label == NULL)
    return G_SOURCE_CONTINUE;

  g_autoptr(GDateTime) now = g_date_time_new_now_local();
  if (now == NULL)
    return G_SOURCE_CONTINUE;

  const int gy = g_date_time_get_year(now);
  const int gm = g_date_time_get_month(now);
  const int gd = g_date_time_get_day_of_month(now);
  const PcJalaliDate jd = pc_gregorian_to_jalali(gy, gm, gd);
  const PcHijriDate hd = pc_gregorian_to_hijri_offset(
    gy, gm, gd, calendar->hijri_offset);

  char label_text[256];
  pc_format_panel_label(calendar->display_format, calendar->custom_format,
                        label_text, sizeof(label_text), &jd, &hd,
                        gy, gm, gd);
  gtk_widget_set_direction(calendar->label, pc_ui_direction());
  gtk_label_set_text(GTK_LABEL(calendar->label), label_text);

  PcDayInfo info;
  const gboolean have_info = pc_day_info(jd.year, jd.month, jd.day,
                                         calendar->hijri_offset, &info);
  const gboolean today_is_holiday =
    (have_info && info.is_holiday)
    || (have_info && day_has_custom_holiday(calendar, &info));
  apply_label_color(calendar, today_is_holiday);

  char tooltip_text[1024];
  pc_format_tooltip(tooltip_text, sizeof(tooltip_text), &jd, &hd,
                    gy, gm, gd);
  int days_ahead = 0;
  g_autofree gchar *next_title = NULL;
  if (find_next_holiday(calendar, gy, gm, gd, &days_ahead, &next_title)) {
    gchar *days_text = NULL;
    if (days_ahead == 0) {
      days_text = g_strdup(PC_("امروز"));
    } else {
      g_autofree gchar *digits = digits_str(days_ahead);
      days_text = g_strdup_printf("%s %s", digits,
                                  PC_("روز دیگر"));
    }
    g_autofree gchar *suffix = g_strdup_printf("%s: %s — %s",
                                               PC_("تعطیلی بعدی"), days_text,
                                               next_title);
    g_strlcat(tooltip_text, "\n", sizeof(tooltip_text));
    g_strlcat(tooltip_text, suffix, sizeof(tooltip_text));
    g_free(days_text);
  }
  gtk_widget_set_tooltip_text(GTK_WIDGET(calendar), tooltip_text);
  if (calendar->content_box != NULL)
    gtk_widget_set_tooltip_text(calendar->content_box, tooltip_text);
  if (calendar->label != NULL)
    gtk_widget_set_tooltip_text(calendar->label, tooltip_text);
  set_accessible_name(GTK_WIDGET(calendar), tooltip_text);

  check_reminders(calendar, gy, gm, gd);
  return G_SOURCE_CONTINUE;
}

static void
persian_calendar_update_icon_layout(PersianCalendar *calendar)
{
  if (calendar->content_box == NULL || calendar->label == NULL)
    return;

  const GtkOrientation orientation =
    xfce_panel_plugin_get_orientation(XFCE_PANEL_PLUGIN(calendar));
  const int panel_size = xfce_panel_plugin_get_size(XFCE_PANEL_PLUGIN(calendar));
  gtk_orientable_set_orientation(GTK_ORIENTABLE(calendar->content_box),
                                 orientation);
  gtk_box_set_spacing(GTK_BOX(calendar->content_box),
                      calendar->show_icon ? 4 : 0);
  gtk_label_set_angle(GTK_LABEL(calendar->label),
                      orientation == GTK_ORIENTATION_VERTICAL ? 270.0 : 0.0);
  const int margin = panel_size > 0 && panel_size < 30 ? 3 : 6;
  gtk_widget_set_margin_start(calendar->label, margin);
  gtk_widget_set_margin_end(calendar->label, margin);

  if (calendar->icon != NULL) {
    int pixel_size = panel_size > 0 ? panel_size - 8 : 20;
    pixel_size = CLAMP(pixel_size, 16, 32);
    gtk_image_set_pixel_size(GTK_IMAGE(calendar->icon), pixel_size);
    gtk_widget_set_visible(calendar->icon, calendar->show_icon);
  }
}

static void
persian_calendar_refresh_open_window(PersianCalendar *calendar)
{
  if (calendar->window == NULL)
    return;
  CalendarWindow *win = g_object_get_data(G_OBJECT(calendar->window),
                                          "calendar-window");
  if (win == NULL)
    return;
  win->month_cache_valid = FALSE;
  win->year_cache_valid = FALSE;
  if (win->year_view) {
    calendar_window_render_year(win);
  } else {
    calendar_window_render(win);
    calendar_window_update_details(win);
  }
  update_theme_button(win);
}

/* --- xfconf settings ----------------------------------------------------- */

static int
gvalue_as_int(const GValue *value)
{
  if (G_VALUE_HOLDS_INT(value))
    return g_value_get_int(value);
  if (G_VALUE_HOLDS_INT64(value))
    return (int)g_value_get_int64(value);
  if (G_VALUE_HOLDS_UINT(value))
    return (int)g_value_get_uint(value);
  return 0;
}

static void
clear_reminders(PersianCalendar *calendar)
{
  if (calendar->reminded != NULL)
    g_hash_table_remove_all(calendar->reminded);
}

static void
persian_calendar_events_changed(PersianCalendar *calendar)
{
  persian_calendar_bump_events(calendar);
  clear_reminders(calendar);
  persian_calendar_update_label(calendar);
  persian_calendar_refresh_open_window(calendar);
}

static void
on_gtk_theme_changed(GObject *object, GParamSpec *pspec, gpointer user_data)
{
  (void)object;
  (void)pspec;
  PersianCalendar *calendar = PERSIAN_CALENDAR(user_data);
  pc_theme_apply(calendar->theme_mode);
  if (calendar->window != NULL) {
    CalendarWindow *win = g_object_get_data(G_OBJECT(calendar->window),
                                            "calendar-window");
    update_theme_button(win);
  }
}

static void
on_xfconf_property_changed(XfconfChannel *channel, gchar *property,
                           GValue *value, gpointer user_data)
{
  PersianCalendar *calendar = PERSIAN_CALENDAR(user_data);
  (void)channel;

  if (g_str_has_suffix(property, PROP_DISPLAY_FORMAT)) {
    if (G_VALUE_HOLDS_INT(value) || G_VALUE_HOLDS_INT64(value)) {
      const int fmt = gvalue_as_int(value);
      if (fmt >= 0 && fmt < PC_FORMAT_COUNT) {
        calendar->display_format = fmt;
        persian_calendar_update_label(calendar);
      }
    }
  } else if (g_str_has_suffix(property, PROP_CUSTOM_FORMAT)) {
    if (G_VALUE_HOLDS_STRING(value)) {
      set_optional_string(&calendar->custom_format,
                          g_value_get_string(value), DEFAULT_CUSTOM_FORMAT);
      persian_calendar_update_label(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_CUSTOM_FONT)) {
    if (G_VALUE_HOLDS_STRING(value)) {
      set_optional_string(&calendar->custom_font,
                          g_value_get_string(value), NULL);
      apply_label_font(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_HOLIDAY_COLOR)) {
    if (G_VALUE_HOLDS_STRING(value)) {
      set_optional_string(&calendar->holiday_color,
                          g_value_get_string(value), DEFAULT_HOLIDAY_COLOR);
      persian_calendar_update_label(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_NORMAL_COLOR)) {
    if (G_VALUE_HOLDS_STRING(value)) {
      set_optional_string(&calendar->normal_color,
                          g_value_get_string(value), DEFAULT_NORMAL_COLOR);
      persian_calendar_update_label(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_HIJRI_OFFSET)) {
    if (G_VALUE_HOLDS_INT(value) || G_VALUE_HOLDS_INT64(value)) {
      calendar->hijri_offset = CLAMP(gvalue_as_int(value),
                                     -HIJRI_OFFSET_LIMIT,
                                     HIJRI_OFFSET_LIMIT);
      persian_calendar_bump_events(calendar);
      clear_reminders(calendar);
      persian_calendar_update_label(calendar);
      persian_calendar_refresh_open_window(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_THEME)) {
    if (G_VALUE_HOLDS_STRING(value)) {
      const PcThemeMode mode =
        pc_theme_mode_from_string(g_value_get_string(value));
      persian_calendar_set_theme_mode(calendar, mode, FALSE);
    }
  } else if (g_str_has_suffix(property, PROP_LANGUAGE)) {
    if (G_VALUE_HOLDS_STRING(value)) {
      set_optional_string(&calendar->language,
                          g_value_get_string(value), DEFAULT_LANGUAGE);
      persian_calendar_reload_language(calendar);
      persian_calendar_destroy_window(calendar);
      persian_calendar_update_label(calendar);
      persian_calendar_update_icon_layout(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_REMINDERS_ENABLED)) {
    if (G_VALUE_HOLDS_BOOLEAN(value)) {
      calendar->reminders_enabled = g_value_get_boolean(value);
      clear_reminders(calendar);
      persian_calendar_update_label(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_REMINDER_DAYS)) {
    if (G_VALUE_HOLDS_INT(value) || G_VALUE_HOLDS_INT64(value)) {
      calendar->reminder_days = CLAMP(gvalue_as_int(value), 0,
                                      REMINDER_DAYS_MAX);
      clear_reminders(calendar);
      persian_calendar_update_label(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_SHOW_ICON)) {
    if (G_VALUE_HOLDS_BOOLEAN(value)) {
      calendar->show_icon = g_value_get_boolean(value);
      persian_calendar_update_icon_layout(calendar);
    }
  } else if (g_str_has_suffix(property, PROP_SHOW_THEME_BUTTON)) {
    if (G_VALUE_HOLDS_BOOLEAN(value)) {
      calendar->show_theme_button = g_value_get_boolean(value);
      if (calendar->window != NULL) {
        CalendarWindow *win = g_object_get_data(G_OBJECT(calendar->window),
                                                "calendar-window");
        update_theme_button(win);
      }
    }
  }
}

/* --- Configuration dialog ------------------------------------------------ */

typedef struct {
  GtkWidget *combo;
  GtkWidget *entry;
  GtkWidget *preview;
} ConfigPreview;

static void
update_config_preview(ConfigPreview *pv)
{
  g_autoptr(GDateTime) now = g_date_time_new_now_local();
  if (now == NULL || pv->preview == NULL)
    return;

  const int gy = g_date_time_get_year(now);
  const int gm = g_date_time_get_month(now);
  const int gd = g_date_time_get_day_of_month(now);
  const PcJalaliDate jd = pc_gregorian_to_jalali(gy, gm, gd);
  const PcHijriDate hd = pc_gregorian_to_hijri(gy, gm, gd);

  int fmt = gtk_combo_box_get_active(GTK_COMBO_BOX(pv->combo));
  if (fmt < 0 || fmt >= PC_FORMAT_COUNT)
    fmt = PC_FORMAT_DAY_MONTH;
  const char *custom = gtk_entry_get_text(GTK_ENTRY(pv->entry));

  char buf[256];
  pc_format_panel_label(fmt, custom, buf, sizeof(buf), &jd, &hd, gy, gm, gd);
  gtk_label_set_text(GTK_LABEL(pv->preview), buf);
}

static void
on_config_format_changed(GtkWidget *widget, gpointer user_data)
{
  (void)widget;
  update_config_preview(user_data);
}

static void
on_format_combo_changed(GtkComboBox *combo, gpointer user_data)
{
  GtkWidget *entry = GTK_WIDGET(user_data);
  const int active = gtk_combo_box_get_active(combo);

  if (active == PC_FORMAT_CUSTOM) {
    gtk_widget_set_sensitive(entry, TRUE);
  } else {
    gtk_widget_set_sensitive(entry, FALSE);
    if (active >= 0 && active < PC_FORMAT_CUSTOM)
      gtk_entry_set_text(GTK_ENTRY(entry), pc_preset_formats[active]);
  }
}

static GtkWidget *
config_heading(GtkWidget *vbox, const char *text)
{
  g_autofree gchar *escaped = g_markup_escape_text(text, -1);
  g_autofree gchar *markup = g_strdup_printf(
    "<span size=\"large\"><b>%s</b></span>", escaped);
  GtkWidget *label = gtk_label_new(NULL);
  gtk_label_set_markup(GTK_LABEL(label), markup);
  gtk_widget_set_halign(label, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(label), pc_ui_is_rtl() ? 1.0 : 0.0);
  add_style_class(label, "config-heading");
  gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 2);
  return label;
}

static GtkWidget *
config_row(GtkWidget *vbox, const char *label_text)
{
  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  GtkWidget *label = gtk_label_new(label_text);
  gtk_widget_set_halign(label, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(row), label, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(vbox), row, FALSE, FALSE, 0);
  return row;
}

static void
on_config_manage_events(GtkButton *button, gpointer user_data)
{
  (void)button;
  PersianCalendar *calendar = user_data;
  GtkWidget *dialog = g_object_get_data(G_OBJECT(button), "config-dialog");
  run_event_manager_dialog(calendar,
                           dialog != NULL ? GTK_WINDOW(dialog) : NULL);
}

static void
on_configure_response(GtkDialog *dialog, gint response, gpointer user_data)
{
  PersianCalendar *calendar = PERSIAN_CALENDAR(user_data);

  if (response == GTK_RESPONSE_OK) {
    GtkWidget *combo = g_object_get_data(G_OBJECT(dialog), "format-combo");
    if (combo != NULL) {
      const int fmt = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
      if (fmt >= 0 && fmt < PC_FORMAT_COUNT) {
        calendar->display_format = fmt;
        if (calendar->channel != NULL)
          xfconf_channel_set_int(calendar->channel, PROP_DISPLAY_FORMAT, fmt);
      }
    }

    GtkWidget *entry = g_object_get_data(G_OBJECT(dialog), "format-entry");
    if (entry != NULL) {
      const gchar *fmt_str = gtk_entry_get_text(GTK_ENTRY(entry));
      set_optional_string(&calendar->custom_format, fmt_str,
                          DEFAULT_CUSTOM_FORMAT);
      if (calendar->channel != NULL)
        xfconf_channel_set_string(calendar->channel, PROP_CUSTOM_FORMAT,
                                  fmt_str != NULL ? fmt_str : "");
    }

    GtkWidget *font_btn = g_object_get_data(G_OBJECT(dialog), "font-btn");
    if (font_btn != NULL) {
      g_autofree gchar *font_name =
        gtk_font_chooser_get_font(GTK_FONT_CHOOSER(font_btn));
      set_optional_string(&calendar->custom_font, font_name, NULL);
      if (calendar->channel != NULL)
        xfconf_channel_set_string(calendar->channel, PROP_CUSTOM_FONT,
                                  font_name != NULL ? font_name : "");
      apply_label_font(calendar);
    }

    GtkWidget *normal_btn = g_object_get_data(G_OBJECT(dialog), "normal-btn");
    if (normal_btn != NULL) {
      GdkRGBA rgba;
      gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(normal_btn), &rgba);
      g_autofree gchar *color_str = g_strdup_printf(
        "#%02x%02x%02x",
        CLAMP((int)(rgba.red * 255.0 + 0.5), 0, 255),
        CLAMP((int)(rgba.green * 255.0 + 0.5), 0, 255),
        CLAMP((int)(rgba.blue * 255.0 + 0.5), 0, 255));
      set_optional_string(&calendar->normal_color, color_str,
                          DEFAULT_NORMAL_COLOR);
      if (calendar->channel != NULL)
        xfconf_channel_set_string(calendar->channel, PROP_NORMAL_COLOR,
                                  color_str);
    }

    GtkWidget *color_btn = g_object_get_data(G_OBJECT(dialog), "color-btn");
    if (color_btn != NULL) {
      GdkRGBA rgba;
      gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(color_btn), &rgba);
      g_autofree gchar *color_str = g_strdup_printf(
        "#%02x%02x%02x",
        CLAMP((int)(rgba.red * 255.0 + 0.5), 0, 255),
        CLAMP((int)(rgba.green * 255.0 + 0.5), 0, 255),
        CLAMP((int)(rgba.blue * 255.0 + 0.5), 0, 255));
      set_optional_string(&calendar->holiday_color, color_str,
                          DEFAULT_HOLIDAY_COLOR);
      if (calendar->channel != NULL)
        xfconf_channel_set_string(calendar->channel, PROP_HOLIDAY_COLOR,
                                  color_str);
    }

    GtkWidget *offset_spin = g_object_get_data(G_OBJECT(dialog),
                                               "offset-spin");
    if (offset_spin != NULL) {
      calendar->hijri_offset = CLAMP(
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(offset_spin)),
        -HIJRI_OFFSET_LIMIT, HIJRI_OFFSET_LIMIT);
      if (calendar->channel != NULL)
        xfconf_channel_set_int(calendar->channel, PROP_HIJRI_OFFSET,
                               calendar->hijri_offset);
    }

    GtkWidget *theme_combo = g_object_get_data(G_OBJECT(dialog),
                                               "theme-combo");
    if (theme_combo != NULL) {
      static const PcThemeMode modes[] = {
        PC_THEME_AUTO, PC_THEME_LIGHT, PC_THEME_DARK,
      };
      const int active = gtk_combo_box_get_active(
        GTK_COMBO_BOX(theme_combo));
      if (active >= 0 && active < 3)
        calendar->theme_mode = modes[active];
      if (calendar->channel != NULL)
        xfconf_channel_set_string(calendar->channel, PROP_THEME,
                                  pc_theme_mode_to_string(calendar->theme_mode));
    }

    GtkWidget *lang_combo = g_object_get_data(G_OBJECT(dialog),
                                              "lang-combo");
    if (lang_combo != NULL) {
      static const char *const langs[] = { "auto", "fa", "en" };
      const int active = gtk_combo_box_get_active(GTK_COMBO_BOX(lang_combo));
      const char *lang = (active >= 0 && active < 3) ? langs[active]
                                                     : DEFAULT_LANGUAGE;
      set_optional_string(&calendar->language, lang, DEFAULT_LANGUAGE);
      if (calendar->channel != NULL)
        xfconf_channel_set_string(calendar->channel, PROP_LANGUAGE,
                                  calendar->language);
      persian_calendar_reload_language(calendar);
      persian_calendar_destroy_window(calendar);
    }

    GtkWidget *icon_check = g_object_get_data(G_OBJECT(dialog), "icon-check");
    if (icon_check != NULL) {
      calendar->show_icon = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(icon_check));
      if (calendar->channel != NULL)
        xfconf_channel_set_bool(calendar->channel, PROP_SHOW_ICON,
                                   calendar->show_icon);
    }

    GtkWidget *theme_btn_check = g_object_get_data(G_OBJECT(dialog),
                                                   "theme-btn-check");
    if (theme_btn_check != NULL) {
      calendar->show_theme_button = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(theme_btn_check));
      if (calendar->channel != NULL)
        xfconf_channel_set_bool(calendar->channel, PROP_SHOW_THEME_BUTTON,
                                   calendar->show_theme_button);
    }

    GtkWidget *reminder_check = g_object_get_data(G_OBJECT(dialog),
                                                  "reminder-check");
    if (reminder_check != NULL) {
      calendar->reminders_enabled = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(reminder_check));
      if (calendar->channel != NULL)
        xfconf_channel_set_bool(calendar->channel, PROP_REMINDERS_ENABLED,
                                   calendar->reminders_enabled);
    }

    GtkWidget *days_spin = g_object_get_data(G_OBJECT(dialog),
                                             "reminder-days-spin");
    if (days_spin != NULL) {
      calendar->reminder_days = CLAMP(
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(days_spin)), 0,
        REMINDER_DAYS_MAX);
      if (calendar->channel != NULL)
        xfconf_channel_set_int(calendar->channel, PROP_REMINDER_DAYS,
                               calendar->reminder_days);
    }

    persian_calendar_bump_events(calendar);
    clear_reminders(calendar);
    pc_theme_apply(calendar->theme_mode);
    apply_label_font(calendar);
    persian_calendar_update_icon_layout(calendar);
    persian_calendar_update_label(calendar);
    persian_calendar_refresh_open_window(calendar);
  }

  gtk_widget_destroy(GTK_WIDGET(dialog));
}

static void
run_config_dialog(PersianCalendar *plugin)
{
  PersianCalendar *calendar = PERSIAN_CALENDAR(plugin);
  pc_theme_apply(calendar->theme_mode);

  GtkWidget *dialog = gtk_dialog_new_with_buttons(
    PC_("تنظیمات تقویم جلالی"),
    GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(plugin))),
    GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    PC_("انصراف"), GTK_RESPONSE_CANCEL,
    PC_("تایید"), GTK_RESPONSE_OK,
    NULL);
  gtk_window_set_default_size(GTK_WINDOW(dialog),
                              WINDOW_CONFIG_WIDTH, WINDOW_CONFIG_HEIGHT);
  gtk_widget_set_direction(dialog, pc_ui_direction());
  add_style_class(dialog, "config-dialog");

  GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
  gtk_container_set_border_width(GTK_CONTAINER(content), 12);

  GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                 GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_box_pack_start(GTK_BOX(content), scroll, TRUE, TRUE, 0);

  GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_container_set_border_width(GTK_CONTAINER(vbox), 4);
  gtk_container_add(GTK_CONTAINER(scroll), vbox);

  config_heading(vbox, PC_("نحوه نمایش تاریخ در پنل:"));

  GtkWidget *combo = gtk_combo_box_text_new();
  static const char *const format_labels[PC_FORMAT_COUNT] = {
    "روز و ماه (۱۲ تیر)",
    "روز، ماه و سال (۱۲ تیر ۱۴۰۴)",
    "روز هفته و تاریخ (شنبه ۱۲ تیر)",
    "روز هفته، تاریخ و سال (شنبه ۹ تیر ۱۴۰۵)",
    "شمسی و قمری (۱۲ تیر | ۵ محرم)",
    "فقط روز (۱۲)",
    "فقط ماه (تیر)",
    "کامل شمسی و میلادی (۱۲ تیر ۱۴۰۴ | 1 Jul 2024)",
    "روز و ماه عددی (۱۱-۰۴)",
    "قالب سفارشی (Custom)...",
  };
  for (int i = 0; i < PC_FORMAT_COUNT; i++)
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo),
                                   PC_(format_labels[i]));
  gtk_combo_box_set_active(GTK_COMBO_BOX(combo), calendar->display_format);
  gtk_widget_set_halign(combo, GTK_ALIGN_FILL);
  gtk_box_pack_start(GTK_BOX(vbox), combo, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "format-combo", combo);

  GtkWidget *entry_label = gtk_label_new(PC_("فرمت سفارشی:"));
  gtk_widget_set_halign(entry_label, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(entry_label),
                       pc_ui_is_rtl() ? 1.0 : 0.0);
  gtk_box_pack_start(GTK_BOX(vbox), entry_label, FALSE, FALSE, 0);

  GtkWidget *entry = gtk_entry_new();
  gtk_widget_set_direction(entry, GTK_TEXT_DIR_LTR);
  gtk_entry_set_text(GTK_ENTRY(entry),
                     calendar->custom_format != NULL
                       ? calendar->custom_format : DEFAULT_CUSTOM_FORMAT);
  gtk_box_pack_start(GTK_BOX(vbox), entry, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "format-entry", entry);

  GtkWidget *help_body = gtk_label_new(
    "%A: weekday  |  %d: Jalali day  |  %m: month  |  %B: Jalali month\n"
    "%Y: Jalali year  |  %y: 2-digit year  |  %hd: Hijri day\n"
    "%hm: Hijri month  |  %hB: Hijri month name  |  %hY: Hijri year\n"
    "%gd: Gregorian day  |  %gm: Gregorian month  |  %gB: Gregorian month name  |  %gY: Gregorian year");
  gtk_label_set_line_wrap(GTK_LABEL(help_body), TRUE);
  gtk_widget_set_halign(help_body, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(help_body),
                       pc_ui_is_rtl() ? 1.0 : 0.0);
  add_style_class(help_body, "form-hint");
  gtk_box_pack_start(GTK_BOX(vbox), help_body, FALSE, FALSE, 0);

  GtkWidget *preview_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  add_style_class(preview_card, "preview-card");
  gtk_box_pack_start(GTK_BOX(vbox), preview_card, FALSE, FALSE, 0);
  GtkWidget *preview_caption = gtk_label_new(PC_("پیش‌نمایش:"));
  gtk_widget_set_halign(preview_caption, GTK_ALIGN_START);
  add_style_class(preview_caption, "sidebar-subtitle");
  gtk_box_pack_start(GTK_BOX(preview_card), preview_caption, FALSE, FALSE, 0);
  GtkWidget *preview = gtk_label_new("");
  gtk_widget_set_halign(preview, GTK_ALIGN_CENTER);
  add_style_class(preview, "preview-label");
  gtk_box_pack_start(GTK_BOX(preview_card), preview, FALSE, FALSE, 0);

  ConfigPreview *pv = g_new0(ConfigPreview, 1);
  pv->combo = combo;
  pv->entry = entry;
  pv->preview = preview;
  g_object_set_data_full(G_OBJECT(dialog), "config-preview", pv, g_free);
  g_signal_connect(combo, "changed",
                   G_CALLBACK(on_format_combo_changed), entry);
  g_signal_connect(combo, "changed",
                   G_CALLBACK(on_config_format_changed), pv);
  g_signal_connect(entry, "changed",
                   G_CALLBACK(on_config_format_changed), pv);
  on_format_combo_changed(GTK_COMBO_BOX(combo), entry);
  update_config_preview(pv);

  config_heading(vbox, PC_("فونت و رنگ متن پنل:"));
  GtkWidget *font_btn = gtk_font_button_new();
  gtk_font_button_set_show_style(GTK_FONT_BUTTON(font_btn), FALSE);
  gtk_font_button_set_show_size(GTK_FONT_BUTTON(font_btn), TRUE);
  gtk_font_chooser_set_font(GTK_FONT_CHOOSER(font_btn),
                            (calendar->custom_font != NULL
                             && calendar->custom_font[0] != '\0')
                              ? calendar->custom_font : DEFAULT_FONT);
  gtk_box_pack_start(GTK_BOX(vbox), font_btn, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "font-btn", font_btn);

  GtkWidget *normal_row = config_row(vbox, PC_("رنگ روزهای عادی:"));
  GtkWidget *normal_btn = gtk_color_button_new();
  GdkRGBA rgba_normal;
  const char *curr_normal = (calendar->normal_color != NULL
                             && calendar->normal_color[0] != '\0')
                            ? calendar->normal_color : DEFAULT_NORMAL_COLOR;
  if (gdk_rgba_parse(&rgba_normal, curr_normal))
    gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(normal_btn), &rgba_normal);
  gtk_box_pack_end(GTK_BOX(normal_row), normal_btn, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "normal-btn", normal_btn);

  GtkWidget *holiday_row = config_row(vbox, PC_("رنگ روزهای تعطیل:"));
  GtkWidget *color_btn = gtk_color_button_new();
  GdkRGBA rgba_holiday;
  const char *curr_holiday = (calendar->holiday_color != NULL
                              && calendar->holiday_color[0] != '\0')
                             ? calendar->holiday_color : DEFAULT_HOLIDAY_COLOR;
  if (gdk_rgba_parse(&rgba_holiday, curr_holiday))
    gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(color_btn), &rgba_holiday);
  gtk_box_pack_end(GTK_BOX(holiday_row), color_btn, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "color-btn", color_btn);

  config_heading(vbox, PC_("تقویم، پوسته و زبان:"));

  GtkWidget *offset_row = config_row(vbox, PC_("تعدیل تاریخ قمری (روز):"));
  GtkWidget *offset_spin = gtk_spin_button_new_with_range(
    -HIJRI_OFFSET_LIMIT, HIJRI_OFFSET_LIMIT, 1);
  gtk_spin_button_set_value(GTK_SPIN_BUTTON(offset_spin),
                            calendar->hijri_offset);
  gtk_box_pack_end(GTK_BOX(offset_row), offset_spin, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "offset-spin", offset_spin);

  GtkWidget *theme_row = config_row(vbox, PC_("پوسته:")); 
  GtkWidget *theme_combo = gtk_combo_box_text_new();
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(theme_combo),
                                 PC_("خودکار"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(theme_combo),
                                 PC_("روشن"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(theme_combo),
                                 PC_("تیره"));
  int theme_active = 0;
  if (calendar->theme_mode == PC_THEME_LIGHT)
    theme_active = 1;
  else if (calendar->theme_mode == PC_THEME_DARK)
    theme_active = 2;
  gtk_combo_box_set_active(GTK_COMBO_BOX(theme_combo), theme_active);
  gtk_box_pack_end(GTK_BOX(theme_row), theme_combo, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "theme-combo", theme_combo);

  GtkWidget *lang_row = config_row(vbox, PC_("زبان رابط کاربری:"));
  GtkWidget *lang_combo = gtk_combo_box_text_new();
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo),
                                 PC_("خودکار"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo),
                                 "فارسی");
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo),
                                 "English");
  int lang_active = 0;
  if (calendar->language != NULL
      && g_ascii_strcasecmp(calendar->language, "fa") == 0)
    lang_active = 1;
  else if (calendar->language != NULL
           && g_ascii_strcasecmp(calendar->language, "en") == 0)
    lang_active = 2;
  gtk_combo_box_set_active(GTK_COMBO_BOX(lang_combo), lang_active);
  gtk_box_pack_end(GTK_BOX(lang_row), lang_combo, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "lang-combo", lang_combo);

  GtkWidget *icon_check = gtk_check_button_new_with_label(
    PC_("نمایش آیکون تقویم کنار متن"));
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(icon_check),
                               calendar->show_icon);
  gtk_box_pack_start(GTK_BOX(vbox), icon_check, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "icon-check", icon_check);

  GtkWidget *theme_btn_check = gtk_check_button_new_with_label(
    PC_("نمایش دکمه تغییر پوسته در سربرگ"));
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(theme_btn_check),
                               calendar->show_theme_button);
  gtk_box_pack_start(GTK_BOX(vbox), theme_btn_check, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "theme-btn-check", theme_btn_check);

  config_heading(vbox, PC_("یادآوری رخدادها:"));
  GtkWidget *reminder_check = gtk_check_button_new_with_label(
    PC_("فعال کردن اعلان یادآوری رخدادها"));
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(reminder_check),
                               calendar->reminders_enabled);
  gtk_box_pack_start(GTK_BOX(vbox), reminder_check, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "reminder-check", reminder_check);

  GtkWidget *days_row = config_row(vbox, PC_("اعلان چند روز قبل از رخداد:"));
  GtkWidget *days_spin = gtk_spin_button_new_with_range(0,
                                                        REMINDER_DAYS_MAX, 1);
  gtk_spin_button_set_value(GTK_SPIN_BUTTON(days_spin),
                            calendar->reminder_days);
  gtk_box_pack_end(GTK_BOX(days_row), days_spin, FALSE, FALSE, 0);
  g_object_set_data(G_OBJECT(dialog), "reminder-days-spin", days_spin);

  config_heading(vbox, PC_("رخدادهای شخصی:"));
  GtkWidget *events_btn = gtk_button_new_with_label(
    PC_("مدیریت رخدادهای شخصی..."));
  g_object_set_data(G_OBJECT(events_btn), "config-dialog", dialog);
  g_signal_connect(events_btn, "clicked",
                   G_CALLBACK(on_config_manage_events), calendar);
  gtk_box_pack_start(GTK_BOX(vbox), events_btn, FALSE, FALSE, 0);

  g_signal_connect(dialog, "response",
                   G_CALLBACK(on_configure_response), calendar);
  gtk_widget_show_all(dialog);
}

/* --- User event editor and manager --------------------------------------- */

static gchar *
format_event_date(const PcUserEvent *event)
{
  g_autofree gchar *year = event->year == 0 ? g_strdup(PC_("هر سال"))
                                            : digits_str(event->year);
  g_autofree gchar *month = digits_str(event->month);
  g_autofree gchar *day = digits_str(event->day);
  g_autofree gchar *base = g_strdup_printf(
    "%s %s/%s/%s", PC_(pc_user_event_calendar_label(event->calendar)),
    year, month, day);
  if (event->holiday) {
    g_autofree gchar *with_holiday = g_strdup_printf(
      "%s — %s", base, PC_("تعطیل"));
    return g_strdup(with_holiday);
  }
  return g_strdup(base);
}

static gchar *
localized_digit_string(const char *ascii)
{
  if (ascii == NULL)
    return g_strdup("");
  if (!pc_i18n_use_persian_digits())
    return g_strdup(ascii);

  GString *out = g_string_new(NULL);
  for (const char *p = ascii; *p != '\0'; p++) {
    if (*p >= '0' && *p <= '9')
      g_string_append_unichar(out, (gunichar)(0x06F0 + (*p - '0')));
    else
      g_string_append_c(out, *p);
  }
  return g_string_free(out, FALSE);
}

static gchar *
format_event_date_entry(int year, int month, int day, gboolean recurring)
{
  g_autofree gchar *ascii = NULL;
  if (recurring)
    ascii = g_strdup_printf("%02d/%02d", month, day);
  else
    ascii = g_strdup_printf("%04d/%02d/%02d", year, month, day);
  return localized_digit_string(ascii);
}

static const char *
event_calendar_month_name(PcUserEventCalendar calendar, int month)
{
  if (month < 1 || month > 12)
    return "";
  switch (calendar) {
    case PC_USER_EVENT_HIJRI:
      return PC_(pc_hijri_month_names[month - 1]);
    case PC_USER_EVENT_GREGORIAN:
      return pc_gregorian_month_names_full[month - 1];
    case PC_USER_EVENT_JALALI:
    default:
      return PC_(pc_jalali_month_names[month - 1]);
  }
}

static int
event_calendar_days_in_month(PcUserEventCalendar calendar, int year, int month,
                             gboolean recurring)
{
  if (month < 1 || month > 12)
    return 0;
  if (recurring) {
    const int max_day = pc_user_event_max_day(calendar, 0, month);
    return max_day > 0 ? max_day : 30;
  }
  if (calendar == PC_USER_EVENT_HIJRI) {
    int days = pc_hijri_days_in_month(year, month);
    if (days < 1 || days > 30)
      days = 30;
    return days;
  }
  return pc_user_event_max_day(calendar, year, month);
}

static void
event_calendar_today(PersianCalendar *plugin, PcUserEventCalendar calendar,
                     int *year, int *month, int *day)
{
  g_autoptr(GDateTime) now = g_date_time_new_now_local();
  if (now == NULL)
    now = g_date_time_new_utc(2024, 1, 1, 0, 0, 0);
  const int gy = g_date_time_get_year(now);
  const int gm = g_date_time_get_month(now);
  const int gd = g_date_time_get_day_of_month(now);

  switch (calendar) {
    case PC_USER_EVENT_GREGORIAN:
      *year = gy;
      *month = gm;
      *day = gd;
      break;
    case PC_USER_EVENT_HIJRI: {
      const PcHijriDate h = pc_gregorian_to_hijri_offset(
        gy, gm, gd, plugin != NULL ? plugin->hijri_offset : 0);
      *year = h.year;
      *month = h.month;
      *day = h.day;
      break;
    }
    case PC_USER_EVENT_JALALI:
    default: {
      const PcJalaliDate j = pc_gregorian_to_jalali(gy, gm, gd);
      *year = j.year;
      *month = j.month;
      *day = j.day;
      break;
    }
  }
}

static void
event_calendar_to_gregorian(PersianCalendar *plugin,
                            PcUserEventCalendar calendar,
                            int year, int month, int day,
                            int *gy, int *gm, int *gd)
{
  switch (calendar) {
    case PC_USER_EVENT_GREGORIAN:
      *gy = year;
      *gm = month;
      *gd = day;
      break;
    case PC_USER_EVENT_HIJRI: {
      long jdn = pc_hijri_to_jdn(year, month, day);
      if (jdn >= 0)
        jdn -= plugin != NULL ? plugin->hijri_offset : 0;
      else
        jdn = pc_gregorian_to_jdn(2024, 1, 1);
      pc_jdn_to_gregorian(jdn, gy, gm, gd);
      break;
    }
    case PC_USER_EVENT_JALALI:
    default:
      pc_jalali_to_gregorian(year, month, day, gy, gm, gd);
      break;
  }
}

static void
event_calendar_from_gregorian(PersianCalendar *plugin,
                              PcUserEventCalendar calendar,
                              int gy, int gm, int gd,
                              int *year, int *month, int *day)
{
  switch (calendar) {
    case PC_USER_EVENT_GREGORIAN:
      *year = gy;
      *month = gm;
      *day = gd;
      break;
    case PC_USER_EVENT_HIJRI: {
      const PcHijriDate h = pc_gregorian_to_hijri_offset(
        gy, gm, gd, plugin != NULL ? plugin->hijri_offset : 0);
      *year = h.year;
      *month = h.month;
      *day = h.day;
      break;
    }
    case PC_USER_EVENT_JALALI:
    default: {
      const PcJalaliDate j = pc_gregorian_to_jalali(gy, gm, gd);
      *year = j.year;
      *month = j.month;
      *day = j.day;
      break;
    }
  }
}

static int
event_calendar_first_weekday(PersianCalendar *plugin,
                             PcUserEventCalendar calendar,
                             int year, int month)
{
  long jdn;
  switch (calendar) {
    case PC_USER_EVENT_HIJRI:
      jdn = pc_hijri_to_jdn(year, month, 1);
      if (jdn >= 0)
        jdn -= plugin != NULL ? plugin->hijri_offset : 0;
      else
        jdn = pc_gregorian_to_jdn(2024, 1, 1);
      break;
    case PC_USER_EVENT_GREGORIAN:
      jdn = pc_gregorian_to_jdn(year, month, 1);
      break;
    case PC_USER_EVENT_JALALI:
    default: {
      int gy = 0, gm = 0, gd = 0;
      pc_jalali_to_gregorian(year, month, 1, &gy, &gm, &gd);
      jdn = pc_gregorian_to_jdn(gy, gm, gd);
      break;
    }
  }
  int weekday = (int)((jdn + 2) % 7);
  if (weekday < 0)
    weekday += 7;
  return weekday;
}

static gchar *
format_event_picker_date(PcUserEventCalendar calendar,
                         int year, int month, int day)
{
  g_autofree gchar *y = digits_str(year);
  g_autofree gchar *d = digits_str(day);
  return g_strdup_printf("%s %s %s", d,
                         event_calendar_month_name(calendar, month), y);
}

typedef struct {
  PersianCalendar *calendar;
  GtkWidget *dialog;
  GtkWidget *title_label;
  GtkWidget *day_buttons[42];
  PcUserEventCalendar cal;
  gboolean recurring;
  int view_year;
  int view_month;
  int sel_year;
  int sel_month;
  int sel_day;
  int out_year;
  int out_month;
  int out_day;
} EventDatePicker;

static void
picker_refresh(EventDatePicker *picker)
{
  const int days = event_calendar_days_in_month(
    picker->cal, picker->view_year, picker->view_month, picker->recurring);
  if (picker->sel_day > days)
    picker->sel_day = days;

  g_autofree gchar *year_text = digits_str(picker->view_year);
  g_autofree gchar *title = g_strdup_printf(
    "%s %s", event_calendar_month_name(picker->cal, picker->view_month),
    year_text);
  if (picker->title_label != NULL)
    gtk_label_set_text(GTK_LABEL(picker->title_label), title);

  int ty = 0, tm = 0, td = 0;
  event_calendar_today(picker->calendar, picker->cal, &ty, &tm, &td);
  const int first = event_calendar_first_weekday(
    picker->calendar, picker->cal, picker->view_year, picker->view_month);

  for (int i = 0; i < 42; i++) {
    GtkWidget *button = picker->day_buttons[i];
    gtk_button_set_label(GTK_BUTTON(button), "");
    gtk_widget_set_sensitive(button, FALSE);
    g_object_set_data(G_OBJECT(button), "picker-day", NULL);
    remove_style_class(button, "selected");
    remove_style_class(button, "today");
    set_accessible_name(button, "");
    gtk_widget_set_tooltip_text(button, NULL);
  }

  for (int day = 1; day <= days; day++) {
    const int index = first + day - 1;
    if (index < 0 || index >= 42)
      continue;
    GtkWidget *button = picker->day_buttons[index];
    g_autofree gchar *label = digits_str(day);
    gtk_button_set_label(GTK_BUTTON(button), label);
    gtk_widget_set_sensitive(button, TRUE);
    g_object_set_data(G_OBJECT(button), "picker-day",
                      GINT_TO_POINTER(day));

    if (picker->view_year == picker->sel_year
        && picker->view_month == picker->sel_month
        && day == picker->sel_day)
      add_style_class(button, "selected");
    if (picker->view_year == ty && picker->view_month == tm && day == td)
      add_style_class(button, "today");

    g_autofree gchar *a11y = format_event_picker_date(
      picker->cal, picker->view_year, picker->view_month, day);
    set_accessible_name(button, a11y);
    gtk_widget_set_tooltip_text(button, a11y);
  }
}

static void
picker_shift_month(EventDatePicker *picker, int delta)
{
  int year = picker->view_year;
  int month = picker->view_month + delta;
  while (month < 1) {
    month += 12;
    year--;
  }
  while (month > 12) {
    month -= 12;
    year++;
  }
  if (year < 1 || year > 9999)
    return;
  picker->view_year = year;
  picker->view_month = month;
  picker_refresh(picker);
}

static void
on_picker_next_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  picker_shift_month(user_data, 1);
}

static void
on_picker_prev_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  picker_shift_month(user_data, -1);
}

static void
on_picker_day_clicked(GtkButton *button, gpointer user_data)
{
  EventDatePicker *picker = user_data;
  const int day = GPOINTER_TO_INT(
    g_object_get_data(G_OBJECT(button), "picker-day"));
  if (day < 1)
    return;
  picker->out_year = picker->view_year;
  picker->out_month = picker->view_month;
  picker->out_day = day;
  gtk_dialog_response(GTK_DIALOG(picker->dialog), GTK_RESPONSE_OK);
}

static gboolean
run_event_date_picker(PersianCalendar *calendar, GtkWindow *parent,
                      PcUserEventCalendar cal, gboolean recurring,
                      int init_year, int init_month, int init_day,
                      int *out_year, int *out_month, int *out_day)
{
  pc_theme_apply(calendar->theme_mode);

  GtkWidget *dialog = gtk_dialog_new_with_buttons(
    PC_("انتخاب تاریخ"), parent,
    GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    PC_("امروز"), GTK_RESPONSE_APPLY,
    PC_("انصراف"), GTK_RESPONSE_CANCEL, NULL);
  gtk_window_set_default_size(GTK_WINDOW(dialog), 350, 370);
  gtk_widget_set_direction(dialog, pc_ui_direction());
  add_style_class(dialog, "config-dialog");
  gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_CANCEL);

  GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
  gtk_container_set_border_width(GTK_CONTAINER(content), 12);
  GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_box_pack_start(GTK_BOX(content), vbox, TRUE, TRUE, 0);

  EventDatePicker picker = {0};
  picker.calendar = calendar;
  picker.dialog = dialog;
  picker.cal = cal;
  picker.recurring = recurring;
  picker.out_year = 0;
  picker.out_month = 0;
  picker.out_day = 0;

  int y = init_year;
  int m = init_month;
  int d = init_day;
  const int initial_days = event_calendar_days_in_month(cal, y, m, recurring);
  if (y < 1 || y > 9999 || m < 1 || m > 12 || d < 1
      || d > initial_days) {
    event_calendar_today(calendar, cal, &y, &m, &d);
  }
  picker.view_year = y;
  picker.sel_year = y;
  picker.view_month = m;
  picker.sel_month = m;
  picker.sel_day = d;

  GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_set_direction(header, GTK_TEXT_DIR_LTR);
  GtkWidget *next_btn = gtk_button_new_with_label("◀");
  set_button_a11y(next_btn, PC_("ماه بعد"), PC_("ماه بعد"));
  gtk_widget_set_size_request(next_btn, 38, -1);
  GtkWidget *title_label = gtk_label_new("");
  add_style_class(title_label, "calendar-title");
  gtk_box_pack_start(GTK_BOX(header), next_btn, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(header), title_label, TRUE, TRUE, 0);
  GtkWidget *prev_btn = gtk_button_new_with_label("▶");
  set_button_a11y(prev_btn, PC_("ماه قبل"), PC_("ماه قبل"));
  gtk_widget_set_size_request(prev_btn, 38, -1);
  gtk_box_pack_start(GTK_BOX(header), prev_btn, FALSE, FALSE, 0);
  picker.title_label = title_label;
  gtk_box_pack_start(GTK_BOX(vbox), header, FALSE, FALSE, 0);

  GtkWidget *grid = gtk_grid_new();
  gtk_grid_set_row_homogeneous(GTK_GRID(grid), TRUE);
  gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
  gtk_grid_set_row_spacing(GTK_GRID(grid), 3);
  gtk_grid_set_column_spacing(GTK_GRID(grid), 3);
  gtk_widget_set_direction(grid, GTK_TEXT_DIR_LTR);
  for (int i = 0; i < 7; i++) {
    GtkWidget *label = gtk_label_new(PC_(pc_jalali_weekday_names[i]));
    add_style_class(label, "weekday-header");
    if (i == 6)
      add_style_class(label, "weekend");
    gtk_grid_attach(GTK_GRID(grid), label, 6 - i, 0, 1, 1);
  }
  for (int row = 0; row < 6; row++) {
    for (int col = 0; col < 7; col++) {
      GtkWidget *button = gtk_button_new();
      add_style_class(button, "date-picker-day");
      gtk_widget_set_can_focus(button, TRUE);
      g_signal_connect(button, "clicked",
                       G_CALLBACK(on_picker_day_clicked), &picker);
      picker.day_buttons[row * 7 + col] = button;
      gtk_grid_attach(GTK_GRID(grid), button, 6 - col, row + 1, 1, 1);
    }
  }
  gtk_box_pack_start(GTK_BOX(vbox), grid, TRUE, TRUE, 0);

  GtkWidget *hint = gtk_label_new(
    PC_("روز مورد نظر را انتخاب کنید."));
  add_style_class(hint, "form-hint");
  gtk_widget_set_halign(hint, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(hint), pc_ui_is_rtl() ? 1.0 : 0.0);
  gtk_box_pack_start(GTK_BOX(vbox), hint, FALSE, FALSE, 0);

  g_signal_connect(next_btn, "clicked",
                   G_CALLBACK(on_picker_next_clicked), &picker);
  g_signal_connect(prev_btn, "clicked",
                   G_CALLBACK(on_picker_prev_clicked), &picker);

  picker_refresh(&picker);
  gtk_widget_show_all(dialog);
  const gint response = gtk_dialog_run(GTK_DIALOG(dialog));
  gboolean accepted = FALSE;
  if (response == GTK_RESPONSE_OK && picker.out_day > 0) {
    accepted = TRUE;
  } else if (response == GTK_RESPONSE_APPLY) {
    event_calendar_today(calendar, cal, &picker.out_year,
                         &picker.out_month, &picker.out_day);
    accepted = picker.out_day > 0;
  }
  gtk_widget_destroy(dialog);
  if (!accepted)
    return FALSE;
  if (out_year != NULL)
    *out_year = picker.out_year;
  if (out_month != NULL)
    *out_month = picker.out_month;
  if (out_day != NULL)
    *out_day = picker.out_day;
  return TRUE;
}

typedef struct {
  PersianCalendar *calendar;
  GtkWidget *cal_combo;
  GtkWidget *date_entry;
  GtkWidget *pick_button;
  GtkWidget *recurring_check;
  GtkWidget *hint_label;
  GtkWidget *error_label;
  PcUserEventCalendar event_calendar;
  int year;
  int month;
  int day;
  gboolean syncing;
} EventEditorDate;

static PcUserEventCalendar
editor_calendar(EventEditorDate *date)
{
  const int active = gtk_combo_box_get_active(GTK_COMBO_BOX(date->cal_combo));
  if (active == 1)
    return PC_USER_EVENT_HIJRI;
  if (active == 2)
    return PC_USER_EVENT_GREGORIAN;
  return PC_USER_EVENT_JALALI;
}

static gboolean
editor_is_recurring(EventEditorDate *date)
{
  return date->recurring_check != NULL
         && gtk_toggle_button_get_active(
              GTK_TOGGLE_BUTTON(date->recurring_check));
}

static void
editor_sync_date_entry(EventEditorDate *date)
{
  if (date->date_entry == NULL)
    return;
  date->syncing = TRUE;
  g_autofree gchar *text = format_event_date_entry(
    date->year, date->month, date->day, editor_is_recurring(date));
  gtk_entry_set_text(GTK_ENTRY(date->date_entry), text);
  date->syncing = FALSE;
}

static void
editor_update_hint(EventEditorDate *date)
{
  if (date->hint_label == NULL)
    return;
  const gboolean recurring = editor_is_recurring(date);
  gtk_label_set_text(
    GTK_LABEL(date->hint_label),
    recurring
      ? PC_("برای رخداد سالانه فقط ماه و روز را وارد کنید؛ نمونه: ۰۷/۱۵")
      : PC_("قالب تاریخ: سال/ماه/روز — نمونه: ۱۴۰۴/۰۷/۱۵"));
  if (date->date_entry != NULL)
    gtk_entry_set_placeholder_text(GTK_ENTRY(date->date_entry),
                                   recurring ? "MM/DD" : "YYYY/MM/DD");
}

static void
editor_clear_error(EventEditorDate *date)
{
  if (date->error_label != NULL)
    gtk_label_set_text(GTK_LABEL(date->error_label), "");
}

static void
on_editor_date_changed(GtkEditable *editable, gpointer user_data)
{
  EventEditorDate *date = user_data;
  if (date->syncing)
    return;
  const char *text = gtk_entry_get_text(GTK_ENTRY(editable));
  int year = date->year;
  int month = date->month;
  int day = date->day;
  if (pc_user_event_parse_date(text, date->event_calendar,
                             editor_is_recurring(date),
                             &year, &month, &day)) {
    date->year = year;
    date->month = month;
    date->day = day;
    editor_clear_error(date);
  }
}

static gboolean
on_editor_date_focus_out(GtkWidget *widget, GdkEventFocus *event,
                         gpointer user_data)
{
  (void)event;
  EventEditorDate *date = user_data;
  const char *text = gtk_entry_get_text(GTK_ENTRY(widget));
  int year = date->year;
  int month = date->month;
  int day = date->day;
  if (pc_user_event_parse_date(text, date->event_calendar,
                             editor_is_recurring(date),
                             &year, &month, &day)) {
    date->year = year;
    date->month = month;
    date->day = day;
    editor_clear_error(date);
  } else if (text[0] != '\0' && date->error_label != NULL) {
    gtk_label_set_text(
      GTK_LABEL(date->error_label),
      PC_("تاریخ وارد شده معتبر نیست. نمونه: ۱۴۰۴/۰۷/۱۵"));
  }
  return FALSE;
}

static void
on_editor_calendar_changed(GtkComboBox *combo, gpointer user_data)
{
  (void)combo;
  EventEditorDate *date = user_data;
  if (date->syncing)
    return;
  const PcUserEventCalendar new_calendar = editor_calendar(date);
  if (new_calendar == date->event_calendar)
    return;

  int gy = 0, gm = 0, gd = 0;
  event_calendar_to_gregorian(date->calendar, date->event_calendar,
                              date->year, date->month, date->day,
                              &gy, &gm, &gd);
  int ny = 0, nm = 0, nd = 0;
  event_calendar_from_gregorian(date->calendar, new_calendar,
                                gy, gm, gd, &ny, &nm, &nd);
  date->event_calendar = new_calendar;
  if (ny > 0 && nm >= 1 && nm <= 12 && nd >= 1) {
    date->year = ny;
    date->month = nm;
    date->day = nd;
  }
  editor_clear_error(date);
  editor_sync_date_entry(date);
  editor_update_hint(date);
}

static void
on_editor_recurring_toggled(GtkToggleButton *toggle, gpointer user_data)
{
  (void)toggle;
  EventEditorDate *date = user_data;
  if (date->syncing)
    return;
  if (date->year < 1) {
    int ty = 0, tm = 0, td = 0;
    event_calendar_today(date->calendar, date->event_calendar,
                         &ty, &tm, &td);
    date->year = ty > 0 ? ty : 1;
  }
  editor_clear_error(date);
  editor_update_hint(date);
  editor_sync_date_entry(date);
}

static void
on_editor_pick_clicked(GtkButton *button, gpointer user_data)
{
  EventEditorDate *date = user_data;
  const gboolean recurring = editor_is_recurring(date);
  int year = date->year;
  int month = date->month;
  int day = date->day;
  const char *text = gtk_entry_get_text(GTK_ENTRY(date->date_entry));
  int parsed_year = year;
  int parsed_month = month;
  int parsed_day = day;
  if (pc_user_event_parse_date(text, date->event_calendar, recurring,
                             &parsed_year, &parsed_month, &parsed_day)) {
    year = parsed_year;
    month = parsed_month;
    day = parsed_day;
  }
  GtkWidget *toplevel = gtk_widget_get_toplevel(GTK_WIDGET(button));
  GtkWindow *parent = GTK_IS_WINDOW(toplevel) ? GTK_WINDOW(toplevel) : NULL;
  int out_year = 0, out_month = 0, out_day = 0;
  if (!run_event_date_picker(date->calendar, parent,
                             date->event_calendar, recurring,
                             year, month, day,
                             &out_year, &out_month, &out_day))
    return;
  if (!recurring)
    date->year = out_year;
  else if (date->year < 1)
    date->year = out_year > 0 ? out_year : 1;
  date->month = out_month;
  date->day = out_day;
  editor_clear_error(date);
  editor_sync_date_entry(date);
}

static gboolean
run_event_editor(PersianCalendar *calendar, GtkWindow *parent,
                 PcUserEvent *existing)
{
  GtkWidget *dialog = gtk_dialog_new_with_buttons(
    existing != NULL ? PC_("ویرایش رخداد") : PC_("افزودن رخداد"),
    parent, GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    PC_("انصراف"), GTK_RESPONSE_CANCEL,
    PC_("تایید"), GTK_RESPONSE_OK, NULL);
  gtk_window_set_default_size(GTK_WINDOW(dialog), 430, 420);
  gtk_widget_set_direction(dialog, pc_ui_direction());
  add_style_class(dialog, "config-dialog");
  gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);

  GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
  gtk_container_set_border_width(GTK_CONTAINER(content), 14);
  GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_box_pack_start(GTK_BOX(content), vbox, TRUE, TRUE, 0);

  GtkWidget *cal_row = config_row(vbox, PC_("نوع تقویم:"));
  GtkWidget *cal_combo = gtk_combo_box_text_new();
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(cal_combo),
                                 PC_("شمسی"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(cal_combo),
                                 PC_("قمری"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(cal_combo),
                                 PC_("میلادی"));
  const int cal_index = existing != NULL ? (int)existing->calendar : 0;
  gtk_combo_box_set_active(GTK_COMBO_BOX(cal_combo), cal_index);
  gtk_box_pack_end(GTK_BOX(cal_row), cal_combo, FALSE, FALSE, 0);

  GtkWidget *date_row = config_row(vbox, PC_("تاریخ:"));
  GtkWidget *pick_button = gtk_button_new_with_label(PC_("انتخاب از تقویم"));
  gtk_box_pack_end(GTK_BOX(date_row), pick_button, FALSE, FALSE, 0);
  GtkWidget *date_entry = gtk_entry_new();
  gtk_widget_set_direction(date_entry, GTK_TEXT_DIR_LTR);
  gtk_entry_set_width_chars(GTK_ENTRY(date_entry), 12);
  gtk_entry_set_max_length(GTK_ENTRY(date_entry), 16);
  gtk_entry_set_activates_default(GTK_ENTRY(date_entry), TRUE);
  gtk_box_pack_end(GTK_BOX(date_row), date_entry, FALSE, FALSE, 0);

  GtkWidget *recurring_check = gtk_check_button_new_with_label(
    PC_("تکرار سالانه (هر سال)"));
  gtk_box_pack_start(GTK_BOX(vbox), recurring_check, FALSE, FALSE, 0);

  GtkWidget *hint = gtk_label_new("");
  gtk_label_set_line_wrap(GTK_LABEL(hint), TRUE);
  gtk_widget_set_halign(hint, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(hint), pc_ui_is_rtl() ? 1.0 : 0.0);
  add_style_class(hint, "form-hint");
  gtk_box_pack_start(GTK_BOX(vbox), hint, FALSE, FALSE, 0);

  GtkWidget *title_label = gtk_label_new(PC_("عنوان:"));
  gtk_widget_set_halign(title_label, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(title_label),
                       pc_ui_is_rtl() ? 1.0 : 0.0);
  gtk_box_pack_start(GTK_BOX(vbox), title_label, FALSE, FALSE, 0);
  GtkWidget *title_entry = gtk_entry_new();
  if (existing != NULL && existing->title != NULL)
    gtk_entry_set_text(GTK_ENTRY(title_entry), existing->title);
  gtk_box_pack_start(GTK_BOX(vbox), title_entry, FALSE, FALSE, 0);

  GtkWidget *note_label = gtk_label_new(PC_("یادداشت:"));
  gtk_widget_set_halign(note_label, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(note_label),
                       pc_ui_is_rtl() ? 1.0 : 0.0);
  gtk_box_pack_start(GTK_BOX(vbox), note_label, FALSE, FALSE, 0);
  GtkWidget *note_entry = gtk_entry_new();
  if (existing != NULL && existing->note != NULL)
    gtk_entry_set_text(GTK_ENTRY(note_entry), existing->note);
  gtk_box_pack_start(GTK_BOX(vbox), note_entry, FALSE, FALSE, 0);

  GtkWidget *holiday_check = gtk_check_button_new_with_label(
    PC_("این روز تعطیل است"));
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(holiday_check),
                               existing != NULL && existing->holiday);
  gtk_box_pack_start(GTK_BOX(vbox), holiday_check, FALSE, FALSE, 0);

  GtkWidget *error_label = gtk_label_new("");
  gtk_label_set_line_wrap(GTK_LABEL(error_label), TRUE);
  gtk_widget_set_halign(error_label, GTK_ALIGN_START);
  add_style_class(error_label, "form-error");
  gtk_box_pack_start(GTK_BOX(vbox), error_label, FALSE, FALSE, 0);

  EventEditorDate editor = {0};
  editor.calendar = calendar;
  editor.cal_combo = cal_combo;
  editor.date_entry = date_entry;
  editor.pick_button = pick_button;
  editor.recurring_check = recurring_check;
  editor.hint_label = hint;
  editor.error_label = error_label;
  editor.event_calendar = (cal_index == 1)
                            ? PC_USER_EVENT_HIJRI
                            : (cal_index == 2
                                 ? PC_USER_EVENT_GREGORIAN
                                 : PC_USER_EVENT_JALALI);
  const gboolean recurring = existing != NULL && existing->year == 0;
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(recurring_check),
                               recurring);
  if (existing != NULL) {
    editor.year = existing->year;
    editor.month = existing->month;
    editor.day = existing->day;
  } else {
    event_calendar_today(calendar, editor.event_calendar,
                         &editor.year, &editor.month, &editor.day);
  }
  if (editor.year < 1) {
    int ty = 0, tm = 0, td = 0;
    event_calendar_today(calendar, editor.event_calendar, &ty, &tm, &td);
    editor.year = ty > 0 ? ty : 1;
  }
  if (editor.month < 1 || editor.month > 12)
    editor.month = 1;
  const int initial_max = event_calendar_days_in_month(
    editor.event_calendar, editor.year, editor.month, recurring);
  if (editor.day < 1)
    editor.day = 1;
  if (editor.day > initial_max)
    editor.day = initial_max > 0 ? initial_max : 1;

  g_signal_connect(cal_combo, "changed",
                   G_CALLBACK(on_editor_calendar_changed), &editor);
  g_signal_connect(date_entry, "changed",
                   G_CALLBACK(on_editor_date_changed), &editor);
  g_signal_connect(date_entry, "focus-out-event",
                   G_CALLBACK(on_editor_date_focus_out), &editor);
  g_signal_connect(recurring_check, "toggled",
                   G_CALLBACK(on_editor_recurring_toggled), &editor);
  g_signal_connect(pick_button, "clicked",
                   G_CALLBACK(on_editor_pick_clicked), &editor);

  editor_update_hint(&editor);
  editor_sync_date_entry(&editor);
  gtk_widget_show_all(dialog);

  gboolean accepted = FALSE;
  gboolean done = FALSE;
  while (!done) {
    const gint response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response != GTK_RESPONSE_OK) {
      done = TRUE;
      continue;
    }

    const PcUserEventCalendar cal = editor_calendar(&editor);
    editor.event_calendar = cal;
    const gboolean recurring_now = editor_is_recurring(&editor);
    int year = editor.year;
    int month = editor.month;
    int day = editor.day;
    const char *date_text = gtk_entry_get_text(GTK_ENTRY(date_entry));
    const char *title = gtk_entry_get_text(GTK_ENTRY(title_entry));
    const char *note = gtk_entry_get_text(GTK_ENTRY(note_entry));
    const gboolean holiday = gtk_toggle_button_get_active(
      GTK_TOGGLE_BUTTON(holiday_check));

    if (title == NULL || title[0] == '\0'
        || !pc_user_event_parse_date(date_text, cal, recurring_now,
                                   &year, &month, &day)
        || !pc_user_event_is_valid(cal, recurring_now ? 0 : year,
                                   month, day)) {
      gtk_label_set_text(GTK_LABEL(error_label),
                         PC_("عنوان و تاریخ وارد شده معتبر نیست."));
      continue;
    }

    editor.year = year;
    editor.month = month;
    editor.day = day;
    const int stored_year = recurring_now ? 0 : year;

    if (existing != NULL) {
      if (!pc_user_event_set(existing, cal, stored_year, month, day,
                             title, note, holiday)) {
        gtk_label_set_text(GTK_LABEL(error_label),
                           PC_("عنوان و تاریخ وارد شده معتبر نیست."));
        continue;
      }
      accepted = TRUE;
    } else {
      PcUserEvent *created = pc_user_events_add(
        calendar->user_events, cal, stored_year, month, day,
        title, note, holiday);
      if (created == NULL) {
        gtk_label_set_text(GTK_LABEL(error_label),
                           PC_("عنوان و تاریخ وارد شده معتبر نیست."));
        continue;
      }
      accepted = TRUE;
    }
    done = TRUE;
  }

  gtk_widget_destroy(dialog);
  return accepted;
}

typedef struct {
  PersianCalendar *calendar;
  GtkWidget *dialog;
  GtkListStore *store;
  GtkWidget *tree;
} EventManager;

static void
event_manager_rebuild_list(GtkListStore *store, PersianCalendar *calendar)
{
  gtk_list_store_clear(store);
  if (calendar->user_events == NULL)
    return;
  for (guint i = 0; i < calendar->user_events->len; i++) {
    const PcUserEvent *event = g_ptr_array_index(calendar->user_events, i);
    g_autofree gchar *date = format_event_date(event);
    GtkTreeIter iter;
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter,
                       0, date,
                       1, event->title,
                       2, (int)i,
                       -1);
  }
}

static gboolean
event_manager_get_selected(GtkWidget *tree, guint *index)
{
  GtkTreeSelection *selection = gtk_tree_view_get_selection(
    GTK_TREE_VIEW(tree));
  GtkTreeModel *model = NULL;
  GtkTreeIter iter;
  if (!gtk_tree_selection_get_selected(selection, &model, &iter))
    return FALSE;
  int value = -1;
  gtk_tree_model_get(model, &iter, 2, &value, -1);
  if (value < 0)
    return FALSE;
  if (index != NULL)
    *index = (guint)value;
  return TRUE;
}

static void
show_save_error_dialog(GtkWindow *parent, const GError *error)
{
  GtkWidget *msg = gtk_message_dialog_new(
    parent, GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    GTK_MESSAGE_ERROR, GTK_BUTTONS_OK, "%s", PC_("ذخیره رخدادها ناموفق بود."));
  if (error != NULL && error->message != NULL)
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(msg),
                                             "%s", error->message);
  gtk_dialog_run(GTK_DIALOG(msg));
  gtk_widget_destroy(msg);
}

static void
event_manager_reload(EventManager *manager)
{
  event_manager_rebuild_list(manager->store, manager->calendar);
  GtkTreeSelection *selection = gtk_tree_view_get_selection(
    GTK_TREE_VIEW(manager->tree));
  gtk_tree_selection_unselect_all(selection);
}

static void
on_event_add_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  EventManager *manager = user_data;
  if (!run_event_editor(manager->calendar, GTK_WINDOW(manager->dialog), NULL))
    return;

  g_autoptr(GError) error = NULL;
  if (!pc_user_events_save(manager->calendar->user_events, &error))
    show_save_error_dialog(GTK_WINDOW(manager->dialog), error);
  persian_calendar_events_changed(manager->calendar);
  event_manager_reload(manager);
}

static void
event_manager_edit_selected(EventManager *manager)
{
  guint index = 0;
  if (!event_manager_get_selected(manager->tree, &index))
    return;
  if (index >= manager->calendar->user_events->len)
    return;
  PcUserEvent *event = g_ptr_array_index(manager->calendar->user_events,
                                         index);
  if (!run_event_editor(manager->calendar, GTK_WINDOW(manager->dialog),
                        event))
    return;

  g_autoptr(GError) error = NULL;
  if (!pc_user_events_save(manager->calendar->user_events, &error))
    show_save_error_dialog(GTK_WINDOW(manager->dialog), error);
  persian_calendar_events_changed(manager->calendar);
  event_manager_reload(manager);
}

static void
on_event_edit_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  event_manager_edit_selected(user_data);
}

static void
on_event_row_activated(GtkTreeView *tree, GtkTreePath *path,
                       GtkTreeViewColumn *column, gpointer user_data)
{
  (void)tree;
  (void)path;
  (void)column;
  event_manager_edit_selected(user_data);
}

static void
on_event_delete_clicked(GtkButton *button, gpointer user_data)
{
  (void)button;
  EventManager *manager = user_data;
  guint index = 0;
  if (!event_manager_get_selected(manager->tree, &index))
    return;
  if (index >= manager->calendar->user_events->len)
    return;

  GtkWidget *confirm = gtk_message_dialog_new(
    GTK_WINDOW(manager->dialog),
    GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
    "%s", PC_("این رخداد حذف شود؟"));
  const gint answer = gtk_dialog_run(GTK_DIALOG(confirm));
  gtk_widget_destroy(confirm);
  if (answer != GTK_RESPONSE_YES)
    return;

  pc_user_events_remove(manager->calendar->user_events, index);
  g_autoptr(GError) error = NULL;
  if (!pc_user_events_save(manager->calendar->user_events, &error))
    show_save_error_dialog(GTK_WINDOW(manager->dialog), error);
  persian_calendar_events_changed(manager->calendar);
  event_manager_reload(manager);
}

static void
run_event_manager_dialog(PersianCalendar *calendar, GtkWindow *parent)
{
  pc_theme_apply(calendar->theme_mode);
  if (calendar->user_events == NULL)
    calendar->user_events = pc_user_events_new();

  EventManager manager = {0};
  manager.calendar = calendar;
  manager.dialog = gtk_dialog_new_with_buttons(
    PC_("مدیریت رخدادهای شخصی"), parent,
    GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    PC_("بستن"), GTK_RESPONSE_CLOSE, NULL);
  gtk_window_set_default_size(GTK_WINDOW(manager.dialog), 480, 400);
  gtk_widget_set_direction(manager.dialog, pc_ui_direction());
  add_style_class(manager.dialog, "config-dialog");

  GtkWidget *content = gtk_dialog_get_content_area(
    GTK_DIALOG(manager.dialog));
  gtk_container_set_border_width(GTK_CONTAINER(content), 12);
  GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_box_pack_start(GTK_BOX(content), vbox, TRUE, TRUE, 0);

  GtkWidget *intro = gtk_label_new(
    PC_("رخدادها و یادداشت‌های شخصی شما در کنار مناسبت‌های رسمی نمایش داده می‌شوند."));
  gtk_label_set_line_wrap(GTK_LABEL(intro), TRUE);
  gtk_widget_set_halign(intro, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(intro), pc_ui_is_rtl() ? 1.0 : 0.0);
  add_style_class(intro, "form-hint");
  gtk_box_pack_start(GTK_BOX(vbox), intro, FALSE, FALSE, 0);

  manager.store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_STRING,
                                     G_TYPE_INT);
  manager.tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(manager.store));
  g_object_unref(manager.store);
  gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(manager.tree), TRUE);
  GtkCellRenderer *date_cell = gtk_cell_renderer_text_new();
  GtkTreeViewColumn *date_col = gtk_tree_view_column_new_with_attributes(
    PC_("تاریخ"), date_cell, "text", 0, NULL);
  gtk_tree_view_append_column(GTK_TREE_VIEW(manager.tree), date_col);
  GtkCellRenderer *title_cell = gtk_cell_renderer_text_new();
  GtkTreeViewColumn *title_col = gtk_tree_view_column_new_with_attributes(
    PC_("عنوان"), title_cell, "text", 1, NULL);
  gtk_tree_view_column_set_expand(title_col, TRUE);
  gtk_tree_view_append_column(GTK_TREE_VIEW(manager.tree), title_col);
  g_signal_connect(manager.tree, "row-activated",
                   G_CALLBACK(on_event_row_activated), &manager);

  GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                 GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  gtk_widget_set_vexpand(scroll, TRUE);
  gtk_container_add(GTK_CONTAINER(scroll), manager.tree);
  add_style_class(scroll, "event-list-scroll");
  gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

  GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  GtkWidget *add_btn = gtk_button_new_with_label(PC_("افزودن"));
  GtkWidget *edit_btn = gtk_button_new_with_label(PC_("ویرایش"));
  GtkWidget *delete_btn = gtk_button_new_with_label(PC_("حذف"));
  add_style_class(delete_btn, "destructive");
  gtk_box_pack_start(GTK_BOX(buttons), add_btn, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(buttons), edit_btn, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(buttons), delete_btn, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(vbox), buttons, FALSE, FALSE, 0);

  g_signal_connect(add_btn, "clicked", G_CALLBACK(on_event_add_clicked),
                   &manager);
  g_signal_connect(edit_btn, "clicked", G_CALLBACK(on_event_edit_clicked),
                   &manager);
  g_signal_connect(delete_btn, "clicked",
                   G_CALLBACK(on_event_delete_clicked), &manager);

  event_manager_rebuild_list(manager.store, calendar);
  gtk_widget_show_all(manager.dialog);
  gtk_dialog_run(GTK_DIALOG(manager.dialog));
  gtk_widget_destroy(manager.dialog);
}

/* --- Search / jump to date ----------------------------------------------- */

static void
persian_calendar_show_date(PersianCalendar *calendar, int jy, int jm, int jd)
{
  calendar->state_valid = TRUE;
  calendar->last_view_year = jy;
  calendar->last_view_month = jm;
  calendar->last_sel_year = jy;
  calendar->last_sel_month = jm;
  calendar->last_sel_day = jd;
  calendar->last_year_view = FALSE;

  if (calendar->window != NULL) {
    CalendarWindow *win = g_object_get_data(G_OBJECT(calendar->window),
                                            "calendar-window");
    if (win != NULL) {
      win->view_year = jy;
      win->view_month = jm;
      win->sel_year = jy;
      win->sel_month = jm;
      win->sel_day = jd;
      calendar_switch_to_month(win, jy, jm);
      calendar_focus_selected(win);
      return;
    }
  }
  persian_calendar_destroy_window(calendar);
  create_calendar_window(calendar);
}

typedef struct {
  PersianCalendar *calendar;
  GtkWidget *entry;
  GtkWidget *combo;
  GtkWidget *error_label;
} SearchDialog;

static void
on_search_calendar_changed(GtkComboBox *combo, gpointer user_data)
{
  (void)combo;
  (void)user_data;
}

static void
on_search_response(GtkDialog *dialog, gint response, gpointer user_data)
{
  SearchDialog *search = user_data;
  if (response != GTK_RESPONSE_OK) {
    gtk_widget_destroy(GTK_WIDGET(dialog));
    return;
  }

  const char *text = gtk_entry_get_text(GTK_ENTRY(search->entry));
  const int active = gtk_combo_box_get_active(GTK_COMBO_BOX(search->combo));
  static const PcDateCalendar calendars[] = {
    PC_DATE_AUTO, PC_DATE_JALALI, PC_DATE_GREGORIAN, PC_DATE_HIJRI,
  };
  const PcDateCalendar cal = (active >= 0 && active < 4)
                               ? calendars[active] : PC_DATE_AUTO;

  int jy = 0, jm = 0, jd = 0;
  if (!pc_date_parse(text, cal, search->calendar->hijri_offset,
                     &jy, &jm, &jd)) {
    gtk_label_set_text(GTK_LABEL(search->error_label),
                       PC_("تاریخ وارد شده معتبر نیست. نمونه: ۱۴۰۴/۰۷/۱۵ یا 2025-10-07"));
    return;
  }

  PersianCalendar *calendar = search->calendar;
  gtk_widget_destroy(GTK_WIDGET(dialog));
  persian_calendar_show_date(calendar, jy, jm, jd);
}

static void
run_search_dialog(PersianCalendar *calendar, GtkWindow *parent)
{
  pc_theme_apply(calendar->theme_mode);

  GtkWidget *dialog = gtk_dialog_new_with_buttons(
    PC_("پرش به تاریخ"), parent,
    GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    PC_("انصراف"), GTK_RESPONSE_CANCEL,
    PC_("برو"), GTK_RESPONSE_OK, NULL);
  gtk_window_set_default_size(GTK_WINDOW(dialog), 390, 210);
  gtk_widget_set_direction(dialog, pc_ui_direction());
  add_style_class(dialog, "config-dialog");
  gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);

  GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
  gtk_container_set_border_width(GTK_CONTAINER(content), 14);
  GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_box_pack_start(GTK_BOX(content), vbox, TRUE, TRUE, 0);

  GtkWidget *hint = gtk_label_new(
    PC_("تاریخ شمسی، میلادی یا قمری را وارد کنید؛ مانند ۱۴۰۴/۰۷/۱۵، 2025-10-07 یا ۱۵ مهر ۱۴۰۴."));
  gtk_label_set_line_wrap(GTK_LABEL(hint), TRUE);
  gtk_widget_set_halign(hint, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(hint), pc_ui_is_rtl() ? 1.0 : 0.0);
  add_style_class(hint, "form-hint");
  gtk_box_pack_start(GTK_BOX(vbox), hint, FALSE, FALSE, 0);

  GtkWidget *cal_row = config_row(vbox, PC_("نوع تقویم:"));
  GtkWidget *combo = gtk_combo_box_text_new();
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), PC_("تشخیص خودکار"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), PC_("شمسی"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), PC_("میلادی"));
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), PC_("قمری"));
  gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
  gtk_box_pack_end(GTK_BOX(cal_row), combo, FALSE, FALSE, 0);

  GtkWidget *date_row = config_row(vbox, PC_("تاریخ:"));
  GtkWidget *entry = gtk_entry_new();
  gtk_widget_set_direction(entry, GTK_TEXT_DIR_LTR);
  gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "1404/07/15");
  gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
  gtk_widget_set_size_request(entry, 150, -1);
  gtk_box_pack_end(GTK_BOX(date_row), entry, FALSE, FALSE, 0);

  GtkWidget *error_label = gtk_label_new("");
  gtk_label_set_line_wrap(GTK_LABEL(error_label), TRUE);
  gtk_widget_set_halign(error_label, GTK_ALIGN_START);
  add_style_class(error_label, "form-error");
  gtk_box_pack_start(GTK_BOX(vbox), error_label, FALSE, FALSE, 0);

  SearchDialog search = {
    .calendar = calendar,
    .entry = entry,
    .combo = combo,
    .error_label = error_label,
  };
  g_signal_connect(combo, "changed",
                   G_CALLBACK(on_search_calendar_changed), &search);
  g_signal_connect(dialog, "response",
                   G_CALLBACK(on_search_response), &search);
  gtk_widget_show_all(dialog);
  gtk_widget_grab_focus(entry);
}

/* --- Xfce panel plugin lifecycle ----------------------------------------- */

static void
persian_calendar_popup_clicked(GtkWidget *widget, GdkEventButton *event,
                               gpointer user_data)
{
  (void)widget;
  PersianCalendar *calendar = PERSIAN_CALENDAR(user_data);

  if (event->type == GDK_BUTTON_PRESS && event->button == 1) {
    if (calendar->window != NULL) {
      persian_calendar_destroy_window(calendar);
      return;
    }
    const gint64 now = g_get_monotonic_time() / 1000;
    if (calendar->last_destroy_time > 0
        && now - calendar->last_destroy_time < 250)
      return;
    create_calendar_window(calendar);
  }
}

static void
persian_calendar_free_data(XfcePanelPlugin *plugin)
{
  PersianCalendar *calendar = PERSIAN_CALENDAR(plugin);

  persian_calendar_destroy_window(calendar);
  if (calendar->update_timer_id != 0) {
    g_source_remove(calendar->update_timer_id);
    calendar->update_timer_id = 0;
  }
  if (calendar->gtk_settings != NULL) {
    g_signal_handlers_disconnect_by_data(calendar->gtk_settings, calendar);
    g_clear_object(&calendar->gtk_settings);
  }
  if (calendar->channel != NULL) {
    g_signal_handlers_disconnect_by_data(calendar->channel, calendar);
    g_clear_object(&calendar->channel);
  }
  g_free(calendar->custom_font);
  calendar->custom_font = NULL;
  g_free(calendar->custom_format);
  calendar->custom_format = NULL;
  g_free(calendar->holiday_color);
  calendar->holiday_color = NULL;
  g_free(calendar->normal_color);
  calendar->normal_color = NULL;
  g_free(calendar->language);
  calendar->language = NULL;
  if (calendar->user_events != NULL) {
    g_ptr_array_unref(calendar->user_events);
    calendar->user_events = NULL;
  }
  if (calendar->reminded != NULL) {
    g_hash_table_unref(calendar->reminded);
    calendar->reminded = NULL;
  }
}

static void
persian_calendar_about(XfcePanelPlugin *plugin)
{
  GtkWidget *toplevel = gtk_widget_get_toplevel(GTK_WIDGET(plugin));
  GtkWindow *parent = GTK_IS_WINDOW(toplevel) ? GTK_WINDOW(toplevel) : NULL;

  gtk_show_about_dialog(parent,
                        "program-name", PC_("تقویم جلالی"),
                        "version", PC_VERSION,
                        "comments", PC_("افزونه تقویم شمسی، قمری و میلادی برای پنل Xfce"),
                        "license-type", GTK_LICENSE_GPL_3_0,
                        "copyright", "© Persian Calendar contributors",
                        "logo-icon-name", "persian-calendar",
                        NULL);
}

static void
persian_calendar_configure(XfcePanelPlugin *plugin)
{
  run_config_dialog(PERSIAN_CALENDAR(plugin));
}

static gboolean
persian_calendar_size_changed(XfcePanelPlugin *plugin, gint size)
{
  (void)size;
  persian_calendar_update_icon_layout(PERSIAN_CALENDAR(plugin));
  return TRUE;
}

static void
persian_calendar_orientation_changed(XfcePanelPlugin *plugin,
                                     GtkOrientation orientation)
{
  (void)orientation;
  persian_calendar_update_icon_layout(PERSIAN_CALENDAR(plugin));
}

static void
persian_calendar_mode_changed(XfcePanelPlugin *plugin, XfcePanelPluginMode mode)
{
  (void)mode;
  PersianCalendar *calendar = PERSIAN_CALENDAR(plugin);
  const gboolean small = xfce_panel_plugin_get_mode(plugin)
                         == XFCE_PANEL_PLUGIN_MODE_DESKBAR;
  gtk_label_set_ellipsize(GTK_LABEL(calendar->label),
                          small ? PANGO_ELLIPSIZE_END : PANGO_ELLIPSIZE_NONE);
  persian_calendar_update_icon_layout(calendar);
}

static void
persian_calendar_construct(XfcePanelPlugin *plugin)
{
  PersianCalendar *calendar = PERSIAN_CALENDAR(plugin);

  calendar->window = NULL;
  calendar->last_destroy_time = 0;
  calendar->display_format = PC_FORMAT_DAY_MONTH;
  calendar->custom_format = g_strdup(DEFAULT_CUSTOM_FORMAT);
  calendar->custom_font = NULL;
  calendar->holiday_color = g_strdup(DEFAULT_HOLIDAY_COLOR);
  calendar->normal_color = g_strdup(DEFAULT_NORMAL_COLOR);
  calendar->hijri_offset = 0;
  calendar->theme_mode = PC_THEME_AUTO;
  calendar->language = g_strdup(DEFAULT_LANGUAGE);
  calendar->reminders_enabled = FALSE;
  calendar->reminder_days = 1;
  calendar->show_icon = FALSE;
  calendar->show_theme_button = TRUE;
  calendar->event_generation = 1;

  calendar->user_events = pc_user_events_new();
  g_autoptr(GError) events_error = NULL;
  if (!pc_user_events_load(calendar->user_events, &events_error)) {
    g_warning("Persian Calendar: could not load user events: %s",
              events_error != NULL ? events_error->message : "unknown error");
  }

  /* External Xfce panel plugin wrappers run in their own process and do not
   * initialize libxfconf for us. Without this call every channel operation
   * fails and can corrupt process state during startup. */
  g_autoptr(GError) xfconf_error = NULL;
  if (xfconf_init(&xfconf_error)) {
    calendar->channel = xfconf_channel_new(XFCONF_CHANNEL_NAME);
  } else {
    g_warning("Persian Calendar: xfconf initialization failed: %s",
              xfconf_error != NULL ? xfconf_error->message : "unknown error");
    calendar->channel = NULL;
  }
  if (calendar->channel != NULL) {
    if (xfconf_channel_has_property(calendar->channel, PROP_DISPLAY_FORMAT)) {
      const int fmt = xfconf_channel_get_int(calendar->channel,
                                             PROP_DISPLAY_FORMAT,
                                             PC_FORMAT_DAY_MONTH);
      if (fmt >= 0 && fmt < PC_FORMAT_COUNT)
        calendar->display_format = fmt;
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_CUSTOM_FORMAT)) {
      g_autofree gchar *value = xfconf_channel_get_string(
        calendar->channel, PROP_CUSTOM_FORMAT, DEFAULT_CUSTOM_FORMAT);
      set_optional_string(&calendar->custom_format, value,
                          DEFAULT_CUSTOM_FORMAT);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_CUSTOM_FONT)) {
      g_autofree gchar *value = xfconf_channel_get_string(
        calendar->channel, PROP_CUSTOM_FONT, "");
      set_optional_string(&calendar->custom_font, value, NULL);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_HOLIDAY_COLOR)) {
      g_autofree gchar *value = xfconf_channel_get_string(
        calendar->channel, PROP_HOLIDAY_COLOR, DEFAULT_HOLIDAY_COLOR);
      set_optional_string(&calendar->holiday_color, value,
                          DEFAULT_HOLIDAY_COLOR);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_NORMAL_COLOR)) {
      g_autofree gchar *value = xfconf_channel_get_string(
        calendar->channel, PROP_NORMAL_COLOR, DEFAULT_NORMAL_COLOR);
      set_optional_string(&calendar->normal_color, value,
                          DEFAULT_NORMAL_COLOR);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_HIJRI_OFFSET)) {
      calendar->hijri_offset = CLAMP(
        xfconf_channel_get_int(calendar->channel, PROP_HIJRI_OFFSET, 0),
        -HIJRI_OFFSET_LIMIT, HIJRI_OFFSET_LIMIT);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_THEME)) {
      g_autofree gchar *value = xfconf_channel_get_string(
        calendar->channel, PROP_THEME, "auto");
      calendar->theme_mode = pc_theme_mode_from_string(value);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_LANGUAGE)) {
      g_autofree gchar *value = xfconf_channel_get_string(
        calendar->channel, PROP_LANGUAGE, "auto");
      set_optional_string(&calendar->language, value, DEFAULT_LANGUAGE);
    }
    if (xfconf_channel_has_property(calendar->channel,
                                    PROP_REMINDERS_ENABLED)) {
      calendar->reminders_enabled = xfconf_channel_get_bool(
        calendar->channel, PROP_REMINDERS_ENABLED, FALSE);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_REMINDER_DAYS)) {
      calendar->reminder_days = CLAMP(
        xfconf_channel_get_int(calendar->channel, PROP_REMINDER_DAYS, 1), 0,
        REMINDER_DAYS_MAX);
    }
    if (xfconf_channel_has_property(calendar->channel, PROP_SHOW_ICON)) {
      calendar->show_icon = xfconf_channel_get_bool(calendar->channel,
                                                    PROP_SHOW_ICON, FALSE);
    }
    if (xfconf_channel_has_property(calendar->channel,
                                    PROP_SHOW_THEME_BUTTON)) {
      calendar->show_theme_button = xfconf_channel_get_bool(
        calendar->channel, PROP_SHOW_THEME_BUTTON, TRUE);
    }
    g_signal_connect(calendar->channel, "property-changed",
                     G_CALLBACK(on_xfconf_property_changed), calendar);
  }

  persian_calendar_reload_language(calendar);
  pc_theme_apply(calendar->theme_mode);

  calendar->gtk_settings = gtk_settings_get_default();
  if (calendar->gtk_settings != NULL) {
    g_object_ref(calendar->gtk_settings);
    g_signal_connect(calendar->gtk_settings, "notify::gtk-theme-name",
                     G_CALLBACK(on_gtk_theme_changed), calendar);
    g_signal_connect(calendar->gtk_settings,
                     "notify::gtk-application-prefer-dark-theme",
                     G_CALLBACK(on_gtk_theme_changed), calendar);
  }

  calendar->content_box = gtk_box_new(
    xfce_panel_plugin_get_orientation(plugin), 4);
  add_style_class(calendar->content_box, "persian-calendar-box");
  gtk_widget_set_name(calendar->content_box, "persian-calendar-plugin");

  const char *icon_name = "persian-calendar";
  GtkIconTheme *icon_theme = gtk_icon_theme_get_default();
  if (icon_theme != NULL
      && !gtk_icon_theme_has_icon(icon_theme, icon_name))
    icon_name = "x-office-calendar";
  calendar->icon = gtk_image_new_from_icon_name(icon_name,
                                                GTK_ICON_SIZE_BUTTON);
  gtk_widget_set_valign(calendar->icon, GTK_ALIGN_CENTER);
  gtk_widget_set_halign(calendar->icon, GTK_ALIGN_CENTER);
  gtk_box_pack_start(GTK_BOX(calendar->content_box), calendar->icon,
                     FALSE, FALSE, 0);

  calendar->label = gtk_label_new("");
  gtk_label_set_single_line_mode(GTK_LABEL(calendar->label), TRUE);
  gtk_widget_set_valign(calendar->label, GTK_ALIGN_CENTER);
  gtk_box_pack_start(GTK_BOX(calendar->content_box), calendar->label,
                     TRUE, TRUE, 0);

  gtk_container_add(GTK_CONTAINER(plugin), calendar->content_box);
  xfce_panel_plugin_add_action_widget(plugin, calendar->content_box);
  gtk_widget_add_events(GTK_WIDGET(plugin), GDK_BUTTON_PRESS_MASK);
  g_signal_connect(plugin, "button-press-event",
                   G_CALLBACK(persian_calendar_popup_clicked), calendar);

  xfce_panel_plugin_menu_show_configure(plugin);
  xfce_panel_plugin_menu_show_about(plugin);

  apply_label_font(calendar);
  persian_calendar_update_icon_layout(calendar);
  persian_calendar_update_label(calendar);
  calendar->update_timer_id = g_timeout_add_seconds(
    UPDATE_INTERVAL_SECONDS, persian_calendar_update_label, calendar);

  gtk_widget_show_all(calendar->content_box);
  persian_calendar_update_icon_layout(calendar);
}

static void
persian_calendar_init(PersianCalendar *calendar)
{
  (void)calendar;
}

static void
persian_calendar_class_init(PersianCalendarClass *klass)
{
  XfcePanelPluginClass *plugin_class = XFCE_PANEL_PLUGIN_CLASS(klass);
  plugin_class->construct = persian_calendar_construct;
  plugin_class->free_data = persian_calendar_free_data;
  plugin_class->about = persian_calendar_about;
  plugin_class->configure_plugin = persian_calendar_configure;
  plugin_class->size_changed = persian_calendar_size_changed;
  plugin_class->orientation_changed = persian_calendar_orientation_changed;
  plugin_class->mode_changed = persian_calendar_mode_changed;
}
