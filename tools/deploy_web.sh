#!/usr/bin/env bash
# Builds the web app, tests it and copies it to the server.
#
#    tools/deploy_web.sh              deploy
#    tools/deploy_web.sh --dry-run    build and test, and only list what would be copied
#
# Where to is said by deploy.conf in the root of the repository, which git ignores:
#
#    TARGET=user@host:/var/www/folder
#    URL=https://example.com
set -euo pipefail
cd "$(dirname "$0")/.."

fail() {
    echo "deploy_web: $*" >&2
    exit 1
}

# Shows what a command says only if it fails.
run() {
    local output
    if ! output=$("$@" 2>&1); then
        echo "$output"
        fail "that failed, so nothing was copied"
    fi
}

dry_run=()
case "${1:-}" in
    "") ;;
    --dry-run) dry_run=(--dry-run) ;;
    *) fail "unknown option $1; there is only --dry-run" ;;
esac

[[ -f deploy.conf ]] || fail "deploy.conf is missing; the top of this script says what is in it"
# shellcheck source=/dev/null
source ./deploy.conf
[[ -n "${TARGET:-}" && -n "${URL:-}" ]] || fail "deploy.conf has to set TARGET and URL"

if ! command -v emcmake > /dev/null; then
    emsdk="$HOME/.local/share/emsdk/emsdk_env.sh"
    [[ -f "$emsdk" ]] || fail "Emscripten was not found"
    set +u
    # shellcheck source=/dev/null
    source "$emsdk" > /dev/null 2>&1
    set -u
fi

echo "Building"
[[ -f build-web/CMakeCache.txt ]] || run emcmake cmake -S . -B build-web
run cmake --build build-web -j

echo "Testing"
run ctest --test-dir build-web -j2 --output-on-failure

# Only what differs is copied, and all of it is put in place at the end, so that
# nobody is served half of an update. Everyone may read it: the web server does.
echo "Copying to $TARGET"
rsync -rpc "${dry_run[@]}" --chmod=D755,F644 --delay-updates --out-format='   %n' \
    --exclude='CMakeFiles' --exclude='*.cmake' --exclude='Makefile' \
    build-web/web/ "${TARGET%/}/"
if [[ ${#dry_run[@]} -gt 0 ]]; then
    echo "Dry run: nothing was copied"
    exit
fi

for file in index.html app.js flashcard.js flashcard.wasm; do
    page=${file#index.html} # which some servers only serve as the folder
    curl -fsS --max-time 20 "${URL%/}/$page" | cmp -s - "build-web/web/$file" ||
        fail "$URL does not serve the new $file"
done
echo "Live at $URL"
