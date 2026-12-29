<p align="center">
  <img src="docs/icon.png" width="96" alt="Cortex Terminal icon" />
</p>

<h1 align="center">Cortex Terminal</h1>

<p align="center">
  <b>Real Ubuntu on your Android phone. No root needed.</b>
</p>

<p align="center">
  <a href="https://github.com/ssfuisu/cortex/releases/latest"><img src="https://img.shields.io/github/v/release/ssfuisu/cortex?style=for-the-badge&color=89b4fa&labelColor=1e1e2e" alt="Latest release" /></a>
  <a href="https://github.com/ssfuisu/cortex/releases"><img src="https://img.shields.io/github/downloads/ssfuisu/cortex/total?style=for-the-badge&color=a6e3a1&labelColor=1e1e2e" alt="Downloads" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-f9e2af?style=for-the-badge&labelColor=1e1e2e" alt="Apache 2.0" /></a>
</p>

<p align="center">
  <img src="docs/screenshots/cortex-neofetch.jpg" width="24%" alt="neofetch showing Ubuntu in Cortex" />
  <img src="docs/screenshots/cortex-keyboard.jpg" width="24%" alt="The terminal with tabs and extra keys" />
  <img src="docs/screenshots/cortex-api.jpg" width="24%" alt="cortex-api on the phone" />
  <img src="docs/screenshots/cortex-themes.jpg" width="24%" alt="Color themes" />
</p>

---

## What is Cortex?

Cortex is a terminal app for Android. It puts **Ubuntu 26.04** on your phone, so you can use the
same commands and programs as on a Linux computer.

- You install programs with `apt`, just like on Ubuntu.
- Programs run at the full speed of your phone.
- You do **not** need root. You do **not** need a computer.

## How is it different from other Linux apps?

Most apps that put Linux on a phone use a tool called **PRoot**. PRoot stands between every
program and Android and checks each thing the program does. That works, but it makes programs
slow.

**Cortex does not use PRoot.** It also does not use a virtual machine or an emulator. Ubuntu's
programs run directly on your phone's processor, like Android's own apps. A small library inside
Cortex only fixes the few things that are different on Android, such as where files are kept.
That is why programs start fast and run at almost the full speed of your phone.

So Cortex is not a plain Ubuntu terminal: it is real Ubuntu 26.04, made to run on Android
**without root, without PRoot and without a virtual machine**.

## Install

