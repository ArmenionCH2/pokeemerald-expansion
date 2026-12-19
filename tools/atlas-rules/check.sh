#!/bin/sh
# Run from the checkout root. No wildcard compilation or ROM mutation.
set -eu
id=${1:-}
case "$id" in
  trust|food|response|command|recovery|claim|travel|remember) ;;
  *) echo "Expected one package slug" >&2; exit 2 ;;
esac
base=tools/atlas-rules
out=build/atlas-rules/$id
mkdir -p "$out"
set -- -std=c99 -Wall -Wextra -Werror -pedantic -I"$base"
cc "$@" -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$base/$id/rule.c" "$base/$id/test.c" -o "$out/test"
"$out/test"
# Keep any cross-toolchain environment overrides away from host compilation.
(
  if ! command -v arm-none-eabi-gcc >/dev/null; then
    echo 'ARM toolchain missing from PATH' >&2; exit 2
  fi
  arm-none-eabi-gcc "$@" -Os -mcpu=arm7tdmi -mthumb -mthumb-interwork \
    -ffreestanding -fno-builtin -fstack-usage -c "$base/$id/rule.c" -o "$out/rule.o"
  arm-none-eabi-size "$out/rule.o"
  arm-none-eabi-nm -g "$out/rule.o"
  cat "$out/rule.su"
)
