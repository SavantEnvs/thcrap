#!/usr/bin/env bash
#
# mayhem/test.sh — RUNS the known-answer oracle (/mayhem/thcrap_oracle, built by build.sh with
# normal flags) and diffs its output against mayhem/oracle.expected: expression results computed by
# thcrap's own evaluator and values read back from patch JSON5 / UTF-16 files.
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

if [ ! -x ./thcrap_oracle ]; then
  echo "thcrap_oracle missing — mayhem/build.sh should have built it" >&2
  emit_ctrf known-answer 0 1 0
  exit 1
fi

actual=$(mktemp)
./thcrap_oracle > "$actual" 2>/dev/null
passed=0; failed=0
while IFS= read -r want; do
  if grep -qxF -- "$want" "$actual"; then
    passed=$((passed + 1))
  else
    failed=$((failed + 1))
    echo "MISSING/WRONG: $want" >&2
  fi
done < mayhem/oracle.expected
# The oracle must also print nothing unexpected.
if [ "$(wc -l < "$actual")" -ne "$(wc -l < mayhem/oracle.expected)" ]; then
  failed=$((failed + 1))
  echo "unexpected line count" >&2
fi
rm -f "$actual"
emit_ctrf known-answer "$passed" "$failed" 0
