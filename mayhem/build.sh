#!/usr/bin/env bash
#
# mayhem/build.sh — build the mlpack fuzz harnesses and the known-answer selftest.
#
# mlpack is header-only (C++17): the "project" is compiled into each harness TU, so compiling the
# harnesses with $SANITIZER_FLAGS instruments mlpack itself (and its bundled stb_image / dr_wav /
# dr_mp3). Dependencies come from pinned apt packages baked into the image (Armadillo, ensmallen,
# cereal, zlib) — no network access, so the build re-runs air-gapped. Outputs go to build-mayhem/
# (gitignored by upstream's `build*/`), rebuilt from scratch on every run (idempotent).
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
OUT="$SRC/build-mayhem"
mkdir -p "$OUT/obj"

CXXSTD="-std=c++17 -I$SRC/src"
LIBS="-larmadillo -lz -lpthread -lm"

TARGETS="fuzz_load_csv fuzz_load_categorical fuzz_load_arff fuzz_load_image fuzz_load_wav
  fuzz_load_mp3 fuzz_load_sparse fuzz_load_autodetect fuzz_load_gz fuzz_trees
  fuzz_model_json fuzz_model_ffn fuzz_model_xml fuzz_model_bin fuzz_string_encoding"

# Compile-only engine flag: the libFuzzer sancov instrumentation without linking its main(), so
# one object links into both the fuzzer and the standalone reproducer.
NOLINK=""
case " $LIB_FUZZING_ENGINE " in *-fsanitize=fuzzer*) NOLINK="-fsanitize=fuzzer-no-link" ;; esac

$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/obj/standalone_main.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/obj/lsan_off.o"

# UBSan relaxation (docs/rules/c.md): rapidjson (used by cereal's JSON archive) does
# `stack_ + n` arithmetic on a null stack on every document, which UBSan's pointer-overflow check
# reports on the very first input, leaving the JSON model targets unfuzzable. Only that check, only
# those targets (cereal JSON); ASan and every other UBSan check stay halting.
extra_flags() {
  case "$1" in
    fuzz_model_json|fuzz_model_ffn) [ -z "$SANITIZER_FLAGS" ] || echo "-fno-sanitize=pointer-overflow" ;;
  esac
}

build_one() {
  local t="$1"
  $CXX $CXXSTD -O1 $SANITIZER_FLAGS $(extra_flags "$t") $DEBUG_FLAGS $NOLINK \
    -c "$SRC/mayhem/harnesses/$t.cpp" -o "$OUT/obj/$t.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/obj/$t.o" "$OUT/obj/lsan_off.o" \
    $LIBS -o "$OUT/$t"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$OUT/obj/$t.o" "$OUT/obj/standalone_main.o" \
    "$OUT/obj/lsan_off.o" $LIBS -o "$OUT/$t-standalone"
}

# The known-answer selftest (run by mayhem/test.sh): NORMAL flags, no sanitizers.
build_selftest() {
  $CXX $CXXSTD -O1 $COVERAGE_FLAGS "$SRC/mayhem/selftest.cpp" $LIBS -o "$OUT/mlpack_selftest"
}

pids=()
fail=0
run_bg() { "$@" & pids+=($!); }
running() { jobs -rp | wc -l; }
for t in $TARGETS; do
  while [ "$(running)" -ge "$MAYHEM_JOBS" ]; do sleep 1; done
  run_bg build_one "$t"
done
run_bg build_selftest
for p in "${pids[@]}"; do wait "$p" || fail=1; done
[ "$fail" -eq 0 ] || { echo "build.sh: a harness failed to build" >&2; exit 1; }

for t in $TARGETS mlpack_selftest; do test -x "$OUT/$t"; done
echo "build.sh: built $(echo $TARGETS | wc -w) harnesses + selftest into $OUT"
