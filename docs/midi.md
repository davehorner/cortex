# MIDI playback in Cortex

For Ubuntu inside Cortex, run the following once. This installs PulseAudio if
necessary, the FluidSynth runtime, a General MIDI soundfont and build tools.
The shim is compiled inside Ubuntu for the device ABI. Rebuild it after updating
the source with `cortex-midi build`.

```sh
cortex-midi setup
cortex-midi status
cortex-midi list
cortex-midi run "$HOME/.cargo/bin/e_midi" list
cortex-midi run "$HOME/.cargo/bin/e_midi"
```

On stock Cortex run [the standalone installer](../scripts/install-midi.sh)
inside Ubuntu instead of the initial setup command. It performs setup for you.
It needs Git when the source files are absent.

For the default Cargo installation, run these commands as the Cortex user.

```bash
cortex-midi enable e_midi
source ~/.local/share/cortex-midi/emidi.bash
e_midi list
```

The source command is only needed in an already open Bash tab. The enable
command adds one line to ~/.bashrc, even if run repeatedly. Remove the line
that sources emidi.bash and start a new shell to undo it. Use the full path
to the binary to bypass the shim. Running sudo e_midi also bypasses it.

## Output choices

The default is FluidSynth with TimGM6mb and the existing Cortex PulseAudio
bridge. Set CORTEX_MIDI_SF2 to the absolute path of another installed SF2 file
to change sounds. This path also works on Cortex 1.40.2 without the Android
service if you install the script as /usr/local/bin/cortex-midi and its C source
as /usr/local/share/cortex-midi/cortex-midi.c before setup.

The fork adds a MIDI 1.0 socket in the app's own Ubuntu environment. Connect
a device recognized by Android, run `cortex-midi list`, then use the current
ID and port. OUT sends to a device input and IN monitors a device output.
The following numbers are examples. IDs may change after reconnecting.

```sh
cortex-midi run --port 7:0 "$HOME/.cargo/bin/e_midi"
cortex-midi monitor 7:1
```

The server checks the Android peer UID. Debug and release installations have
different UIDs and cannot share the socket. The socket at
/tmp/.cortex-desktop/midi.sock accepts one ASCII request per connection,
LIST, OUT id:port or IN id:port, followed by a newline. A zero status byte
precedes UTF-8 list lines or a raw MIDI byte stream. A nonzero byte or early
disconnect means the request failed. No timestamps or MIDI 2.0 packets.

## Compatibility limits and testing

Only use the LD_PRELOAD launcher with tested programs. It implements the
ALSA sequencer output calls used by e_midi 0.5.3 and midir, including device
enumeration, subscription and direct events. Do not preload it system-wide.
Other ALSA calls can pass the private handle to libasound and crash.
There is no kernel sequencer, ALSA input, scheduling or routing between
clients. Monitoring uses the Android socket directly.

Run `bash tests/device/midi-output.sh` in Ubuntu for a one-note test on an
isolated PulseAudio sink. The Android instrumentation class CortexMidiTest
checks list, rejection of invalid ports, cleanup and restart. Physical device
I/O needs a separate test with a connected MIDI device. Some Ubuntu builds
emit GLib and SDL3 startup diagnostics even when PulseAudio works. Check for a
successful connection and a nonzero PCM peak before diagnosing playback.
