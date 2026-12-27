#!/usr/bin/env bash
# Remove the installed Persian Calendar Xfce panel plugin.
# Usage: sudo ./uninstall.sh [PREFIX]
set -euo pipefail

prefix="${1:-/usr}"
libdir="$(pkg-config --variable=libdir libxfce4panel-2.0 2>/dev/null || printf '%s/lib' "$prefix")"

rm -f "$libdir/xfce4/panel/plugins/libpersian-calendar.so"
rm -f "$prefix/share/xfce4/panel/plugins/persian-calendar.desktop"
rm -f "$prefix/share/applications/persian-calendar.desktop"
rm -f "$prefix/share/icons/hicolor/scalable/apps/persian-calendar.svg"
rm -f "$prefix/share/pixmaps/persian-calendar.svg"

while IFS= read -r lang; do
  lang="${lang%%#*}"
  lang="${lang//[[:space:]]/}"
  [ -n "$lang" ] || continue
  rm -f "$prefix/share/locale/$lang/LC_MESSAGES/$lang.mo"
  rmdir -p --ignore-fail-on-non-empty "$prefix/share/locale/$lang/LC_MESSAGES" 2>/dev/null || true
done < "$(dirname "$0")/po/LINGUAS"

echo "Uninstalled Persian Calendar from $prefix. Restart with: xfce4-panel -r"
