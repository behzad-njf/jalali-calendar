/* pc-theme.h - Popup/dialog CSS theme with light, dark and high-contrast modes
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_THEME_H
#define PC_THEME_H

#include <gtk/gtk.h>

typedef enum {
  PC_THEME_AUTO = 0,
  PC_THEME_LIGHT,
  PC_THEME_DARK
} PcThemeMode;

typedef enum {
  PC_PALETTE_DARK = 0,
  PC_PALETTE_LIGHT,
  PC_PALETTE_HIGH_CONTRAST
} PcPaletteKind;

const char *pc_theme_mode_to_string(PcThemeMode mode);
PcThemeMode pc_theme_mode_from_string(const char *value);

/* Creates the global CSS provider once; safe to call repeatedly. */
void pc_theme_init(void);

/* Detects system preferences from GtkSettings (NULL uses default settings). */
gboolean pc_theme_system_dark(GtkSettings *settings);
gboolean pc_theme_system_high_contrast(GtkSettings *settings);

/* Applies the effective palette for mode and returns which palette was used. */
PcPaletteKind pc_theme_apply(PcThemeMode mode);

/* True when the mode resolves to a dark background. */
gboolean pc_theme_effective_dark(PcThemeMode mode);

#endif /* PC_THEME_H */
