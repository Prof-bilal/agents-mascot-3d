#!/usr/bin/env bash
set -euo pipefail

PREFIX="${PREFIX:-$HOME/.local}"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$ROOT_DIR/build"

CMAKE_BIN="/usr/bin/cmake"
if [[ ! -x "$CMAKE_BIN" ]]; then
    CMAKE_BIN="cmake"
fi

echo "==> Configuring omarchy-mascot (prefix: $PREFIX)"
"$CMAKE_BIN" -S "$ROOT_DIR/omarchy-mascot" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX"

echo "==> Building"
"$CMAKE_BIN" --build "$BUILD_DIR" -j"$(nproc)"

echo "==> Installing to $PREFIX"
"$CMAKE_BIN" --install "$BUILD_DIR"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$PREFIX/share/applications" >/dev/null 2>&1 || true
fi

echo ""
echo "Installed! Run 'omarchy-mascot --all' or launch 'Omarchy Agent Mascots' from your app launcher."
