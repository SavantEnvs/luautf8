#!/usr/bin/env bash
#
# mayhem/build.sh — build the luautf8 fuzz harnesses (sanitized lutf8lib.c linked in statically) and the
# test runner (normal flags). Runs in the commit image as `mayhem` in /mayhem; offline-safe: it only uses
# apt-installed Lua 5.4 headers/static lib and ICU, all baked into the image by mayhem/Dockerfile.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
H=mayhem/harnesses
LUA_INC=/usr/include/lua5.4
MULTIARCH=$(dpkg-architecture -qDEB_HOST_MULTIARCH)
LUA_A="/usr/lib/$MULTIARCH/liblua5.4.a"
# lutf8lib.c defines luaopen_utf8, as does Lua 5.4's own utf8 library: rename ours on the command line
RENAME=-Dluaopen_utf8=luaopen_lua_utf8

mkdir -p mayhem/build/fuzz mayhem/build/plain mayhem/build-tests

# 1) the project, sanitized, with DWARF 3. One object with coverage instrumentation for the libFuzzer
#    binaries, one without for the -standalone reproducers (no libFuzzer runtime to resolve sancov hooks).
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link $RENAME -I"$LUA_INC" -c lutf8lib.c -o mayhem/build/fuzz/lutf8lib.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $RENAME -I"$LUA_INC" -c lutf8lib.c -o mayhem/build/plain/lutf8lib.o
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o mayhem/build/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o mayhem/build/standalone_main.o

# 2) harnesses, each twice (fuzzer + standalone). Only the ICU-comparing ones link ICU.
for t in valid clean invalid normalize grapheme chars pattern text codes; do
  libs="-l:liblua5.4.a -lm -ldl"
  case "$t" in normalize|grapheme) libs="$libs -licuuc";; esac
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $LIB_FUZZING_ENGINE -I"$LUA_INC" -I"$H" \
      "$H/fuzz-$t.c" mayhem/build/fuzz/lutf8lib.o mayhem/build/lsan_off.o \
      -L"/usr/lib/$MULTIARCH" $libs -lstdc++ -o "/mayhem/fuzz-$t"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -I"$LUA_INC" -I"$H" \
      "$H/fuzz-$t.c" mayhem/build/standalone_main.o mayhem/build/plain/lutf8lib.o mayhem/build/lsan_off.o \
      -L"/usr/lib/$MULTIARCH" $libs -lstdc++ -o "/mayhem/fuzz-$t-standalone"
done

# 3) test runner: the project's NORMAL flags (no sanitizers) — test.sh only runs it
cc -O2 $COVERAGE_FLAGS $RENAME -I"$LUA_INC" mayhem/test-runner.c lutf8lib.c "$LUA_A" -lm -ldl \
   -o mayhem/build-tests/test-runner
