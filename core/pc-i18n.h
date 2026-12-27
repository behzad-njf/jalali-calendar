/* pc-i18n.h - Lightweight translation catalog loader and number formatting
 *
 * Uses gettext-compatible binary .mo catalogs but provides explicit runtime
 * language selection (useful for panel plugins where the language can be
 * chosen independently of the login session). Source strings are Persian;
 * catalogs translate them to other languages.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef PC_I18N_H
#define PC_I18N_H

#include <stdbool.h>
#include <stddef.h>

/* Returns the translation of msgid, or msgid itself when no catalog is loaded
 * or the message is not translated. Never returns NULL (except for NULL). */
const char *pc_tr(const char *msgid);

/* Loads the catalog for language (e.g. "fa", "en"). "fa" is the source
 * language and does not need a catalog. language may be NULL -> "fa".
 * localedir is the locale root (e.g. /usr/share/locale); NULL uses the
 * PERSIAN_CALENDAR_LOCALEDIR environment variable, then PC_LOCALEDIR.
 * Returns the effective language code (static storage). */
const char *pc_i18n_init(const char *language, const char *localedir);

/* Effective language code currently configured ("fa" until initialized). */
const char *pc_i18n_get_language(void);

/* Controls whether numeric output uses Persian (U+06F0..) or ASCII digits. */
void pc_i18n_set_persian_digits(bool enabled);
bool pc_i18n_use_persian_digits(void);

/* Number of languages with a UI option; the first entry is the source. */
size_t pc_i18n_language_count(void);
const char *pc_i18n_language_code(size_t index);
/* Native display name for the language picker. */
const char *pc_i18n_language_name(size_t index);

#endif /* PC_I18N_H */
