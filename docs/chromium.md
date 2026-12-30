# Headless Chromium in Cortex

On ARM64 Ubuntu 26.04, run the following inside a build that includes the updated hook.

```sh
cortex-chromium install
cortex-chromium version
cortex-chromium test
```

On an older ARM64 Cortex release, run `bash scripts/install-chromium.sh` from the root of this checkout or the extracted installer bundle. It compiles the updated Cortex hook for the launcher only. It leaves the APK, the system hook, the URL-opening chromium command and your shell startup files alone. The launcher uses the private hook whenever it exists, including after an APK upgrade. Remove that private copy after upgrading to a build with the fix.

The installer uses apt for dependencies and downloads Google's Linux ARM64 Chrome Headless Shell 161.0.8219.4. It checks the pinned SHA-256 before extracting into `~/.local/share/cortex-chromium`. Repeating the install reuses the version already present. This is a pinned test browser with no automatic security updates.

## Local testing

`cortex-chromium run` forwards Chrome arguments and keeps normal Chromium sandbox defaults. Some Android kernels do not support the Linux browser sandbox. The built-in test explicitly uses --no-sandbox with a temporary profile and a hardcoded data URL. Use it only for trusted local tests. Do not browse untrusted content or expose a debugging port. Android's application sandbox does not isolate browser code from your Cortex files.

For a regression check, run `bash tests/scripts/test_chromium.sh`. It checks status and auxv descriptor modes, inheritance, reading, positional reads and rejected writes before running the JavaScript test.

## Why the hook changed

Cortex generates snapshots of process status and auxiliary vectors. Android can prevent reopening a memfd read-only. Sealing it still leaves O_RDWR in F_GETFL, which triggers a Chromium assertion. Cortex now tries an unnamed file in its private temporary directory when the memfd path fails. Only the reopened read-only descriptor is returned. If neither method works the caller retains the original proc descriptor.
