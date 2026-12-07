#!/usr/bin/env bash
# mayhem/build.sh — build Open-PS2-Loader's host-buildable parsers as libFuzzer harnesses + the test tools.
#
# OPL itself cross-compiles to MIPS for the PS2 (PS2SDK/gsKit), which cannot be fuzzed, so this does not run
# the top-level Makefile. It compiles the upstream sources that run off-console straight with host clang:
#   fuzz_zso      modules/isofs/zso.c + lz4.c via src/zso.c's real read_raw_data (ZSO image reader)
#   fuzz_isofs    modules/isofs/isofs.c  (IOP "iso:" driver over raw ISO / ZSO; IOP services in mayhem/harnesses/iop_stub)
#   fuzz_iso2opl  pc/iso2opl/src/{iso2opl,isofs}.c  (ISO9660 + SYSTEM.CNF; main renamed; isofs.c #included by the harness)
#   fuzz_opl2iso  pc/opl2iso/src/opl2iso.c  (ul.cfg game list; main renamed)
#   fuzz_ps2cnf   src/ps2cnf.c  (SYSTEM.CNF boot-file parser)
#   fuzz_config   src/config.c + util.c  (OPL .cfg config files)
#   fuzz_cheats   src/cheatman.c + cheatconfig.c  (.cht cheat files)
#   fuzz_supportbase src/supportbase.c sbReadList  (USBExtreme ul.cfg game list)
# The src/ files include PS2SDK headers; mayhem/harnesses/ps2sdk_stub/ supplies empty/minimal host versions and
# link stubs for GUI/HDD/network globals those files reference but the parsers never reach.
# Every upstream file is compiled with $SANITIZER_FLAGS $DEBUG_FLAGS. Outputs go to mayhem/out/ (gitignored).
# The test tools (iso2opl, opl2iso, zso_dump, ps2cnf_get, cfg_dump, cht_dump, sb_dump) are built with normal flags into mayhem/out/test/.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
cd "$SRC"

OUT="$SRC/mayhem/out"
OBJ="$OUT/obj"
H="$SRC/mayhem/harnesses"
mkdir -p "$OUT" "$OBJ" "$OUT/test"

PCFLAGS="-std=gnu99 -D_FILE_OFFSET_BITS=64 -D_LARGEFILE64_SOURCE -w"
ZSOINC="-I$H/shim -I$SRC/modules/isofs"
FFLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS"
# SanCov on every fuzzed object (project + harness), so libFuzzer/Mayhem see edges in upstream code.
COVFLAGS="-fsanitize=fuzzer-no-link"

cc_obj() { # <out.o> <flags...> <src>
  local o="$1"; shift
  $CC $FFLAGS $COVFLAGS "$@" -c -o "$o"
}

# lsan_off: leak detection off at build time (ASan/UBSan stay on)
$CXX $FFLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OBJ/lsan_off.o"
$CC $FFLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OBJ/standalone_main.o"

# project objects (sanitized)
cc_obj "$OBJ/zso.o"      $ZSOINC -w "$SRC/modules/isofs/zso.c"
cc_obj "$OBJ/lz4.o"      $ZSOINC -w "$SRC/modules/isofs/lz4.c"
cc_obj "$OBJ/iso2opl.o"  $PCFLAGS -Dmain=iso2opl_main -I"$SRC/pc/iso2opl/src" "$SRC/pc/iso2opl/src/iso2opl.c"
cc_obj "$OBJ/opl2iso.o"  $PCFLAGS -Dmain=opl2iso_main -I"$SRC/pc/opl2iso/src" "$SRC/pc/opl2iso/src/opl2iso.c"
cc_obj "$OBJ/ps2cnf.o"   -w -I"$SRC/include" "$SRC/src/ps2cnf.c"
cc_obj "$OBJ/isofs_iop.o" -w -D_start=isofs_start -I$H/iop_stub $ZSOINC "$SRC/modules/isofs/isofs.c"
# src/ (EE frontend) parsers: host build against empty PS2SDK headers + link stubs for unreached GUI/HDD globals
OPLINC="-D_LARGEFILE64_SOURCE -I$SRC -I$SRC/include -I$H/ps2sdk_stub"
OPLSRC="config util cheatman cheatconfig zso supportbase"
for f in $OPLSRC; do cc_obj "$OBJ/opl_$f.o" -w $OPLINC "$SRC/src/$f.c"; done
cc_obj "$OBJ/opl_stubs.o" -w $OPLINC "$H/ps2sdk_stub/opl_stubs.c"
OPLOBJ="$OBJ/opl_config.o $OBJ/opl_util.o $OBJ/opl_cheatman.o $OBJ/opl_cheatconfig.o $OBJ/opl_zso.o $OBJ/lz4.o $OBJ/opl_stubs.o"

