#!/usr/bin/env bash
# Keep the ALSA interposer out of the user's shell and unrelated programs.
set -euo pipefail
dir="$HOME/.local/share/cortex-midi"
src=/usr/local/share/cortex-midi/cortex-midi.c
mkdir -p "$dir"
usage() {
    echo "Usage: cortex-midi setup | build | status | list | monitor ID:PORT | run [--port ID:PORT] PROGRAM [ARGS...]" >&2
    exit 2
}
build() (
    cd "$dir"
    tmp=$(mktemp -d "$dir/build.XXXXXX")
    trap 'rm -rf -- "$tmp"' EXIT
    flags=(-O2 -Wall -Werror -I"$dir/sdk/usr/include")
    cc "${flags[@]}" -fPIC -shared "$src" -o "$tmp/midi.so" -lasound -l:libfluidsynth.so.3
    cc "${flags[@]}" -DMIDI_CLI "$src" -o "$tmp/ports"
    mv "$tmp/ports" "$tmp/midi.so" "$dir/"
)
case "${1:-}" in
    setup)
        cortex-audio status >/dev/null || cortex-audio setup
        sudo apt-get install -y --no-install-recommends build-essential libasound2-dev libfluidsynth3 timgm6mb-soundfont
        # Only the headers are needed. Avoid pulling in desktop development packages.
        (cd "$dir"; apt-get download libfluidsynth-dev; dpkg-deb -x libfluidsynth-dev_*.deb sdk)
        build
        ;;
    build) build ;;
    status)
        if [[ -r "$dir/midi.so" ]]; then echo "MIDI shim installed"; else echo "Run cortex-midi setup"; fi
        cortex-audio status || true
        if [[ -S /tmp/.cortex-desktop/midi.sock ]]; then echo "Android MIDI socket present"; else echo "Software synth only"; fi
        ;;
    list) exec "$dir/ports" ;;
    monitor)
        [[ ${2:-} =~ ^[0-9]+:[0-9]+$ ]] || usage
        exec "$dir/ports" "$2" ;;
    run)
        shift
        [[ -r "$dir/midi.so" ]] || { echo "Run cortex-midi setup first" >&2; exit 1; }
        unset CORTEX_MIDI_PORT
        if [[ ${1:-} == --port ]]; then
            [[ ${2:-} =~ ^[0-9]+:[0-9]+$ ]] || usage
            export CORTEX_MIDI_PORT="$2"
            shift 2
        else
            cortex-audio ensure
            export PULSE_SERVER="${PULSE_SERVER:-unix:/tmp/.cortex-desktop/pulse.sock}"
        fi
        (( $# )) || usage
        export LD_PRELOAD="$dir/midi.so${LD_PRELOAD:+:$LD_PRELOAD}"
        exec "$@" ;;
    *) usage ;;
esac
