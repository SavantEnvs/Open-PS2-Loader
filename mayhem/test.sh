#!/usr/bin/env bash
# mayhem/test.sh — known-answer tests over the tools build.sh produced (mayhem/out/test/). Upstream ships no
# test suite, so these drive the project's own code on committed fixtures (mayhem/tests/) and assert outputs:
#   1. iso2opl installs game.iso: ul.cfg matches the golden record byte-for-byte, the part file equals the ISO
#   2. opl2iso exports that install back: the rebuilt DVD/<id>.<name>.iso equals the original ISO
#   3. zso_dump decompresses game.zso (raw + LZ4 blocks) to exactly game.iso
#   4/5. ps2cnfGetBootFile returns the BOOT2 path of two SYSTEM.CNF variants
#   7. src/supportbase.c sbReadList reads the iso2opl-written ul.cfg back as the right game entry
#   6. src/config.c parses game.cfg: keys/values, int, #RRGGBB colour and DNAS disc ID match the golden dump
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

T="$SRC/mayhem/out/test"
F="$SRC/mayhem/tests"
for b in iso2opl opl2iso zso_dump ps2cnf_get cfg_dump sb_dump; do
  [ -x "$T/$b" ] || { echo "missing $T/$b — run mayhem/build.sh first" >&2; emit_ctrf known-answer 0 1; exit 1; }
done

pass=0; fail=0
check() { # <name> <command...>
  local name="$1"; shift
  if "$@"; then echo "PASS $name"; pass=$((pass+1)); else echo "FAIL $name"; fail=$((fail+1)); fi
}

W="$(mktemp -d "${TMPDIR:-/tmp}/opl-test.XXXXXX")"
trap 'rm -rf "$W"' EXIT

t_install() {
  mkdir -p "$W/usb" && (cd "$W/usb" && "$T/iso2opl" "$F/game.iso" . "My Game" DVD >/dev/null) &&
    cmp -s "$W/usb/ul.cfg" "$F/ul.cfg.golden" && cmp -s "$W/usb/ul.1C5EB8C8.SLUS_123.45.00" "$F/game.iso"
}
t_export() {
  mkdir -p "$W/exp/DVD" "$W/exp/CD" && cp "$F/ul.cfg.golden" "$W/exp/ul.cfg" && cp "$F/game.iso" "$W/exp/ul.1C5EB8C8.SLUS_123.45.00" &&
    (cd "$W/exp" && "$T/opl2iso" SLUS_123.45 >/dev/null) && cmp -s "$W/exp/DVD/SLUS_123.45.My Game.iso" "$F/game.iso"
}
t_zso() { "$T/zso_dump" "$F/game.zso" > "$W/dump.iso" && cmp -s "$W/dump.iso" "$F/game.iso"; }
t_cnf1() { [ "$("$T/ps2cnf_get" "$F/SYSTEM.CNF")" = '0 cdrom0:\SLUS_123.45;1' ]; }
t_cfg() { "$T/cfg_dump" "$F/game.cfg" > "$W/cfg.out" && cmp -s "$W/cfg.out" "$F/game.cfg.golden"; }
t_sb() { mkdir -p "$W/sb" && cp "$F/ul.cfg.golden" "$W/sb/ul.cfg" && [ "$("$T/sb_dump" "$W/sb/")" = "$(printf 'fsize=64 count=1\nSLUS_123.45|My Game|parts=1|media=0x14|format=0')" ]; }
t_cnf2() { [ "$("$T/ps2cnf_get" "$F/SYSTEM2.CNF")" = '0 cdrom0:\SCES_500.00;1' ]; }

check iso2opl_install t_install
check opl2iso_export  t_export
check zso_decompress  t_zso
check ps2cnf_boot2    t_cnf1
check ps2cnf_boot2_ws t_cnf2
check config_parse    t_cfg
check ulcfg_readlist  t_sb

emit_ctrf known-answer "$pass" "$fail"
