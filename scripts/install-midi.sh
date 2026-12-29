#!/usr/bin/env bash
# Install the Ubuntu-side tools only. No APK, Android root or Cargo changes.
set -euo pipefail
if ! command -v cortex-audio >/dev/null; then
    echo "Run inside Cortex with cortex-audio installed." >&2
    exit 1
fi
assets=app/src/main/assets/scripts
src="$(dirname -- "$0")/../$assets"
if [[ ! -f "$src/cortex-midi.c" || ! -f "$src/cortex-midi.sh" ]]; then
    tmp=$(mktemp -d)
    trap 'rm -rf -- "$tmp"' EXIT
    git clone --depth 1 --filter=blob:none --no-checkout --branch feature/android-midi \
        https://github.com/davehorner/cortex.git "$tmp/repo"
    git -C "$tmp/repo" checkout HEAD -- "$assets/cortex-midi.c" "$assets/cortex-midi.sh"
    src="$tmp/repo/$assets"
fi
bash -n "$src/cortex-midi.sh"
sudo install -Dm644 "$src/cortex-midi.c" /usr/local/share/cortex-midi/cortex-midi.c
sudo install -Dm755 "$src/cortex-midi.sh" /usr/local/bin/cortex-midi
/usr/local/bin/cortex-midi setup
echo 'For the Cargo player, run: cortex-midi enable e_midi'
