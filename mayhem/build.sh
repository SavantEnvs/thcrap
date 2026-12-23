#!/usr/bin/env bash
#
# mayhem/build.sh — build thcrap's fuzz harnesses and its known-answer oracle.
#
# thcrap is a Windows-only game patcher (MSVC solution / mingw Makefile). The code that parses
# untrusted data (the binhack/breakpoint expression language, the patch JSON5 loader) is plain
# C++ over jansson, so it is compiled UNMODIFIED from the checkout on Linux, against a small shim
# (mayhem/shim, mayhem/stubs.cpp, mayhem/fake_teb.cpp) that stands in for <windows.h> and the few
# runtime symbols (logging, file access, the TEB) these files reference.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
JSON5PP_DIR=/opt/toolchains/deps/json5pp-c2bba38/src   # header-only; pinned in the Dockerfile
OUT="$SRC/mayhem/build"
mkdir -p "$OUT/fuzz" "$OUT/normal"

# thcrap sources the targets need, compiled unmodified.
SOURCES="thcrap/src/expression.cpp thcrap/src/util.cpp thcrap/src/jansson_ex.cpp"
# The tasofro CSV/TFCS patcher (and its pl/mediawiki text parsing) for fuzz_tfcs and the oracle.
TASOFRO="thcrap_tasofro/src/tfcs.cpp thcrap_tasofro/src/csv.cpp thcrap_tasofro/src/pl.cpp thcrap_tasofro/src/mediawiki.cpp"
# Shim and stand-ins from mayhem/.
SHIM="mayhem/stubs.cpp mayhem/fake_teb.cpp mayhem/stubs_tasofro.cpp"

# -D_M_X64 selects thcrap's x64 code paths. -fms-extensions: it uses __declspec/MS keywords.
# -fno-sanitize=alignment: the parser deliberately type-puns unaligned reads
# (*(uint32_t*)expr, valid on x86), which would flood UBSan; ASan and every other UBSan check stay on.
COMMON="-std=c++20 -w -fms-extensions -D_M_X64 -include algorithm -Imayhem/shim -iquote thcrap/src -iquote thcrap_tasofro/src -iquote . -I$JSON5PP_DIR"

compile() { # compile <dir> <flags> <src>...   (parallel; fails if any compile fails)
  local dir="$1" flags="$2" pids=() f p rc=0; shift 2
  for f in "$@"; do
    echo "$CXX $f"
    # shellcheck disable=SC2086
    $CXX $COMMON $flags -c "$f" -o "$dir/$(echo "$f" | tr / _).o" &
    pids+=($!)
    while [ "$(jobs -r | wc -l)" -ge "$MAYHEM_JOBS" ]; do sleep 0.1; done
  done
  for p in "${pids[@]}"; do wait "$p" || rc=1; done
  return $rc
}

# thcrap's Windows-ABI assembly for the address parser, plus the adapter that calls it from SysV code.
asm() { # asm <dir>
  $CC -c -x assembler-with-cpp -Dstr_to_addr_impl=thcrap_str_to_addr_impl thcrap/src/str_to_addr_64.asm -o "$1/str_to_addr_64.o"
  $CC -c mayhem/str_to_addr_sysv.S -o "$1/str_to_addr_sysv.o"
}

# ---- 1) sanitized fuzz build (project + shim + harness) -------------------------------------------
# -fsanitize=fuzzer-no-link puts SanCov coverage instrumentation into the project objects, not only
# the harness (otherwise Mayhem records 0 edges for everything but the harness TU).
FUZZ_FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -fno-sanitize=alignment -fsanitize=fuzzer-no-link"
compile "$OUT/fuzz" "$FUZZ_FLAGS" $SOURCES $TASOFRO $SHIM mayhem/lsan_off.cc
asm "$OUT/fuzz"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/fuzz/standalone_main.o"
for t in fuzz_expr fuzz_json5 fuzz_tfcs; do
  compile "$OUT/fuzz" "$FUZZ_FLAGS" mayhem/$t.cpp
  objs=$(ls "$OUT"/fuzz/*.o | grep -v -e '/mayhem_fuzz_' -e standalone_main)
  # --allow-multiple-definition: thcrap marks header inlines TH_EXPORT, which clang emits as
  # strong symbols in every translation unit; the definitions are identical.
  # shellcheck disable=SC2086
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE -Wl,--allow-multiple-definition $objs "$OUT/fuzz/mayhem_$t.cpp.o" -ljansson -lz -o "$SRC/$t"
  # shellcheck disable=SC2086
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS -Wl,--allow-multiple-definition $objs "$OUT/fuzz/mayhem_$t.cpp.o" "$OUT/fuzz/standalone_main.o" -ljansson -lz -o "$SRC/$t-standalone"
done

# ---- 2) known-answer oracle with the project's NORMAL flags (no sanitizers) ------------------------
NORMAL_FLAGS="-O1 $COVERAGE_FLAGS"
compile "$OUT/normal" "$NORMAL_FLAGS" $SOURCES $TASOFRO $SHIM mayhem/oracle.cpp
asm "$OUT/normal"
# shellcheck disable=SC2086
$CXX $NORMAL_FLAGS -Wl,--allow-multiple-definition "$OUT"/normal/*.o -ljansson -lz -o "$SRC/thcrap_oracle"
