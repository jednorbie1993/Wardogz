#!/bin/sh
# Linux logic tests only. Run inside an isolated temporary directory, never beside a live save.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
FLAGS="-std=c11 -Wall -Wextra -g -fsanitize=address,undefined"
gcc $FLAGS -I"$ROOT/tests/compat" -I"$ROOT" -Dmain=wardogzMain -c "$ROOT/main.c" -o "$WORK/main.o"
gcc $FLAGS -I"$ROOT/tests/compat" -I"$ROOT" "$ROOT/tests/test_expansion.c" \
    "$ROOT/arena/"*.c "$ROOT/enemies/"*.c "$ROOT/stages/"*.c "$ROOT/dialogue/"*.c \
    "$ROOT/sparring/"*.c "$ROOT/sparring/characters/"*.c \
    "$ROOT/battle.c" "$ROOT/console.c" "$ROOT/credit.c" "$ROOT/dog.c" "$ROOT/intro.c" \
    "$ROOT/menu_shortcuts.c" "$ROOT/replay_system.c" "$ROOT/rpg.c" "$ROOT/save.c" \
    "$ROOT/skill.c" "$ROOT/stat.c" "$ROOT/tutorial.c" "$WORK/main.o" -o "$WORK/test"
# Harmless substitute for the Windows screen-clear command in this test environment.
printf '#!/bin/sh\nexit 0\n' > "$WORK/cls"
chmod +x "$WORK/cls"
cd "$WORK"
PATH="$WORK:$PATH" ASAN_OPTIONS=detect_leaks=0 ./test
