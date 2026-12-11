#!/bin/sh
# No-send refusal tests for o-wrap.sh (lane O; protocol O fed116b43 febea772..., rulings §43, checklist b30 section 4).
# Each refusal case must exit 97, log REFUSED, and start no binary (no new BINARY-START line in O-operator.log);
# cases marked (bin) pass the argument checks and are refused after a read-only spend-total or dry run, so they must
# start no aisong send. Positive mock checks use --mock yes (the scripted adapter, nothing sent) with a scratch ledger.
# Usage: O_LOG=<scratch>/O-run.log O_OUT=<scratch>/O O_STATE=<scratch>/state sh o-test.sh SCRATCH_DIR
# Refuses to start unless all three overrides are set and point under SCRATCH_DIR (never the real record folders).
W=C:/GIT/MidiGenesis-tmp/o-wrap.sh
SCR=$1; [ -n "$SCR" ] || { echo "usage: O_LOG=... O_OUT=... O_STATE=... sh o-test.sh SCRATCH_DIR"; exit 2; }
for v in "$O_LOG" "$O_OUT" "$O_STATE"; do case "$v" in "$SCR"/*) ;; *) echo "o-test.sh: O_LOG, O_OUT and O_STATE must all be set under $SCR; refusing to start"; exit 2;; esac; done
case "$SCR" in *MidiGenesis-out*|*MidiGenesis-tmp*|*"MidiGenesis Studio"*) echo "SCRATCH_DIR must be a scratch folder"; exit 2;; esac
export O_LOG O_OUT O_STATE; LOG=$O_LOG; mkdir -p "$O_OUT" "$O_STATE" "$(dirname "$O_LOG")"
REPO=C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769
brief() { grep "^$1|" C:/GIT/MidiGenesis-out/midi/briefs/m-batch-briefs-v1.txt | cut -d'|' -f2- | tr -d '\r'; }
B1=$(brief lofi-1); BP=$(brief pop-1)
C="--provider claude --model claude-opus-5-5 --share optimised --stream optimised --keys key-5 --effort high --duration 180 --timeout 600 --repo $REPO"
P="--aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536"
pass=0; fail=0; touch $LOG
# expect97 NAME [bin] -- wrapper args : rc 97, REFUSED logged, no BINARY-START (bin: no aisong send start)
expect97() { name=$1; shift; mode=""; [ "$1" = bin ] && { mode=bin; shift; }; shift
  n0=$(wc -l < $LOG); out=$(sh "$WR" "$@" 2>&1); rc=$?; new=$(tail -n +$((n0+1)) $LOG)
  if [ "$mode" = bin ]; then started=$(echo "$new" | grep -c "BINARY-START.*aisong send"); else started=$(echo "$new" | grep -c "BINARY-START"); fi
  if [ $rc = 97 ] && echo "$new" | grep -q REFUSED && [ "$started" = 0 ]; then pass=$((pass+1)); r=PASS; else fail=$((fail+1)); r=FAIL; fi
  echo "$r  $name: rc=$rc starts=$started :: $(echo "$out" | grep REFUSED | sed 's/.*REFUSED (O wrapper, row [^)]*): //' | head -1)"; }
WR=$W
# order, arm and preset
expect97 "out-of-order row (5 first)" -- 5 aisong $C $P --seed 4 --brief-id pop-1 --brief "$BP" --role-tool-turns 32 --dry-run yes
expect97 "wrong arm: row 1 (O) given O-min options" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off --dry-run yes
expect97 "O/O-min swap: row 2 (O-min) given O options" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "O-min with --role-tool-turns 2" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off --role-tool-turns 2 --dry-run yes
expect97 "O-min with --role-tool-turns 32" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off --role-tool-turns 32 --dry-run yes
expect97 "O-min without --role-tools off" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --dry-run yes
expect97 "O with --role-tools off" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --role-tools off --dry-run yes
expect97 "O with --role-tools on" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --role-tools on --dry-run yes
expect97 "O with --role-tool-turns 31" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 31 --dry-run yes
expect97 "O-min with --role-tools none" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools none --dry-run yes
expect97 "preset: --aisong-repairs 4" -- 1 aisong $C --aisong-repairs 4 --role-max-tokens 4096 --session-output-tokens 65536 --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "preset: --session-output-tokens 65535" -- 1 aisong $C --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65535 --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "preset: --role-max-tokens absent" -- 1 aisong $C --aisong-repairs 5 --session-output-tokens 65536 --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "preset file with a wrong sha (--preset-file/--preset-sha256 not allowed)" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --preset-file C:/x.json --preset-sha256 0000000000000000000000000000000000000000000000000000000000000000 --dry-run yes
expect97 "plan option --plan-max-tokens 16000 (M3 passed none)" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --plan-max-tokens 16000 --dry-run yes
# rows, briefs, seeds
expect97 "row 0" -- 0 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "row 81" -- 81 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "row 01" -- 01 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "row 1 with seed 5" -- 1 aisong $C $P --seed 5 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "row 1 with brief id pop-1" -- 1 aisong $C $P --seed 4 --brief-id pop-1 --brief "$BP" --role-tool-turns 32 --dry-run yes
expect97 "row 1 with the brief text changed" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "${B1}x" --role-tool-turns 32 --dry-run yes
# commands and option form
expect97 "fullsong as the command" -- 1 fullsong --dry-run yes
expect97 "fullsong after other words" -- 1 aisong $C $P fullsong --dry-run yes
expect97 "fullsong with --mock yes" -- - FullSong --mock yes
expect97 "bench command" -- 1 bench --dry-run yes
expect97 "unknown option --max-calls 32" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --max-calls 32 --dry-run yes
expect97 "unknown option --mock-record" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --mock-record x --dry-run yes
expect97 "'=' form --seed=4" -- 1 aisong $C $P --seed=4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "repeated --seed" -- 1 aisong $C $P --seed 4 --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "missing --stream" -- 1 aisong --provider claude --model claude-opus-5-5 --share optimised --keys key-5 --effort high --duration 180 --timeout 600 --repo $REPO $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "--share engineering" -- 1 aisong $(echo "$C" | sed 's/--share optimised/--share engineering/') $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "--effort medium" -- 1 aisong $(echo "$C" | sed 's/--effort high/--effort medium/') $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "--keys key-3 without the §33 marker" -- 1 aisong $(echo "$C" | sed 's/--keys key-5/--keys key-3/') $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
expect97 "--mock without --key-ring-ledger" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --mock yes --dry-run yes
expect97 "--key-ring-ledger on the studio ledger" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --mock yes --key-ring-ledger "$LOCALAPPDATA/MidiGenesis/MidiGenesis Studio/keyring-ledger.json" --dry-run yes
# wrong binary hash: a scratch copy of the wrapper pointing at a scratch copy of the binary with one byte changed
mkdir -p "$SCR/badbin"; cp C:/GIT/MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release/mg_qt_tests.exe "$SCR/badbin/mg_qt_tests.exe"
printf 'Z' | dd of="$SCR/badbin/mg_qt_tests.exe" bs=1 seek=1000 conv=notrunc 2>/dev/null
sed "s#^EXE=.*#EXE=$SCR/badbin/mg_qt_tests.exe#" $W > "$SCR/o-wrap-badbin.sh"
WR="$SCR/o-wrap-badbin.sh"; expect97 "wrong binary hash (one byte changed)" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
WR=$W; rm -rf "$SCR/badbin"
# mock ring in scratch: main ledger + a hand-written optimised stream folder (no stream-seed, no studio files)
M="$SCR/ring"; rm -rf "$M"; mkdir -p "$M/optimised"
ring() { printf '{"format":"mg.keyring_ledger/1","combined_cap_micros":1000000000,"active":"%s","keys":[{"label":"key-3","cap_micros":200000000,"spent_micros":0,"reserved_micros":0,"exhausted":false,"removed":false},{"label":"key-5","cap_micros":200000000,"spent_micros":0,"reserved_micros":0,"exhausted":false,"removed":false}],"rollovers":[]}\n' "$1"; }
ring key-5 > "$M/keyring-ledger.json"; ring key-3 > "$M/optimised/keyring-ledger.json"
echo '{"seed_total_micros":0}' > "$M/optimised/r6-stream-seed.json"
echo '{"cap_usd":300,"source":"o-test mock cap","date":"2026-12-10","note":"scratch mock only"}' > "$M/optimised/r6-share-optimised-cap.jsonl"
K="--mock yes --key-ring-ledger $M/keyring-ledger.json"; O1="$O_OUT/p01_lofi-1_s4_O"
SEND1="--cap 40 --checkpoint $O1/checkpoint.jsonl --keep-copy $O_OUT/songs-O --out $O1 --work $O1-work"
expect97 "(bin) active key key-3 with --keys key-5" bin -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 $K $SEND1
ring key-5 > "$M/optimised/keyring-ledger.json"
expect97 "send --out not matching the row (O-min name on an O row)" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 $K --cap 40 --checkpoint $O_OUT/p01_lofi-1_s4_Omin/checkpoint.jsonl --keep-copy $O_OUT/songs-O --out $O_OUT/p01_lofi-1_s4_Omin --work $O_OUT/p01_lofi-1_s4_Omin-work
expect97 "send without --cap" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 $K --checkpoint $O1/checkpoint.jsonl --keep-copy $O_OUT/songs-O --out $O1 --work $O1-work
expect97 "(bin) --cap above min(S+W, S0+300)" bin -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 $K --cap 299.5 --checkpoint $O1/checkpoint.jsonl --keep-copy $O_OUT/songs-O --out $O1 --work $O1-work
# positive mock checks (scripted adapter, nothing sent)
export PATH="/c/Qt/6.11.1/msvc2022_64/bin:$PATH"
sh $W 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 $K --cap 300 --dry-run yes --out "$M/dry-1" > "$M/dry-1.txt" 2>&1; rc=$?
echo "MOCK dry run row 1 (O): rc=$rc $(grep 'run worst_usd' "$M/dry-1.txt")"; [ $rc = 0 ] && pass=$((pass+1)) || fail=$((fail+1))
n0=$(wc -l < $LOG)
sh $W 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 $K $SEND1 > "$M/send-1.txt" 2>&1; rc=$?
echo "MOCK send row 1 (O): rc=$rc; $(tail -n +$((n0+1)) $LOG | grep -c 'aisong send row 1 (mock)') send start; result.json committed=$(python -I -c "import json,sys; j=json.load(open(sys.argv[1],encoding='utf-8')); print(j.get('final',{}).get('committed'), 'role_tool_turns', j.get('role_tool_turns'), 'aisong_repairs', j.get('aisong_repairs'), 'session_output_tokens', j.get('session_output_tokens'), 'role_max_tokens', j.get('role_max_tokens'), 'stream', j.get('stream'), 'mock', j.get('mock'))" "$O1/result.json" 2>&1)"
tail -n +$((n0+1)) $LOG | grep "O SEND row 1" | sed 's/ args=.*//'
[ $rc = 0 ] && pass=$((pass+1)) || fail=$((fail+1))
sh $W 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off $K --cap 300 --dry-run yes --out "$M/dry-2" > "$M/dry-2.txt" 2>&1; rc=$?
echo "MOCK dry run row 2 (O-min, after row 1): rc=$rc $(grep 'run worst_usd' "$M/dry-2.txt")"; [ $rc = 0 ] && pass=$((pass+1)) || fail=$((fail+1))
expect97 "out of order after the mock send: row 3 while row 1 is current" -- 3 aisong $C $P --seed 5 --brief-id lofi-1 --brief "$B1" --role-tools off $K --dry-run yes
O2="$O_OUT/p01_lofi-1_s4_Omin"; mkdir -p "$O2"
expect97 "send to an existing --out that is not the current row's resume (row 2's folder already there)" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off $K --cap 10 --checkpoint $O2/checkpoint.jsonl --keep-copy $O_OUT/songs-Omin --out $O2 --work $O2-work
expect97 "send with overrides but no --mock" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 $SEND1
n0=$(wc -l < $LOG); out=$(O_OUT=C:/GIT/MidiGenesis-out/midi/O sh $W 1 aisong --dry-run yes 2>&1); rc=$?
[ $rc = 97 ] && [ "$(tail -n +$((n0+1)) $LOG | grep -c BINARY-START)" = 0 ] && { pass=$((pass+1)); r=PASS; } || { fail=$((fail+1)); r=FAIL; }
echo "$r  override pointing at the real record folder: rc=$rc :: $out"
echo "TOTAL pass=$pass fail=$fail"; [ $fail = 0 ]
