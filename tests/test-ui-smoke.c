/* test-ui-smoke.c - GTK smoke test for theme CSS and UI parsing helpers
 *
 * Returns 77 (Meson skip) when no display is available, so it can run locally
 * on headless systems and under xvfb-run in CI.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>

#include <gtk/gtk.h>

#include "pc-dateparse.h"
#include "pc-i18n.h"
#include "pc-theme.h"

static int failures = 0;

#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      failures++; \
    } \
  } while (0)

int
main(void)
{
  if (!gtk_init_check(NULL, NULL)) {
    fprintf(stderr, "ui-smoke: no display available, skipping.\n");
    return 77;
  }

  const char *localedir = getenv("PC_TEST_LOCALEDIR");
  pc_i18n_init("en", localedir);

  pc_theme_init();
  CHECK(pc_theme_apply(PC_THEME_AUTO) != PC_PALETTE_LIGHT
        || !pc_theme_system_dark(NULL));
  CHECK(pc_theme_apply(PC_THEME_LIGHT) == PC_PALETTE_LIGHT);
  CHECK(pc_theme_apply(PC_THEME_DARK) == PC_PALETTE_DARK);
  CHECK(pc_theme_mode_from_string("dark") == PC_THEME_DARK);
  CHECK(pc_theme_mode_from_string("light") == PC_THEME_LIGHT);
  CHECK(pc_theme_mode_from_string("bogus") == PC_THEME_AUTO);

  /* Build a window using every major style class so malformed CSS fails the
   * test through GtkCssProvider warnings/errors. */
  GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_style_context_add_class(gtk_widget_get_style_context(window),
                              "calendar-window");
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  const char *classes[] = {
    "calendar-header", "calendar-toolbar", "calendar-grid-area",
    "year-grid-area", "year-month-card", "sidebar", "config-dialog",
  };
  for (size_t i = 0; i < G_N_ELEMENTS(classes); i++) {
    GtkWidget *child = gtk_label_new(classes[i]);
    gtk_style_context_add_class(gtk_widget_get_style_context(child),
                                classes[i]);
    gtk_box_pack_start(GTK_BOX(box), child, FALSE, FALSE, 0);
  }
  GtkWidget *button = gtk_button_new_with_label("12");
  gtk_style_context_add_class(gtk_widget_get_style_context(button),
                              "day-btn");
  gtk_style_context_add_class(gtk_widget_get_style_context(button),
                              "current-day");
  gtk_style_context_add_class(gtk_widget_get_style_context(button),
                              "selected");
  gtk_box_pack_start(GTK_BOX(box), button, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(window), box);
  gtk_widget_show_all(window);
  while (gtk_events_pending())
    gtk_main_iteration();

  int y = 0, m = 0, d = 0;
  CHECK(pc_date_parse("15 Mehr 1404", PC_DATE_JALALI, 0, &y, &m, &d));
  CHECK(y == 1404 && m == 7 && d == 15);
  CHECK(pc_date_parse("2026-12-25", PC_DATE_GREGORIAN, 0, &y, &m, &d));
  CHECK(y == 1405 && m == 10 && d == 4);
  CHECK(pc_date_parse("not a date", PC_DATE_AUTO, 0, &y, &m, &d) == FALSE);

  gtk_widget_destroy(window);
  while (gtk_events_pending())
    gtk_main_iteration();

  if (failures != 0) {
    fprintf(stderr, "%d ui-smoke test(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("UI smoke test passed.\n");
  return EXIT_SUCCESS;
}
