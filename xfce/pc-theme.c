/* pc-theme.c - Popup/dialog CSS theme with light, dark and high-contrast modes
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-theme.h"

#include <string.h>

typedef struct {
  const char *window_bg;
  const char *panel_bg;
  const char *surface;
  const char *surface_hover;
  const char *border;
  const char *border_strong;
  const char *text;
  const char *subtext;
  const char *accent;
  const char *accent_hover;
  const char *pink;
  const char *red;
  const char *holiday_bg;
  const char *holiday_border;
  const char *on_accent;
  const char *selection_bg;
  const char *badge_text;
  const char *user_accent;
  const char *shadow;
  int border_width;
  int focus_width;
} Palette;

static const Palette palette_dark = {
  .window_bg = "#1e1e2e",
  .panel_bg = "#181825",
  .surface = "#313244",
  .surface_hover = "#45475a",
  .border = "#45475a",
  .border_strong = "#6c7086",
  .text = "#cdd6f4",
  .subtext = "#a6adc8",
  .accent = "#89b4fa",
  .accent_hover = "#b4befe",
  .pink = "#f5c2e7",
  .red = "#f38ba8",
  .holiday_bg = "#2a1e27",
  .holiday_border = "#4a2a35",
  .on_accent = "#11111b",
  .selection_bg = "#313244",
  .badge_text = "#11111b",
  .user_accent = "#a6e3a1",
  .shadow = "rgba(0, 0, 0, 0.45)",
  .border_width = 1,
  .focus_width = 2,
};

static const Palette palette_light = {
  .window_bg = "#eff1f5",
  .panel_bg = "#e6e9ef",
  .surface = "#ccd0da",
  .surface_hover = "#bcc0cc",
  .border = "#bcc0cc",
  .border_strong = "#9ca0b0",
  .text = "#4c4f69",
  .subtext = "#6c6f85",
  .accent = "#1e66f5",
  .accent_hover = "#7287fd",
  .pink = "#ea76cb",
  .red = "#d20f39",
  .holiday_bg = "#fbe7ec",
  .holiday_border = "#f0b6c4",
  .on_accent = "#ffffff",
  .selection_bg = "#dce0e8",
  .badge_text = "#ffffff",
  .user_accent = "#40a02b",
  .shadow = "rgba(0, 0, 0, 0.18)",
  .border_width = 1,
  .focus_width = 2,
};

static const Palette palette_high_contrast = {
  .window_bg = "#000000",
  .panel_bg = "#000000",
  .surface = "#1a1a1a",
  .surface_hover = "#333333",
  .border = "#ffffff",
  .border_strong = "#ffffff",
  .text = "#ffffff",
  .subtext = "#ffff66",
  .accent = "#ffff00",
  .accent_hover = "#ffffff",
  .pink = "#00ffff",
  .red = "#ff5555",
  .holiday_bg = "#330000",
  .holiday_border = "#ff5555",
  .on_accent = "#000000",
  .selection_bg = "#333333",
  .badge_text = "#000000",
  .user_accent = "#00ff00",
  .shadow = "rgba(0, 0, 0, 0.9)",
  .border_width = 2,
  .focus_width = 3,
};

static GtkCssProvider *global_provider = NULL;

const char *
pc_theme_mode_to_string(PcThemeMode mode)
{
  switch (mode) {
    case PC_THEME_LIGHT:
      return "light";
    case PC_THEME_DARK:
      return "dark";
    case PC_THEME_AUTO:
    default:
      return "auto";
  }
}

PcThemeMode
pc_theme_mode_from_string(const char *value)
{
  if (value != NULL) {
    if (g_ascii_strcasecmp(value, "light") == 0)
      return PC_THEME_LIGHT;
    if (g_ascii_strcasecmp(value, "dark") == 0)
      return PC_THEME_DARK;
  }
  return PC_THEME_AUTO;
}

gboolean
pc_theme_system_dark(GtkSettings *settings)
{
  if (settings == NULL)
    settings = gtk_settings_get_default();
  if (settings == NULL)
    return TRUE;

  gboolean prefer_dark = FALSE;
  g_object_get(settings, "gtk-application-prefer-dark-theme", &prefer_dark, NULL);
  if (prefer_dark)
    return TRUE;

  g_autofree gchar *theme = NULL;
  g_object_get(settings, "gtk-theme-name", &theme, NULL);
  if (theme != NULL) {
    g_autofree gchar *lower = g_ascii_strdown(theme, -1);
    if (strstr(lower, "dark") != NULL || strstr(lower, "nokto") != NULL)
      return TRUE;
  }
  return FALSE;
}

gboolean
pc_theme_system_high_contrast(GtkSettings *settings)
{
  if (settings == NULL)
    settings = gtk_settings_get_default();
  if (settings == NULL)
    return FALSE;

  g_autofree gchar *theme = NULL;
  g_object_get(settings, "gtk-theme-name", &theme, NULL);
  if (theme == NULL)
    return FALSE;
  g_autofree gchar *lower = g_ascii_strdown(theme, -1);
  return strstr(lower, "highcontrast") != NULL
         || strstr(lower, "high-contrast") != NULL
         || strstr(lower, "high_contrast") != NULL;
}

static PcPaletteKind
effective_palette(PcThemeMode mode)
{
  if (pc_theme_system_high_contrast(NULL))
    return PC_PALETTE_HIGH_CONTRAST;
  if (mode == PC_THEME_LIGHT)
    return PC_PALETTE_LIGHT;
  if (mode == PC_THEME_DARK)
    return PC_PALETTE_DARK;
  return pc_theme_system_dark(NULL) ? PC_PALETTE_DARK : PC_PALETTE_LIGHT;
}

gboolean
pc_theme_effective_dark(PcThemeMode mode)
{
  return effective_palette(mode) != PC_PALETTE_LIGHT;
}

static const Palette *
palette_for(PcPaletteKind kind)
{
  switch (kind) {
    case PC_PALETTE_LIGHT:
      return &palette_light;
    case PC_PALETTE_HIGH_CONTRAST:
      return &palette_high_contrast;
    case PC_PALETTE_DARK:
    default:
      return &palette_dark;
  }
}

static void
append_main_css(GString *css, const Palette *p)
{
  g_string_append_printf(css,
    ".calendar-window { background-color: %s; color: %s; font-family: 'Vazirmatn', 'Vazir', 'Noto Sans Arabic', sans-serif; }\n"
    ".calendar-header { padding: 7px 8px; background-image: linear-gradient(to bottom, %s, %s); border-bottom: %dpx solid %s; }\n"
    ".calendar-title { font-size: 15px; font-weight: 800; color: %s; }\n"
    ".title-button { background-image: none; background-color: transparent; border: none; padding: 0 4px; min-height: 0; box-shadow: none; text-shadow: none; -gtk-icon-shadow: none; }\n"
    ".title-button:hover { background-color: %s; }\n"
    ".calendar-subtitle { font-size: 9px; font-weight: 500; color: %s; }\n"
    ".nav-button, .view-toggle, .today-button, .icon-button { background-image: none; background-color: %s; border: %dpx solid %s; color: %s; font-weight: 700; padding: 0; min-height: 25px; border-radius: 13px; box-shadow: none; text-shadow: none; -gtk-icon-shadow: none; }\n"
    ".nav-button { font-size: 11px; min-width: 27px; }\n"
    ".view-toggle { font-size: 9px; padding: 0 7px; min-width: 32px; }\n"
    ".today-button { font-size: 9px; padding: 0 7px; min-width: 32px; }\n"
    ".icon-button { min-width: 27px; }\n"
    ".nav-button:hover, .view-toggle:hover, .today-button:hover, .icon-button:hover { background-color: %s; border-color: %s; color: %s; }\n"
    ".nav-button:active, .view-toggle:active, .today-button:active, .icon-button:active { background-color: %s; color: %s; }\n"
    ".calendar-toolbar { padding: 0 8px 4px 8px; }\n"
    ".calendar-grid-area { padding: 6px; background-color: %s; }\n"
    ".weekday-header { font-weight: 700; color: %s; padding: 2px 0; font-size: 9px; }\n"
    ".weekday-header.weekend { color: %s; }\n"
    ".day-btn { background-image: none; background-color: %s; border: %dpx solid %s; border-radius: 8px; padding: 2px; margin: 1px; min-width: 25px; min-height: 25px; box-shadow: none; text-shadow: none; -gtk-icon-shadow: none; }\n"
    ".day-btn:hover { background-color: %s; border-color: %s; }\n"
    ".day-btn.selected { border: %dpx solid %s; background-color: %s; }\n"
    ".day-btn.current-day { background-color: %s; border-color: %s; color: %s; }\n"
    ".day-btn.current-day:hover { background-color: %s; border-color: %s; }\n"
    ".day-btn.current-day .main-text, .day-btn.current-day .sub-text { color: %s; }\n"
    ".day-btn.holiday { border-color: %s; }\n"
    ".day-btn.holiday .main-text { color: %s; }\n"
    ".day-btn.holiday.current-day .main-text, .day-btn.holiday.current-day .sub-text { color: %s; }\n"
    ".day-btn.other-month { opacity: 0.38; }\n"
    ".main-text { font-size: 11px; font-weight: 700; color: %s; }\n"
    ".sub-text { font-size: 7px; font-weight: 500; color: %s; }\n",
    p->window_bg, p->text, p->panel_bg, p->window_bg, p->border_width, p->border,
    p->text, p->surface_hover, p->subtext, p->surface, p->border_width, p->border, p->text,
    p->surface_hover, p->accent, p->pink, p->accent_hover, p->on_accent,
    p->window_bg, p->accent, p->red, p->panel_bg, p->border_width, p->border,
    p->surface_hover, p->accent, p->border_width, p->pink, p->selection_bg,
    p->accent, p->accent, p->on_accent, p->accent_hover, p->accent_hover,
    p->on_accent, p->red, p->red, p->on_accent, p->text, p->subtext);
}

static void
append_sidebar_css(GString *css, const Palette *p)
{
  g_string_append_printf(css,
    ".sidebar { background-color: %s; border-right: %dpx solid %s; padding: 9px; }\n"
    ".sidebar-title { font-size: 13px; font-weight: 800; color: %s; }\n"
    ".sidebar-subtitle { font-size: 9px; font-weight: 500; color: %s; }\n"
    ".sidebar-sep { background-color: %s; min-height: 1px; margin: 6px 0; }\n"
    ".events-scroll, .events-list { background-color: transparent; border: none; }\n"
    ".event-item { background-color: %s; border: %dpx solid %s; border-right: 3px solid %s; border-radius: 8px; padding: 6px 8px; margin-bottom: 5px; }\n"
    ".event-item.holiday { background-color: %s; border-color: %s; border-right-color: %s; }\n"
    ".event-item.user-event { border-right-color: %s; }\n"
    ".event-title { font-size: 10px; font-weight: 600; color: %s; }\n"
    ".event-note { font-size: 8px; color: %s; }\n"
    ".event-badge { background-color: %s; color: %s; border-radius: 8px; padding: 1px 5px; font-size: 8px; font-weight: 800; }\n"
    ".event-badge.user { background-color: %s; color: %s; }\n"
    ".event-type { font-size: 8px; font-weight: 500; color: %s; }\n"
    ".empty-events { font-size: 10px; color: %s; padding: 10px 4px; }\n"
    ".upcoming-title { font-size: 9px; font-weight: 800; color: %s; padding: 0 2px 2px 2px; }\n"
    ".upcoming-item { background-color: %s; border: %dpx solid %s; border-right: 3px solid %s; border-radius: 6px; padding: 4px 6px; }\n"
    ".upcoming-name { font-size: 9px; font-weight: 700; color: %s; }\n"
    ".upcoming-meta { font-size: 8px; color: %s; }\n",
    p->panel_bg, p->border_width, p->border, p->pink, p->subtext, p->surface,
    p->window_bg, p->border_width, p->border, p->accent,
    p->holiday_bg, p->holiday_border, p->red, p->user_accent,
    p->text, p->subtext, p->red, p->badge_text, p->user_accent, p->on_accent,
    p->subtext, p->subtext,
    p->pink, p->surface, p->border_width, p->border, p->red,
    p->text, p->subtext);
}

static void
append_year_css(GString *css, const Palette *p)
{
  g_string_append_printf(css,
    ".year-scroll { background-color: %s; border: none; }\n"
    ".year-grid-area { background-color: %s; padding: 8px; }\n"
    ".year-legend { font-size: 8px; color: %s; padding: 0 0 5px 0; }\n"
    ".year-legend-item.today { color: %s; font-weight: 700; }\n"
    ".year-legend-item.holiday { color: %s; font-weight: 700; }\n"
    ".year-month-card { background-color: %s; border: %dpx solid %s; border-radius: 8px; padding: 4px; }\n"
    ".year-month-card.current-month { border: %dpx solid %s; }\n"
    ".year-month-title { background-image: none; background-color: transparent; border: none; color: %s; font-size: 10px; font-weight: 800; padding: 1px 3px; min-height: 0; border-radius: 4px; box-shadow: none; text-shadow: none; }\n"
    ".year-month-title:hover { background-color: %s; color: %s; }\n"
    ".year-month-sub { font-size: 7px; font-weight: 500; color: %s; }\n"
    ".year-weekday { font-size: 7px; font-weight: 700; color: %s; padding: 0; }\n"
    ".year-weekday.weekend { color: %s; }\n"
    ".year-day { background-image: none; background-color: transparent; border: none; border-radius: 3px; padding: 0; margin: 0; min-width: 12px; min-height: 12px; box-shadow: none; text-shadow: none; -gtk-icon-shadow: none; }\n"
    ".year-day:hover { background-color: %s; }\n"
    ".year-day .year-day-label { font-size: 7px; font-weight: 500; color: %s; }\n"
    ".year-day.holiday .year-day-label { color: %s; }\n"
    ".year-day.other-month { opacity: 0.25; }\n"
    ".year-day.selected { background-color: %s; border: 1px solid %s; }\n"
    ".year-day.today { background-color: %s; }\n"
    ".year-day.today .year-day-label { color: %s; font-weight: 800; }\n",
    p->window_bg, p->window_bg, p->subtext, p->accent, p->red,
    p->panel_bg, p->border_width, p->border, p->focus_width, p->pink,
    p->pink, p->surface, p->accent, p->subtext, p->accent, p->red,
    p->surface_hover, p->text, p->red, p->selection_bg, p->pink,
    p->accent, p->on_accent);
}

static void
append_focus_css(GString *css, const Palette *p)
{
  g_string_append_printf(css,
    ".day-btn:focus, .nav-button:focus, .view-toggle:focus, .today-button:focus, .icon-button:focus, .year-day:focus, .year-month-title:focus, .title-button:focus { border: %dpx solid %s; box-shadow: 0 0 0 %dpx %s; }\n"
    ".day-btn.current-day:focus { border-color: %s; }\n"
    ".config-dialog { background-color: %s; color: %s; font-family: 'Vazirmatn', 'Vazir', 'Noto Sans Arabic', sans-serif; }\n"
    ".config-dialog label { color: %s; }\n"
    ".config-dialog .config-heading { color: %s; font-weight: 700; }\n"
    ".config-dialog .form-hint { color: %s; font-size: 10px; }\n"
    ".config-dialog entry, .config-dialog combobox button, .config-dialog spinbutton, .config-dialog spinbutton entry { background-image: none; background-color: %s; color: %s; border: %dpx solid %s; border-radius: 8px; padding: 4px 8px; box-shadow: none; }\n"
    ".config-dialog entry:focus, .config-dialog combobox button:focus, .config-dialog spinbutton:focus, .config-dialog spinbutton entry:focus { border-color: %s; box-shadow: 0 0 0 1px %s; }\n"
    ".config-dialog button { background-image: none; background-color: %s; color: %s; border: %dpx solid %s; border-radius: 8px; padding: 4px 10px; box-shadow: none; text-shadow: none; -gtk-icon-shadow: none; }\n"
    ".config-dialog button:hover { background-color: %s; border-color: %s; }\n"
    ".config-dialog button:focus { border-color: %s; box-shadow: 0 0 0 2px %s; }\n"
    ".config-dialog button.destructive { color: %s; border-color: %s; }\n"
    ".event-list-scroll, .event-list-scroll treeview { background-color: %s; color: %s; }\n"
    ".config-dialog dialog-action-area button { min-width: 76px; font-weight: 600; }\n"
    ".preview-card { background-color: %s; border: %dpx solid %s; border-radius: 8px; padding: 7px 10px; margin-bottom: 3px; }\n"
    ".config-dialog .preview-label { font-family: 'Vazirmatn', 'Vazir', 'Noto Sans Arabic', sans-serif; font-size: 14px; font-weight: 700; color: %s; }\n"
    ".event-list, .event-list row { background-color: %s; color: %s; }\n"
    ".event-list row { border-bottom: 1px solid %s; padding: 4px; }\n"
    ".event-list row:selected { background-color: %s; color: %s; }\n"
    ".event-row-title { font-weight: 700; color: %s; }\n"
    ".event-row-meta { font-size: 9px; color: %s; }\n"
    ".config-dialog .date-picker-day { min-width: 28px; min-height: 28px; padding: 2px 4px; border-radius: 6px; }\n"
    ".config-dialog .date-picker-day.selected { border-color: %s; font-weight: 800; }\n"
    ".config-dialog .date-picker-day.today { color: %s; font-weight: 800; }\n",
    p->focus_width, p->accent, p->focus_width, p->accent, p->accent_hover,
    p->window_bg, p->text, p->text, p->accent, p->subtext,
    p->panel_bg, p->text, p->border_width, p->border,
    p->accent, p->accent, p->surface, p->text, p->border_width, p->border,
    p->surface_hover, p->accent, p->accent, p->accent, p->red, p->red,
    p->panel_bg, p->text,
    p->panel_bg, p->border_width, p->border, p->pink,
    p->panel_bg, p->text, p->surface, p->selection_bg, p->text,
    p->text, p->subtext, p->accent, p->red);
}

static gchar *
build_css(const Palette *p)
{
  GString *css = g_string_new(NULL);
  append_main_css(css, p);
  append_sidebar_css(css, p);
  append_year_css(css, p);
  append_focus_css(css, p);
  return g_string_free(css, FALSE);
}

void
pc_theme_init(void)
{
  if (global_provider != NULL)
    return;
  GdkScreen *screen = gdk_screen_get_default();
  if (screen == NULL)
    return;
  global_provider = gtk_css_provider_new();
  gtk_style_context_add_provider_for_screen(screen,
                                            GTK_STYLE_PROVIDER(global_provider),
                                            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

PcPaletteKind
pc_theme_apply(PcThemeMode mode)
{
  pc_theme_init();
  const PcPaletteKind kind = effective_palette(mode);
  if (global_provider == NULL)
    return kind;

  const Palette *palette = palette_for(kind);
  g_autofree gchar *css = build_css(palette);
  g_autoptr(GError) error = NULL;
  if (!gtk_css_provider_load_from_data(global_provider, css, -1, &error)) {
    g_warning("Persian Calendar: CSS parse error: %s",
              error != NULL ? error->message : "unknown error");
  }
  return kind;
}
