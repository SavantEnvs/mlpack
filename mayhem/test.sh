#!/usr/bin/env bash
#
# mayhem/test.sh — run the known-answer selftest built by mayhem/build.sh. It loads upstream's own
# fixtures (src/mlpack/tests/data: iris.csv, braziltourism.arff, test_image.png, collectathon_1_sec
# wav/mp3) and checks shapes and values, builds an Octree/KNN over duplicate points, and
# round-trips a DecisionTree through JSON/XML/binary. Each check prints PASS/FAIL; a check that
# never reports (e.g. the program was neutered) counts as failed.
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

EXPECTED=16
BIN="$SRC/build-mayhem/mlpack_selftest"
if [ ! -x "$BIN" ]; then
  echo "test.sh: $BIN missing — run mayhem/build.sh first" >&2
  emit_ctrf "mlpack-selftest" 0 "$EXPECTED"
  exit 1
fi

scratch="$(mktemp -d)"
out="$("$BIN" "$SRC/src/mlpack/tests/data" "$scratch" 2>&1)"
rc=$?
rm -rf "$scratch"
echo "$out"
passed=$(grep -c '^PASS ' <<<"$out" || true)
failed=$(grep -c '^FAIL ' <<<"$out" || true)
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] || missing=0
failed=$(( failed + missing ))
[ "$rc" -eq 0 ] || [ "$failed" -gt 0 ] || failed=1
emit_ctrf "mlpack-selftest" "$passed" "$failed"
