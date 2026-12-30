#!/usr/bin/env bash
# Run inside Cortex after installing cortex-chromium.
set -euo pipefail
: "${CORTEX_ROOT:?Run inside Cortex}"
hook="$HOME/.local/share/cortex-chromium/libcortex-hook.so"
probe=(python3)
if [[ -f "$hook" ]]; then
    probe=(env LD_PRELOAD="$hook" "$CORTEX_ROOT/usr/lib/aarch64-linux-gnu/ld-linux-aarch64.so.1" "$CORTEX_ROOT/usr/bin/bash" -c 'exec "$@"' _ python3)
fi
"${probe[@]}" "$(dirname "$0")/test_proc_readonly.py"
timeout 30 cortex-chromium test
