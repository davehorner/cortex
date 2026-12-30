#!/usr/bin/env bash
# Install from a checkout on an existing ARM64 Cortex release.
set -euo pipefail
: "${CORTEX_ROOT:?Run inside Cortex}"
[[ $(uname -m) == aarch64 ]] || { echo 'ARM64 required' >&2; exit 1; }
src=$(cd "$(dirname "$0")/../app/src/main" && pwd)
dir="$HOME/.local/share/cortex-chromium"
mkdir -p "$dir"
command -v gcc >/dev/null || sudo apt-get install -y gcc libc6-dev
tmp=$(mktemp "$dir/hook.XXXXXX")
trap 'rm -f -- "$tmp"' EXIT
gcc -std=gnu11 -O2 -shared -fPIC "$src/cpp/cortex-hook.c" -ldl -o "$tmp"
chmod 755 "$tmp"
mv -f "$tmp" "$dir/libcortex-hook.so"
sudo install -Dm755 "$src/assets/scripts/cortex-chromium.sh" /usr/local/bin/cortex-chromium
/usr/local/bin/cortex-chromium install
/usr/local/bin/cortex-chromium version
