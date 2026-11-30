#!/usr/bin/env bash
# mayhem/build.sh — astrometry.net: sanitized core static libs + libFuzzer harnesses (in tree), and
# the upstream CuTest runner util/test (suites listed in mayhem/tests.list) built with NORMAL flags in a separate copy, mayhem/build-tests/.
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

# Upstream's hand-written makefiles (util/makefile.common): OPTIMIZE=custom drops its -O3
# -fomit-frame-pointer, ARCH_FLAGS= drops -march=native (non-portable), ASSERT= keeps asserts ON.
# SanCov (-fsanitize=fuzzer-no-link) goes on the library unconditionally so the fuzzed code has edges.
LIBFLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link"
MK=(OPTIMIZE=custom ARCH_FLAGS= ASSERT= CC="$CC")
# Flags go through the ENVIRONMENT (makefile.common folds $CFLAGS/$LDFLAGS into CFLAGS_DEF); a
# command-line CFLAGS= would override the makefiles' own `CFLAGS +=` include paths.
build_libs() {  # $1 = CFLAGS ; run in the current directory (a full source tree)
  CFLAGS="$1" LDFLAGS="$1" make -j"$MAYHEM_JOBS" -C util libanbase.a libanutils.a libanfiles.a "${MK[@]}"
  CFLAGS="$1" LDFLAGS="$1" make -j"$MAYHEM_JOBS" -C qfits-an "${MK[@]}"
  CFLAGS="$1" LDFLAGS="$1" make -j"$MAYHEM_JOBS" -C gsl-an "${MK[@]}"
  CFLAGS="$1" LDFLAGS="$1" make -j"$MAYHEM_JOBS" -C libkd libkd.a "${MK[@]}"
  CFLAGS="$1" LDFLAGS="$1" make -j"$MAYHEM_JOBS" -C solver libastrometry.a "${MK[@]}"
  CFLAGS="$1" LDFLAGS="$1" make -j"$MAYHEM_JOBS" -C catalogs libcatalogs.a "${MK[@]}"
}

# 1) Oracle tree first (copied from the pristine source, no objects), normal flags.
#    A copy keeps its objects apart from the sanitized in-tree build.
rm -rf mayhem/build-tests
mkdir -p mayhem/build-tests
tar -C "$SRC" --exclude=./.git --exclude=./mayhem --exclude='*.o' --exclude='*.a' --exclude='*.dep' \
    --exclude='./include/astrometry/os-features-config.h' --exclude='./util/makefile.os-features' \
    --exclude='./util/test' --exclude='./util/test.c' --exclude='./util/test_*-main.c' -cf - . \
  | tar -C mayhem/build-tests -xf -
( cd mayhem/build-tests && build_libs "-O2 $COVERAGE_FLAGS" \
  && CFLAGS="-O2 $COVERAGE_FLAGS" LDFLAGS="$COVERAGE_FLAGS" make -j"$MAYHEM_JOBS" -C util test \
       ALL_TEST_FILES="$(cat "$SRC/mayhem/tests.list")" OPTIMIZE=custom ARCH_FLAGS= CC="$CC" )
test -x mayhem/build-tests/util/test

# 2) Sanitized in-tree libs.
build_libs "$LIBFLAGS"

# 3) Harnesses: libFuzzer binary + standalone reproducer each.
LIBS=(solver/libastrometry.a catalogs/libcatalogs.a util/libanfiles.a libkd/libkd.a util/libanutils.a
      util/libanbase.a qfits-an/libqfits.a gsl-an/libgsl-an.a)
INC=(-Iinclude -Iinclude/astrometry -D_GNU_SOURCE -D_FILE_OFFSET_BITS=64)
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o mayhem/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o mayhem/standalone_main.o
for h in mayhem/harnesses/fuzz_*.c; do
  n=$(basename "$h" .c)
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $LIB_FUZZING_ENGINE "${INC[@]}" "$h" mayhem/lsan_off.o \
      "${LIBS[@]}" -lm -lpthread -o "/mayhem/$n"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link "${INC[@]}" "$h" mayhem/standalone_main.o \
      mayhem/lsan_off.o "${LIBS[@]}" -lm -lpthread -o "/mayhem/$n-standalone"
done
echo "built: $(ls /mayhem/fuzz_* | tr '\n' ' ')"
