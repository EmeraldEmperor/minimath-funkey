#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"
SDK="${1:-${FUNKEY_SDK:-}}"
if [[ -z "$SDK" || ! -f "$SDK/environment-setup" ]]; then echo "Usage: bash build.sh /absolute/path/to/FunKey-sdk-2.3.0"; exit 1; fi
SDK=$(cd "$SDK" && pwd)
# shellcheck disable=SC1090
source "$SDK/environment-setup"
mkdir -p build/stage
# CC provided by SDK may include CPU flags, so word splitting is intentional.
$CC ${CFLAGS:-} -std=c99 -O2 -Wall -Wextra ui.c engine.c -o build/stage/minimath -lSDL -lm ${LDFLAGS:-}
cp minimath.png minimath.funkey-s.desktop build/stage/
chmod +x build/stage/minimath
rm -f build/MiniMath_funkey-s.opk
mksquashfs build/stage build/MiniMath_funkey-s.opk -all-root -noappend -comp gzip -no-xattrs -processors 1
file build/stage/minimath build/MiniMath_funkey-s.opk
printf '\nOutput: %s/build/MiniMath_funkey-s.opk\n' "$PWD"
