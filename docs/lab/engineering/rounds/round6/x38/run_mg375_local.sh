#!/usr/bin/env bash
# X38: MG-375 Qwen ctx66048 full 140-window run (0 USD). Usage: run_mg375_local.sh VARIANT UTC
set -u
V="$1"; UTC="$2"
BIN=C:/GIT/MidiGenesis/out/x38-bin/6d4cc7969
RUN=C:/GIT/MidiGenesis/.autonomy/evidence/MG-375/regen-$UTC-qwen-ctx66048-$V
if [ -e "$RUN" ]; then echo "refuse: $RUN exists"; exit 2; fi
mkdir -p "$RUN"
curl -s -m 10 http://127.0.0.1:1234/api/v0/models > "$RUN/lmstudio-models-before.json"
grep -q '"loaded_context_length": *66048' "$RUN/lmstudio-models-before.json" || { echo "refuse: LM Studio context is not 66048"; exit 3; }
CMD=(mg_qt_tests.exe real_validation fullsong --provider local --variant "$V" --windows all --out "$RUN" --work "$RUN/work" --checkpoint "$RUN/checkpoint.jsonl" --songs-root "$RUN/songs" --experiment x38-mg375 --timeout 900)
echo "${CMD[*]}" > "$RUN/command.txt"
date -u +%Y-%m-%dT%H:%M:%SZ > "$RUN/start-utc.txt"
"$BIN/${CMD[0]}" "${CMD[@]:1}" > "$RUN/stdout.log" 2> "$RUN/stderr.log"
rc=$?
echo $rc > "$RUN/exit-code.txt"; date -u +%Y-%m-%dT%H:%M:%SZ > "$RUN/end-utc.txt"
echo "run $V rc=$rc"
[ $rc -eq 0 ] && echo "ARM DONE $V" || echo "stop: rc $rc"
exit $rc