link() { # <name> <harness.c> <inc flags> <objs...>
  local name="$1" h="$2" inc="$3"; shift 3
  $CC $FFLAGS $COVFLAGS $inc -c "$h" -o "$OBJ/$name.o"
  $CXX $FFLAGS $LIB_FUZZING_ENGINE "$OBJ/$name.o" "$@" "$OBJ/lsan_off.o" -o "$OUT/$name"
  $CXX $FFLAGS $COVFLAGS "$OBJ/standalone_main.o" "$OBJ/$name.o" "$@" "$OBJ/lsan_off.o" -o "$OUT/$name-standalone"
}
link fuzz_zso     "$H/fuzz_zso.c"     "$ZSOINC"                          "$OBJ/opl_zso.o" "$OBJ/lz4.o" "$OBJ/opl_stubs.o"
# fuzz_iso2opl #includes pc/iso2opl/src/isofs.c (unity build) so it can reset that file's static state per input
link fuzz_iso2opl "$H/fuzz_iso2opl.c" "$PCFLAGS -I$SRC/pc/iso2opl/src"   "$OBJ/iso2opl.o"
link fuzz_opl2iso "$H/fuzz_opl2iso.c" "-I$SRC/pc/opl2iso/src"            "$OBJ/opl2iso.o"
link fuzz_isofs   "$H/fuzz_isofs.c"   "-I$H/iop_stub $ZSOINC"            "$OBJ/isofs_iop.o" "$OBJ/zso.o" "$OBJ/lz4.o"
link fuzz_ps2cnf  "$H/fuzz_ps2cnf.c"  "-I$SRC/include"                   "$OBJ/ps2cnf.o"
link fuzz_config  "$H/fuzz_config.c"  "-w $OPLINC"                       $OPLOBJ
link fuzz_cheats  "$H/fuzz_cheats.c"  "-w $OPLINC"                       $OPLOBJ
link fuzz_supportbase "$H/fuzz_supportbase.c" "-w $OPLINC"                $OPLOBJ "$OBJ/opl_supportbase.o" "$OBJ/ps2cnf.o"

# test tools: the project's own CLIs + two thin drivers, NORMAL flags (no sanitizers)
T="$OUT/test"
$CC -O1 $COVERAGE_FLAGS $PCFLAGS -o "$T/iso2opl" "$SRC/pc/iso2opl/src/iso2opl.c" "$SRC/pc/iso2opl/src/isofs.c"
$CC -O1 $COVERAGE_FLAGS $PCFLAGS -o "$T/opl2iso" "$SRC/pc/opl2iso/src/opl2iso.c"
$CC -O1 $COVERAGE_FLAGS -w $ZSOINC -o "$T/zso_dump" "$H/zso_dump.c" "$SRC/modules/isofs/zso.c" "$SRC/modules/isofs/lz4.c"
$CC -O1 $COVERAGE_FLAGS -w -I"$SRC/include" -o "$T/ps2cnf_get" "$H/ps2cnf_get.c" "$SRC/src/ps2cnf.c"
OPLT="$SRC/modules/isofs/lz4.c"; for f in config util cheatman cheatconfig zso; do OPLT="$OPLT $SRC/src/$f.c"; done
$CC -O1 $COVERAGE_FLAGS -w $OPLINC -o "$T/cfg_dump" "$H/cfg_dump.c" $OPLT "$H/ps2sdk_stub/opl_stubs.c"
$CC -O1 $COVERAGE_FLAGS -w $OPLINC -o "$T/cht_dump" "$H/cht_dump.c" $OPLT "$H/ps2sdk_stub/opl_stubs.c"
$CC -O1 $COVERAGE_FLAGS -w $OPLINC -o "$T/sb_dump" "$H/sb_dump.c" $OPLT "$SRC/src/supportbase.c" "$SRC/src/ps2cnf.c" "$H/ps2sdk_stub/opl_stubs.c"
echo "build.sh: done"
