#!/usr/bin/env bash
# Create a reproducible source release tarball.
# Usage: tools/release.sh [VERSION] [OUTPUT_DIR]
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
src_dir="$(cd "$script_dir/.." && pwd)"
version="${1:-$(sed -n "s/^  version: '\([^']*\)',/\1/p" "$src_dir/meson.build" | head -n1)}"
out_dir="${2:-$src_dir/dist}"

if [ -z "$version" ]; then
  echo "Could not determine project version" >&2
  exit 1
fi

mkdir -p "$out_dir"
archive="$out_dir/persian-calendar-$version.tar.gz"
prefix="persian-calendar-$version"

tar \
  --exclude='./build' \
  --exclude='./build-*' \
  --exclude='./dist' \
  --exclude='./release-artifacts' \
  --exclude='./.git' \
  --exclude='./debian/.debhelper' \
  --exclude='./debian/tmp' \
  --exclude='./debian/xfce4-persian-calendar' \
  --exclude='./debian/files' \
  --exclude='./debian/*.substvars' \
  --exclude='./debian/debhelper-build-stamp' \
  --exclude='*.mo' \
  --exclude='*.o' \
  --exclude='*.so' \
  --exclude='*.a' \
  --sort=name \
  --mtime='UTC 2026-01-01' \
  --owner=0 --group=0 --numeric-owner \
  --transform="s,^\./,${prefix}/,S;s,^\.$,${prefix},S" \
  -czf "$archive" \
  -C "$src_dir" .

printf '%s\n' "$archive"
