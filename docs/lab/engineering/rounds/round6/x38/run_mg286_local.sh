#!/usr/bin/env bash
# X38: MG-286 local arm regeneration (0 USD). Usage: run_mg286_local.sh ARM UTC
# Runs the recorded grid as one sub-run per seed into a new folder; never touches an old path.
set -u
ARM="$1"; UTC="$2"
SLOT=C:/GIT/MidiGenesis/.claude/worktrees/slot-7
BIN=C:/GIT/MidiGenesis/out/x38-bin/6d4cc7969
RUN=C:/GIT/MidiGenesis/.autonomy/evidence/MG-286/regen-$UTC-$ARM
if [ -e "$RUN" ]; then echo "refuse: $RUN exists"; exit 2; fi
mkdir -p "$RUN"
export PATH="$BIN:$PATH"
for sp in 2026:30 7:25 99:4; do
  S=${sp%%:*}; N=${sp##*:}; OUT="$RUN/seed-$S"
  mkdir -p "$OUT"
  curl -s -m 10 http://127.0.0.1:1234/api/v0/models > "$OUT/lmstudio-models-before.json"
  if ! grep -q '"loaded_context_length": *66048' "$OUT/lmstudio-models-before.json"; then echo "refuse: LM Studio context is not 66048"; exit 3; fi
  CMD=(mg_qt_tests.exe real_validation bench --provider local --arms "$ARM" --seeds "$S" --prompts "$N" --out "$OUT" --checkpoint "$OUT/checkpoint.jsonl" --repo "$SLOT" --songs-root "$RUN/songs" --experiment x38-mg286 --timeout 900)
  echo "${CMD[*]}" > "$OUT/command.txt"
  date -u +%Y-%m-%dT%H:%M:%SZ > "$OUT/start-utc.txt"
  "$BIN/${CMD[0]}" "${CMD[@]:1}" > "$OUT/stdout.log" 2> "$OUT/stderr.log"
  rc=$?
  echo $rc > "$OUT/exit-code.txt"
  date -u +%Y-%m-%dT%H:%M:%SZ > "$OUT/end-utc.txt"
  cp "$OUT/result.json" "$OUT/result-seed-$S.json" 2>/dev/null
  echo "subrun seed $S prompts $N rc=$rc"
  if [ $rc -ne 0 ]; then echo "stop: rc $rc"; exit $rc; fi
done
echo "ARM DONE $ARM"
