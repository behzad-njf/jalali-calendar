/* pc-i18n.c - Lightweight translation catalog loader
 *
 * Reads GNU gettext .mo files (little or big endian) into memory and performs
 * binary-search lookups. No external gettext library or global locale mutation
 * is required.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "pc-i18n.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef PC_LOCALEDIR
#define PC_LOCALEDIR "/usr/share/locale"
#endif

typedef struct {
  char *msgid;
  char *msgstr;
} MoEntry;

static MoEntry *catalog_entries = NULL;
static size_t catalog_count = 0;
static char current_language[16] = "fa";
static bool use_persian_digits = true;

static const struct {
  const char *code;
  const char *name;
} languages[] = {
  { "fa", "فارسی" },
  { "en", "English" },
};

size_t
pc_i18n_language_count(void)
{
  return sizeof(languages) / sizeof(languages[0]);
}

const char *
pc_i18n_language_code(size_t index)
{
  return index < pc_i18n_language_count() ? languages[index].code : "fa";
}

const char *
pc_i18n_language_name(size_t index)
{
  return index < pc_i18n_language_count() ? languages[index].name : "فارسی";
}

const char *
pc_i18n_get_language(void)
{
  return current_language;
}

void
pc_i18n_set_persian_digits(bool enabled)
{
  use_persian_digits = enabled;
}

bool
pc_i18n_use_persian_digits(void)
{
  return use_persian_digits;
}

static void
catalog_clear(void)
{
  for (size_t i = 0; i < catalog_count; i++) {
    free(catalog_entries[i].msgid);
    free(catalog_entries[i].msgstr);
  }
  free(catalog_entries);
  catalog_entries = NULL;
  catalog_count = 0;
}

static uint32_t
read_u32(const unsigned char *p, bool swap)
{
  if (swap) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
           | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
  }
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool
catalog_load_file(const char *path)
{
  FILE *fp = fopen(path, "rb");
  if (fp == NULL)
    return false;

  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    return false;
  }
  const long file_size = ftell(fp);
  if (file_size < 28 || file_size > 16 * 1024 * 1024) {
    fclose(fp);
    return false;
  }
  if (fseek(fp, 0, SEEK_SET) != 0) {
    fclose(fp);
    return false;
  }

  unsigned char *data = malloc((size_t)file_size);
  if (data == NULL) {
    fclose(fp);
    return false;
  }
  if (fread(data, 1, (size_t)file_size, fp) != (size_t)file_size) {
    free(data);
    fclose(fp);
    return false;
  }
  fclose(fp);

  const uint32_t magic_le = read_u32(data, false);
  bool swap = false;
  if (magic_le == 0x950412deu) {
    swap = false;
  } else if (magic_le == 0xde120495u) {
    swap = true;
  } else {
    free(data);
    return false;
  }

  const uint32_t nstrings = read_u32(data + 8, swap);
  const uint32_t orig_off = read_u32(data + 12, swap);
  const uint32_t trans_off = read_u32(data + 16, swap);
  const size_t size = (size_t)file_size;

  if (nstrings == 0 || nstrings > 1000000u
      || orig_off > size || trans_off > size
      || (uint64_t)orig_off + (uint64_t)nstrings * 8u > size
      || (uint64_t)trans_off + (uint64_t)nstrings * 8u > size) {
    free(data);
    return false;
  }

  MoEntry *entries = calloc(nstrings, sizeof(MoEntry));
  if (entries == NULL) {
    free(data);
    return false;
  }

  size_t loaded = 0;
  for (uint32_t i = 0; i < nstrings; i++) {
    const uint32_t id_len = read_u32(data + orig_off + i * 8u, swap);
    const uint32_t id_off = read_u32(data + orig_off + i * 8u + 4u, swap);
    const uint32_t str_len = read_u32(data + trans_off + i * 8u, swap);
    const uint32_t str_off = read_u32(data + trans_off + i * 8u + 4u, swap);

    if ((uint64_t)id_off + id_len > size || (uint64_t)str_off + str_len > size)
      continue;
    if (id_len == 0)
      continue; /* header entry */

    entries[loaded].msgid = malloc((size_t)id_len + 1);
    entries[loaded].msgstr = malloc((size_t)str_len + 1);
    if (entries[loaded].msgid == NULL || entries[loaded].msgstr == NULL) {
      free(entries[loaded].msgid);
      free(entries[loaded].msgstr);
      continue;
    }
    memcpy(entries[loaded].msgid, data + id_off, id_len);
    entries[loaded].msgid[id_len] = '\0';
    memcpy(entries[loaded].msgstr, data + str_off, str_len);
    entries[loaded].msgstr[str_len] = '\0';
    loaded++;
  }
  free(data);

  catalog_clear();
  catalog_entries = entries;
  catalog_count = loaded;
  return true;
}

static void
copy_language_code(char *dst, size_t dst_size, const char *language)
{
  if (dst_size == 0)
    return;
  if (language == NULL || language[0] == '\0') {
    snprintf(dst, dst_size, "fa");
    return;
  }
  size_t i = 0;
  while (language[i] != '\0' && language[i] != '_' && language[i] != '.'
         && language[i] != '-' && i + 1 < dst_size) {
    const unsigned char c = (unsigned char)language[i];
    dst[i] = (char)((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
    i++;
  }
  dst[i] = '\0';
  if (dst[0] == '\0')
    snprintf(dst, dst_size, "fa");
}

const char *
pc_i18n_init(const char *language, const char *localedir)
{
  catalog_clear();
  copy_language_code(current_language, sizeof(current_language), language);
  use_persian_digits = strcmp(current_language, "fa") == 0;

  if (strcmp(current_language, "fa") == 0)
    return current_language;

  const char *base = localedir;
  if (base == NULL || base[0] == '\0')
    base = getenv("PERSIAN_CALENDAR_LOCALEDIR");
  if (base == NULL || base[0] == '\0')
    base = PC_LOCALEDIR;

  /* Support both the installed layout (<dir>/<lang>/LC_MESSAGES/<lang>.mo)
   * and flat build-tree catalogs (<dir>/<lang>.mo). */
  char path[1024];
  snprintf(path, sizeof(path), "%s/%s/LC_MESSAGES/%s.mo",
           base, current_language, current_language);
  if (!catalog_load_file(path)) {
    snprintf(path, sizeof(path), "%s/%s.mo", base, current_language);
    if (!catalog_load_file(path)) {
      snprintf(path, sizeof(path), "%s/%s/LC_MESSAGES/persian-calendar.mo",
               base, current_language);
      catalog_load_file(path);
    }
  }

  return current_language;
}

const char *
pc_tr(const char *msgid)
{
  if (msgid == NULL)
    return NULL;
  if (catalog_count == 0)
    return msgid;

  size_t lo = 0;
  size_t hi = catalog_count;
  while (lo < hi) {
    const size_t mid = lo + (hi - lo) / 2;
    const int cmp = strcmp(catalog_entries[mid].msgid, msgid);
    if (cmp == 0) {
      const char *translated = catalog_entries[mid].msgstr;
      return (translated != NULL && translated[0] != '\0') ? translated
                                                            : msgid;
    }
    if (cmp < 0)
      lo = mid + 1;
    else
      hi = mid;
  }
  return msgid;
}
