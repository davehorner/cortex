#!/usr/bin/env bash
set -euo pipefail
version=161.0.8219.4
dir="$HOME/.local/share/cortex-chromium"
exe="$dir/$version/chrome-headless-shell-linux-arm64/chrome-headless-shell"
hook="$dir/libcortex-hook.so"
install_browser() {
    [[ $(uname -m) == aarch64 ]] || { echo 'Chrome Headless Shell requires ARM64.' >&2; exit 1; }
    if [[ -x "$exe" ]]; then echo "Already installed: $exe"; return; fi
    sudo apt-get install -y --no-install-recommends python3 ca-certificates libnss3 libatk-bridge2.0-0t64 libasound2t64 libxcomposite1 libxdamage1 libxfixes3 libxrandr2 libgbm1 libxkbcommon0 libpango-1.0-0 libcairo2 libcups2t64 fonts-liberation
    mkdir -p "$dir"
    python3 - "$dir" "$version" <<'PY'
import hashlib, pathlib, sys, tempfile, urllib.request, zipfile
root, version = pathlib.Path(sys.argv[1]), sys.argv[2]
name = 'chrome-headless-shell-linux-arm64'
url = f'https://storage.googleapis.com/chrome-for-testing-public/{version}/linux-arm64/{name}.zip'
with tempfile.TemporaryDirectory(dir=root) as tmp:
    archive = pathlib.Path(tmp) / 'chrome.zip'
    urllib.request.urlretrieve(url, archive)
    with archive.open('rb') as f:
        if hashlib.file_digest(f, 'sha256').hexdigest() != '92677b97e77ff53aea4b4711b03521179adb880d199b90ba0b838e17273ec5e9':
            sys.exit('Chrome download checksum mismatch')
    stage = pathlib.Path(tmp) / 'stage'
    with zipfile.ZipFile(archive) as z:
        z.extractall(stage)
    (stage / name / 'chrome-headless-shell').chmod(0o755)
    stage.rename(root / version)
PY
    echo "Installed $exe"
}
launch() {
    [[ -x "$exe" ]] || { echo 'Run cortex-chromium install first.' >&2; exit 1; }
    if [[ -f "$hook" ]]; then
        # Older APKs preload their own hook first. Start the Cortex glibc
        # loader explicitly so the browser gets only the updated hook.
        LD_PRELOAD="$hook" exec "$CORTEX_ROOT/usr/lib/aarch64-linux-gnu/ld-linux-aarch64.so.1" \
            "$CORTEX_ROOT/usr/bin/bash" -c 'exec "$@"' _ "$exe" "$@"
    fi
    exec "$exe" "$@"
}
case ${1:-help} in
    install) install_browser ;;
    version) launch --version ;;
    run) shift; launch --disable-dev-shm-usage --disable-gpu "$@" ;;
    test)
        profile=$(mktemp -d)
        trap 'rm -rf -- "$profile"' EXIT
        result=$(launch --no-sandbox --disable-dev-shm-usage --disable-gpu --disable-background-networking \
            --host-resolver-rules='MAP * ~NOTFOUND' --user-data-dir="$profile" --dump-dom \
            'data:text/html,<body><script>document.body.textContent=6*7</script>')
        grep -q '<body>42</body>' <<<"$result"
        echo 'Chromium JavaScript OK' ;;
    *) echo 'Usage: cortex-chromium install | version | test | run [Chrome flags and URL]'
       echo 'test runs a built-in local page without the Chromium sandbox.'
       [[ ${1:-help} == help ]] ;;
esac
