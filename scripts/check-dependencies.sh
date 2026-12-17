#!/bin/sh
set -eu

if ! command -v pkg-config >/dev/null 2>&1; then
    echo "ERROR: pkg-config (or pkgconf) is not installed." >&2
    exit 1
fi

check_module() {
    module="$1"
    if pkg-config --exists "$module"; then
        printf 'OK: %-18s %s\n' "$module" "$(pkg-config --modversion "$module")"
    else
        printf 'MISSING: %s\n' "$module" >&2
        return 1
    fi
}

failed=0
check_module "gtk+-3.0" || failed=1
check_module "gio-2.0" || failed=1

if pkg-config --exists "webkit2gtk-4.1"; then
    check_module "webkit2gtk-4.1" || failed=1
elif pkg-config --exists "webkit2gtk-4.0"; then
    check_module "webkit2gtk-4.0" || failed=1
else
    echo "MISSING: webkit2gtk-4.1 or webkit2gtk-4.0" >&2
    failed=1
fi

if command -v kiwix-serve >/dev/null 2>&1; then
    printf 'OK: kiwix-serve        %s\n' "$(command -v kiwix-serve)"
else
    echo "MISSING: kiwix-serve (install Kiwix tools)" >&2
    failed=1
fi

if [ "$failed" -ne 0 ]; then
    echo "One or more dependencies are missing." >&2
    exit 1
fi

echo "All required development modules and the runtime server were found."