1. Download **`Cortex-arm64-v8a-signed.apk`** from the
   [latest release](https://github.com/ssfuisu/cortex/releases/latest).
   (Very old 32-bit phones: take `Cortex-armeabi-v7a-signed.apk` instead.)
2. Open the file on your phone and allow the install.
3. Open Cortex. The first start takes a minute while Ubuntu is set up.

You need **Android 7.0 or newer**.

## First steps

Type a command and press Enter. Some to try:

```bash
sudo apt update                 # get the list of programs
sudo apt install python3 git    # install programs
python3                         # start Python
cd /sdcard/Download             # your phone's Download folder
```

Want a desktop with windows and a web browser? Open the menu and tap **Desktop**.

## What can I do with it?

- Write code: Python, Node.js, C, C++, Rust, Go, Java
- Use `git` and work on your projects
- Run small servers and bots (nginx, Redis, a Telegram bot)
- Connect from your computer with SSH (`cortex-sshd`)
- Use your phone from scripts: notifications, clipboard, battery, vibration (`cortex-api`)

## Play MIDI on stock Cortex

You can use your phone speakers with the existing Cortex APK. Run these commands
in a Cortex Bash tab with Git installed. The installer uses Ubuntu's package
manager to install build tools, FluidSynth and a General MIDI soundfont.
It uses the Cortex audio bridge and leaves the Android app and Cargo binary intact.

```bash
git clone --depth 1 --filter=blob:none --no-checkout --branch feature/android-midi https://github.com/davehorner/cortex.git cortex-midi-src
cd cortex-midi-src
git checkout HEAD -- scripts/install-midi.sh app/src/main/assets/scripts/cortex-midi.c app/src/main/assets/scripts/cortex-midi.sh
bash scripts/install-midi.sh
```

If you already have [the standalone installer](scripts/install-midi.sh), you can
also run it by itself with `bash install-midi.sh`. It fetches the two source
files from this fork using Git.

For the Cargo player, install Rust and Cargo first if needed. Skip the first
command if you already have e_midi installed.

```bash
cargo install e_midi --version 0.5.3
cortex-midi enable e_midi
source ~/.local/share/cortex-midi/emidi.bash
e_midi list
e_midi
```

New Bash tabs load the shortcut automatically. Run `e_midi` without `sudo`
because sudo bypasses the shell function.

### Play a MIDI file with aplaymidi

Install the optional clients inside Cortex. The first package provides
`aplaymidi`. The other two provide Python Mido and its RtMidi backend.

```bash
sudo apt-get install --no-install-recommends alsa-utils python3-mido python3-rtmidi
cortex-midi run aplaymidi -l
```

Look for **Cortex FluidSynth** at port `128:0`. Replace `example.mid` with the
path to your MIDI file.

```bash
cortex-midi run aplaymidi -p 128:0 example.mid
```

### Play a test note with Python Mido

Start Python through the launcher.

```bash
cortex-midi run python3
```

Paste this example into Python and press Enter on a blank line after the
last statement. It lists the outputs and plays A4 for one second.

```python
import mido
import time

print(mido.get_output_names())

with mido.open_output() as port:
    port.send(mido.Message('note_on', note=69, velocity=80))
    time.sleep(1)
    port.send(mido.Message('note_off', note=69))
```

You can also save the example as `test_note.py` and run
`cortex-midi run python3 test_note.py`.

### How the ALSA compatibility layer works

On the test phone, Android had no `/dev/snd/seq`. The launcher loads a
compatibility library (shim) for the selected program. It translates ALSA
sequencer output into FluidSynth audio and sends it through PulseAudio to
Cortex's Android audio bridge. All three clients ran without source changes.

- **aplaymidi** uses one synchronous MIDI 1.0 queue. The shim plays events
  in absolute tick order and handles pulses per quarter note (PPQ) and tempo
  changes.
- **Mido and RtMidi** probe both input and output during device discovery.
  The shim accepts duplex initialization and reports an empty input list.
  The launcher defaults `MIDO_BACKEND` to `mido.backends.rtmidi/LINUX_ALSA`
  so RtMidi avoids falling back to JACK. An explicit backend setting takes
  precedence.
- **e_midi** uses direct MIDI events through Rust's `midir` library.

**ALSA MIDI input is unsupported.** The shim also lacks relative and
real-time timestamps, MIDI 2.0 UMP and routing between clients. Keep it
scoped to tested applications with `cortex-midi run`. Loading it globally
can crash programs that call unsupported ALSA functions. Android hardware
MIDI access requires the fork's APK. See [MIDI setup and hardware ports](docs/midi.md).

### Verified playback on a Moto G 5G (2024)

These tests sent a single note to an isolated, silent PulseAudio sink
on stock Cortex 1.40.2. Each test measured nonzero PCM samples. The peaks
show that the software produced audio. They do not measure speaker volume.

| Client | MIDI output | Measured PCM peak |
| --- | --- | ---: |
| aplaymidi (alsa-utils 1.2.15.2) | Passed | 475 |
| Python Mido 1.3.3 with python-rtmidi 1.5.8 | Passed | 475 |
| e_midi 0.5.3 | Passed | 302 |

To repeat the regression tests, run these commands in the Cortex repository
inside Ubuntu after installing all three clients. The checkout command
retrieves the tests omitted by the minimal installation above.

```bash
git checkout HEAD -- tests/device/midi-clients.py tests/device/midi-output.sh
python3 tests/device/midi-clients.py
bash tests/device/midi-output.sh
```

### Troubleshooting silent e_midi playback

If the port connects but playback is silent, check the terminal for
`PublishSubscribeOpenError(IsMarkedForDestruction)`. During testing, a
stale iceoryx2 service record for `e_midi_events_v011` stopped the player's
background thread. Both the old and updated shims showed the same failure.

Close all e_midi players and IPC clients. Before moving any record, verify
that no process is using the service. We backed up only the inactive record
identified by that exact service name in `/tmp/iceoryx2/services/`, then
restarted the player so it could recreate the record. Two consecutive
playback tests passed. Leave unrelated IPC records alone.

## Good to know

- **Is it safe?** Yes. Cortex is a normal app. It cannot change Android or other apps.
  Uninstalling it removes everything it installed.
- **Your phone's files** are in `/sdcard`, after you allow storage access.
  Be careful: commands can delete files there.
- **What does not work:** Docker, `systemd`, and anything that needs real root access to the
  phone's system.
- **`pip install` refuses?** That is Ubuntu's rule. Use `sudo apt install python3-NAME`
  or `python3 -m venv`.

## Help

- Found a problem? Go to **Settings > Send a bug report** in the app, then open an
  [issue](https://github.com/ssfuisu/cortex/issues) and attach the file.
- Questions: [Telegram](https://t.me/ratzgn)
- How it works inside, in detail: [technical README](docs/TECHNICAL.md)
- Cortex's runtime in your own app, with your own root file system: [docs/embedding.md](docs/embedding.md)
- What changed in each version: [CHANGELOG](CHANGELOG.md)

---

<p align="center">
  Apache License 2.0
</p>
