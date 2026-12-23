#!/bin/sh
set -e

# Build the C blog generator, and run it if asked.
#
#   ./run.sh debug|debug_asan|coverage|release [test [filter]]
#
# `lib.c` and the other shared files come from `LIBC_DIR`, by default the
# `vendor/pg_std` submodule (`git submodule update --init`). libcmark-gfm
# is built from `vendor/cmark-gfm` into `target/c/<mode>/`, once.
#
# Only the commands that do the work are echoed: each runs in a subshell with
# `set -x`, which leaves out the assignments.

usage() {
  echo "usage: $0 debug|debug_asan|coverage|release [test [filter]]" >&2
  exit 1
}

if [ $# -lt 1 ]; then
  usage
fi

MODE="$1"
shift
CMD="${1:-}"

CC="${CC:-clang}"
LIBC_DIR="${LIBC_DIR:-vendor/pg_std}"
CMARK_DIR="vendor/cmark-gfm"
OUT="target/c/$MODE"

# The same warning set as `pg_std`, minus unused functions: `lib.c` is a
# library of `static` functions and this program uses some of them.
#
# `_POSIX_C_SOURCE` for POSIX.1-2008 on glibc and musl, and `_DARWIN_C_SOURCE`
# to get the Darwin extensions back.
CFLAGS="-std=c99 -D_POSIX_C_SOURCE=200809L -D_DARWIN_C_SOURCE
-fpie -fno-omit-frame-pointer
-Wall -Wextra -Werror
-Wconversion -Wsign-conversion -Wshadow -Wundef -Wcast-align -Wwrite-strings
-Wstrict-prototypes -Wmissing-prototypes -Wmissing-declarations
-Wold-style-definition -Wredundant-decls -Wpointer-arith -Wvla
-Wswitch-enum -Wformat=2 -Wdouble-promotion -Wimplicit-fallthrough
-Wunused-macros -Wbad-function-cast -Winit-self -Walloca
-Wunreachable-code -Wfloat-equal -Wno-cast-function-type-mismatch
-Wno-unused-function -Wno-unknown-warning-option
-I$LIBC_DIR -Isrc -isystem $CMARK_DIR/src -isystem $CMARK_DIR/extensions"

# Third party code: its own standard, and no warnings.
CMARK_CFLAGS="-std=c11 -fpie -fno-omit-frame-pointer -w
-I$CMARK_DIR/src -I$CMARK_DIR/extensions"

# `-DNDEBUG` appears in no mode: the asserts stay, release included.
case "$MODE" in
debug)
  MODE_CFLAGS="-g -O0"
  ;;
debug_asan)
  MODE_CFLAGS="-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all"
  ;;
coverage)
  # Source-based coverage: run with LLVM_PROFILE_FILE set, then read the
  # profile with llvm-profdata and llvm-cov.
  MODE_CFLAGS="-g -O0 -fprofile-instr-generate -fcoverage-mapping"
  ;;
release)
  # The benchmarking flags.
  MODE_CFLAGS="-O2 -march=native -flto=full"
  ;;
*)
  echo "unknown mode: $MODE" >&2
  usage
  ;;
esac

case "$CMD" in
test)
  MODE_CFLAGS="$MODE_CFLAGS -DWITH_TESTS"
  ;;
"")
  ;;
*)
  usage
  ;;
esac

mkdir -p "$OUT/cmark"
LIB="$OUT/libcmark-gfm.a"
if [ ! -f "$LIB" ] || [ -n "$(find "$CMARK_DIR" -newer "$LIB" -name '*.[ch]' | head -n 1)" ]; then
  # Every source but `src/main.c`, the command line tool, which is not
  # vendored. Compiled in parallel.
  for f in "$CMARK_DIR"/src/*.c "$CMARK_DIR"/extensions/*.c; do
    obj="$OUT/cmark/$(echo "$f" | tr '/.' '__').o"
    (set -x; time "$CC" $CMARK_CFLAGS $MODE_CFLAGS -c "$f" -o "$obj") &
  done
  wait
  rm -f "$LIB"
  # With `-flto` the objects are LLVM bitcode, whose symbols GNU `ar` cannot
  # index without the LLVM plugin.
  AR="${AR:-$(command -v llvm-ar || echo ar)}"
  (set -x; "$AR" crs "$LIB" "$OUT"/cmark/*.o)
fi

BIN="$OUT/blog"
(set -x; time "$CC" $CFLAGS $MODE_CFLAGS -o "$BIN" src/main.c "$LIB" -lpthread)

if [ -n "$CMD" ]; then
  shift
  (set -x; "./$BIN" test "$@")
fi
