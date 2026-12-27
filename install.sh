#!/usr/bin/env bash
# One-step build, test, install and activate Persian Calendar for Xfce.
# Usage: ./install.sh [--skip-tests]
set -euo pipefail

cd "$(dirname "$0")"

skip_tests=0
for arg in "$@"; do
  case "$arg" in
    --skip-tests) skip_tests=1 ;;
    -h|--help)
      cat <<'EOF'
Usage: ./install.sh [--skip-tests]

Builds Persian Calendar, runs the test suite, installs it into /usr and
restarts the Xfce panel. If the plugin is not already in the panel it is added
automatically while a desktop session is available.
EOF
      exit 0
      ;;
    *)
      echo "Unknown option: $arg" >&2
      exit 2
      ;;
  esac
done

missing=()
command -v meson >/dev/null 2>&1 || missing+=("meson")
command -v ninja >/dev/null 2>&1 || missing+=("ninja")
if command -v pkg-config >/dev/null 2>&1; then
  for pkg in gtk+-3.0 glib-2.0 gio-2.0 libxfce4panel-2.0 \
             libxfce4ui-2 libxfconf-0; do
    pkg-config --exists "$pkg" || missing+=("$pkg")
  done
else
  missing+=("pkg-config")
fi

if [ "${#missing[@]}" -gt 0 ]; then
  echo "Missing build requirements: ${missing[*]}" >&2
  echo >&2
  echo "Install them with:" >&2
  echo "  sudo apt install meson ninja-build pkg-config libgtk-3-dev \\" >&2
  echo "    libglib2.0-dev libxfce4panel-2.0-dev libxfce4ui-2-dev \\" >&2
  echo "    libxfce4util-dev libxfconf-0-dev" >&2
  echo "(On Arch/Fedora see the dependency names in README.md.)" >&2
  exit 1
fi

if [ "$(id -u)" -eq 0 ]; then
  SUDO=()
elif command -v sudo >/dev/null 2>&1; then
  SUDO=(sudo)
else
  echo "Root privileges are required to install into /usr (sudo not found)." >&2
  exit 1
fi

# Reuse an existing build directory when possible, otherwise create one.
if [ -f build/build.ninja ]; then
  meson setup --reconfigure build --prefix=/usr --buildtype=release
else
  meson setup build --prefix=/usr --buildtype=release
fi

ninja -C build

if [ "$skip_tests" -eq 0 ]; then
  meson test -C build --print-errorlogs
fi

"${SUDO[@]}" meson install -C build --no-rebuild

# Keep the icon cache consistent when the tool is available.
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
  "${SUDO[@]}" gtk-update-icon-cache -q -t -f \
    /usr/share/icons/hicolor >/dev/null 2>&1 || true
fi

plugin_in_panel() {
  command -v xfconf-query >/dev/null 2>&1 || return 0
  local prop value
  while IFS= read -r prop; do
    [ -n "$prop" ] || continue
    value="$(xfconf-query -c xfce4-panel -p "$prop" 2>/dev/null || true)"
    [ "$value" = "persian-calendar" ] && return 0
  done < <(xfconf-query -c xfce4-panel -p /plugins -l 2>/dev/null || true)
  return 1
}

if [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] \
   && command -v xfce4-panel >/dev/null 2>&1 \
   && pgrep -x xfce4-panel >/dev/null 2>&1; then
  added=0
  if ! plugin_in_panel; then
    if xfce4-panel --add=persian-calendar >/dev/null 2>&1; then
      added=1
    fi
  fi
  xfce4-panel -r >/dev/null 2>&1 || true
  echo
  if [ "$added" -eq 1 ]; then
    echo "Installed and added 'Persian Calendar' to your Xfce panel."
  else
    echo "Installed. The Xfce panel has been restarted."
  fi
  echo "If the plugin is not visible, add it from:"
  echo "  Panel → Panel → Add New Items… → Persian Calendar"
else
  echo
  echo "Installed. Start or restart the Xfce panel, then add 'Persian Calendar'"
  echo "from Panel → Add New Items (or run: xfce4-panel -r)."
fi
