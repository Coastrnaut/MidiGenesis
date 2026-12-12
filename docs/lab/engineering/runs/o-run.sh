#!/bin/sh
# Lane O driver (lead). Protocol O: research/paper fed116b43 midi-frozen-vs-optimised-draft.md, sha256
# febea772db7773e2b74513e7fb69deaa048ae410841d01011144868ae2998ee9 (§5, O1-O8); rulings-2026-12-10.md §33, §34 O-f, §39,
# §42, §43; checklist agents-1210b/b30. Runs the 80 comparison rows of o-order.txt (40 pairs O / O-min) in file order
# through o-wrap.sh, one song at a time, on v2 65bcd68d7, share optimised (the optimised stream's own ledger), key-5.
# Production batches (O3 item 4) never start from this driver.
# Usage: sh o-run.sh FIRST_ROW REMAINING_R_ALLOC OTHER_LINE
#   FIRST_ROW: rows before it are logged as skipped (no dry run, no send). OTHER_LINE: the frozen line running beside O (§4).
# Per row: S (optimised share), W by dry run, credit gate over both rings, C = min(S + W, S0 + 300.00), send, S again.
# rc 0 next; rc 3 outcome (incomplete), next; other rc stop; uncertain/dispatched-without-result/cap refusal stop.
# Key-5 spend refusal: stop at once, o-key5-dry, o-rerun.txt (zero-token -> fresh -a2 folder; after answered calls ->
#   resume on the same checkpoint and --out); no keyswitch (§33: the lead switches by hand, with the marker).
# 6.00 USD tail alarm: pause until C:/GIT/MidiGenesis-out/midi/O-GO-<brief>-s<seed>-<arm> exists (§43.6).
# Cap priority (§43.8 as amended by research rulings §61): before each O-min song, ROOM - W(O-min) >= N_O x R, ROOM = S0 + 300 - S,
#   N_O = O rows still to run, R = min(6.00, 1.5 x max(3.00, Cmax)), Cmax = largest S2 - S charged by an O row so far (o-cmax.txt);
#   else o-capclose: remaining O-min rows skipped, "cap priority for O".
# Yield (§33): o-yield, or keys-switched.txt naming both key-3 and key-4, stops O at the song boundary.
T=C:/GIT/MidiGenesis-tmp
WRAP=/c/GIT/MidiGenesis-tmp/o-wrap.sh; WRAP_SHA=56c45c5979ead6aece10fd4e3fb82c4be4aaf48bf1b166298748b985d0d74f50
ORDER=$T/o-order.txt; ORDER_SHA=be395fc4495895641c6acbe8e380b53bc95e078158b7f4b668910a3c744d9616
BINSHA=128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa
BRIEFS=C:/GIT/MidiGenesis-out/midi/briefs/m-batch-briefs-v1.txt
O=C:/GIT/MidiGenesis-out/midi/O; L=C:/GIT/MidiGenesis-out/midi/O-run.log
REPO=C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769
OPTDIR="$LOCALAPPDATA/MidiGenesis/MidiGenesis Studio/optimised"; OPT="$OPTDIR/keyring-ledger.json"
RING0=135.753128   # main ring spent at 22:45 EST (start of the 800 window)
YIELD=$T/o-yield; KEY5=$T/o-key5-dry; RERUN=$T/o-rerun.txt; ALARM=$T/o-alarm; CAPCLOSE=$T/o-capclose; MARKER=$T/o-frozen-lines-ended
CMAX=$T/o-cmax.txt; PIDS=$T/o-pids.txt; S0F=$T/o-s0.txt; KSW=C:/GIT/MidiGenesis-out/rc1-supp/keys-switched.txt
LABEL="optimised build v2 65bcd68d7, MIDI lane exploratory comparison O; not RC1, not evidence of record"
FROW=$1; RREM=$2; OTHER=$3
. /c/GIT/MidiGenesis-tmp/ks.sh    # usage_limit_hit only; keyswitch and laneproc are never called here
log() { echo "$(date '+%Y-%m-%d %H:%M:%S EST') $*" | tee -a $L; }
stop() { log "STOP: $*"; exit 5; }
jf() { python -I -c "import json,sys; j=json.load(open(sys.argv[1],encoding='utf-8')); v=eval(sys.argv[2]); print('%.6f'%v if isinstance(v,float) else v)" "$@"; }
fl() { python -I -c "import sys; print('%.6f'%eval(sys.argv[1]))" "$1"; }
st() { rm -f "$1"; sh $WRAP - spend-total --out "$1" "$2" "$OPT" >/dev/null 2>&1; [ -s "$1" ] || stop "spend-total read failed ($2)"; }
# own PIDs only: the Windows PIDs this driver's send jobs had; alive as mg_qt_tests.exe after the song = stop
alive() { n=0; for wp in $(awk -v p=$1 '$1==p{print $3}' $PIDS); do
  c=$(powershell.exe -NoProfile -Command "@(Get-Process -Id $wp -ErrorAction SilentlyContinue | Where-Object { \$_.ProcessName -eq 'mg_qt_tests' }).Count" 2>/dev/null | tr -d '\r ')
  [ "${c:-0}" != 0 ] && n=1; done; [ $n = 1 ]; }
missing() { r=$1; while [ $r -le 80 ]; do log "missing row $r ($(grep "^$r|" $ORDER | tr '|' ' ')): $2"; r=$((r+1)); done; }
case "$FROW$RREM" in ''|*[!0-9.]*) echo "usage: sh o-run.sh FIRST_ROW REMAINING_R_ALLOC OTHER_LINE"; exit 2;; esac
[ -n "$OTHER" ] || { echo "usage: sh o-run.sh FIRST_ROW REMAINING_R_ALLOC OTHER_LINE"; exit 2; }
[ -z "$O_LOG$O_OUT$O_STATE" ] || { echo "o-run.sh runs only on the real paths: unset O_LOG, O_OUT and O_STATE (test overrides)"; exit 2; }
[ "$(sha256sum $WRAP | cut -c1-64)" = $WRAP_SHA ] || stop "o-wrap.sh sha mismatch"
[ "$(sha256sum $ORDER | cut -c1-64)" = $ORDER_SHA ] || stop "o-order.txt sha mismatch"
[ -f $KEY5 ] && stop "o-key5-dry exists: O waits for the lead's manual switch (§33); the lead removes it with the marker"
[ -f $RERUN ] && [ ! -f $MARKER ] && stop "a refused cell waits for its rerun, which needs the §33 marker $MARKER"
if [ -f $ALARM ]; then read AB AS AA < $ALARM; [ -f C:/GIT/MidiGenesis-out/midi/O-GO-$AB-s$AS-$AA ] || stop "tail alarm on $AB s$AS $AA: no O-GO-$AB-s$AS-$AA from research yet"; rm -f $ALARM; fi
mkdir -p $O
log "O rows $FROW..80 start: driver o-run.sh, wrapper $WRAP_SHA, order $ORDER_SHA, binary $BINSHA; label '$LABEL'; remaining R alloc $RREM; other lane: $OTHER"
# the O ring's contents before any send (labels and figures only; the ledger holds no key material)
log "O ring: $(python -I -c "
import json,sys
j=json.load(open(sys.argv[1],encoding='utf-8'))
print('active %s; '%j.get('active')+'; '.join('%s cap %.6f spent %.6f reserved %.6f exhausted %s removed %s'%(k['label'],k['cap_micros']/1e6,k['spent_micros']/1e6,k['reserved_micros']/1e6,k.get('exhausted'),k.get('removed')) for k in j['keys']))" "$OPT" 2>&1)"
pos=1; while [ $pos -lt $FROW ]; do log "row $pos skipped (before first row $FROW)"; pos=$((pos+1)); done
songs=0; stops=0
while [ $pos -le 80 ]; do
  ROW=$(grep "^$pos|" $ORDER); pair=$(echo "$ROW" | cut -d'|' -f2); id=$(echo "$ROW" | cut -d'|' -f3); s=$(echo "$ROW" | cut -d'|' -f4); arm=$(echo "$ROW" | cut -d'|' -f5)
  { [ -f $YIELD ] || { grep -q "^key-3 " $KSW 2>/dev/null && grep -q "^key-4 " $KSW 2>/dev/null; }; } && { log "yield before row $pos (o-yield or keys 3 and 4 both refused)"; missing $pos "credit: yielded to registered lines"; exit 0; }
  python -I -c "import datetime,sys; sys.exit(0 if datetime.datetime.now() < datetime.datetime(2026,12,12,22,30) else 1)" || { log "time stop (Sat 22:30 EST) at pair $pair"; missing $pos "time stop (Sat 2026-12-12 22:30 EST)"; exit 0; }
  if [ "$arm" = Omin ] && [ -f $CAPCLOSE ]; then log "missing row $pos ($pair $id $s Omin): cap priority for O"; pos=$((pos+1)); continue; fi
  brief=$(grep "^$id|" $BRIEFS | cut -d'|' -f2- | tr -d '\r')
  SUF=""; MODE=""; [ -f $RERUN ] && { read RR MODE < $RERUN; [ "$RR" = $pos ] || stop "o-rerun.txt names row $RR, not $pos"; [ "$MODE" = a2 ] && SUF=-a2; }
  f=$O/p$(printf '%02d' $pair)_${id}_s${s}_$arm$SUF
  st $O/before-$pos$SUF.json --key-ring-ledger; st $O/joint-$pos$SUF.json --also-ledger
  S=$(jf $O/before-$pos$SUF.json "j['shares']['optimised']['spent_usd']") || stop "optimised S unreadable"
  KEY=$(jf $O/before-$pos$SUF.json "j['key_ring']['active']")
  JOINT=$(jf $O/joint-$pos$SUF.json "j['joint']['ring_total_usd']") || stop "joint.ring_total_usd unreadable"
  S0=$S; [ -f $S0F ] && read S0 _ < $S0F
  COMMON="--provider claude --model claude-opus-5-5 --share optimised --stream optimised --keys key-5 --effort high --timeout 600 --repo $REPO --seed $s --brief-id $id --duration 180 --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536"
  [ -f $MARKER ] && COMMON=$(echo "$COMMON" | sed "s/--keys key-5/--keys $KEY/")   # §33: keys 3-4 only after the lead's marker
  case "$arm" in O) AOPT="--role-tool-turns 32";; *) AOPT="--role-tools off";; esac
  sh $WRAP $pos aisong $COMMON $AOPT --brief "$brief" --cap $(fl "$S0+300.0") --dry-run yes --out $O/dry-$pos$SUF > $O/dry-$pos$SUF.txt 2>&1; rc=$?
  W=$(grep -o "run worst_usd [0-9.]*" $O/dry-$pos$SUF.txt | awk '{print $3}')
  [ $rc = 0 ] && [ -n "$W" ] || { log "row $pos dry run rc=$rc worst=$W (refused, nothing sent)"; tail -3 $O/dry-$pos$SUF.txt >> $L; stop "dry run refused"; }
  ROOM=$(fl "$S0+300.0-$S")
  if [ "$arm" = Omin ]; then
    NO=$(awk -F'|' -v p=$pos '!/^#/ && $1>p && $5=="O"' $ORDER | wc -l); CM=0; [ -f $CMAX ] && read CM < $CMAX
    RPS=$(python -I -c "import sys; c=float(sys.argv[1]); print('%.6f'%min(6.00,1.5*max(3.00,c)))" $CM)
    if python -I -c "import sys; r,w,n,x=map(float,sys.argv[1:5]); sys.exit(0 if r-w>=n*x else 1)" $ROOM $W $NO $RPS; then
      log "cap priority check before row $pos: ROOM $ROOM - W $W >= N_O $NO x R $RPS (Cmax $CM): O-min row runs (§43.8, §61)"
    else
      touch $CAPCLOSE; log "cap priority for O before row $pos: ROOM $ROOM - W $W < N_O $NO x R $RPS (Cmax $CM); remaining O-min rows skipped (§43.8, §61)"
      log "missing row $pos ($pair $id $s Omin): cap priority for O"; pos=$((pos+1)); continue
    fi
  fi
  python -I -c "import sys; sys.exit(0 if float(sys.argv[1])>=float(sys.argv[2]) else 1)" $ROOM $W || { log "lane cap: room $ROOM below row $pos's W $W (S0=$S0 S=$S)"; missing $pos "credit: lane O cap 300.00 (O2)"; exit 0; }
  GATE=$(python -I -c "import sys; c=800-float(open('C:/GIT/MidiGenesis-tmp/ring-gap.txt').read())-(float(sys.argv[1])-float(sys.argv[4])); w=float(sys.argv[2]); r=float(sys.argv[3]); print('PASS' if c-w>=2*r+50 else 'FAIL', '%.2f - %.2f = %.2f >= %.2f'%(c,w,c-w,2*r+50))" $JOINT $W $RREM $RING0)
  CAP=$(python -I -c "import sys; print('%.6f'%min(float(sys.argv[1])+float(sys.argv[2]),float(sys.argv[3])+300.0))" $S $W $S0)
  log "row $pos pair $pair arm $arm $id s$s key $KEY: S=$S W=$W S0=$S0 C=min(S+W,S0+300)=$CAP gate (800 - joint ring since 22:45 [RING0 $RING0] - ring-gap.txt $(cat $T/ring-gap.txt)) - W >= 2xR+50: $GATE"
  case "$GATE" in PASS*) ;; *) log "credit gate fails before row $pos"; missing $pos "credit gate"; exit 0;; esac
  t0=$(date +%s); log "row $pos pair $pair arm $arm send start${MODE:+ (rerun: $MODE)}; other lane: $OTHER"
  sh $WRAP $pos aisong $COMMON $AOPT --brief "$brief" --cap $CAP --checkpoint $f/checkpoint.jsonl --keep-copy $O/songs-$arm --out $f --work $f-work >> $f.txt 2>&1 &
  BGP=$!; while kill -0 $BGP 2>/dev/null; do WP=$(cat /proc/$BGP/winpid 2>/dev/null); [ -n "$WP" ] && ! grep -q "^$pos $BGP $WP$" $PIDS 2>/dev/null && echo "$pos $BGP $WP" >> $PIDS; sleep 5; done
  wait $BGP; rc=$?; rm -f $RERUN
  st $O/after-$pos$SUF.json --key-ring-ledger; S2=$(jf $O/after-$pos$SUF.json "j['shares']['optimised']['spent_usd']")
  if [ "$arm" = O ]; then CM=0; [ -f $CMAX ] && read CM < $CMAX; python -I -c "import sys; s,s2,c=map(float,sys.argv[1:4]); print('%.6f'%max(c,s2-s))" $S $S2 $CM > $CMAX.new && mv $CMAX.new $CMAX; fi
  # process fields only (lesson L47): uncertain, dwr, cap refusals; answered calls kept in a variable for the rerun rule
  PF=$(python -I -c "
import json,sys
try: j=json.load(open(sys.argv[1]+'/result.json',encoding='utf-8'))
except Exception as e: print('none - - - -'); sys.exit()
w=j.get('wire',{}); t=j.get('wire_log_totals',{})
print('ok', j.get('checkpoint',{}).get('uncertain_not_resent_this_process'), t.get('dispatched_without_result'), t.get('refused_by_cap'), sum(1 for r in w.get('results',[]) if r.get('ok')))" $f)
  read RJ UNC DWR RBC ANS <<EOT
$PF
EOT
  log "row $pos pair $pair arm $arm send end: folder $f attempt ${SUF:-a1}${MODE:+ ($MODE)} key $KEY rc=$rc minutes=$(( ($(date +%s)-t0)/60 )) S $S -> $S2 (W $W, C $CAP, S0 $S0); uncertain $UNC dwr $DWR refused_by_cap $RBC; result.json $RJ; other lane: $OTHER"
  songs=$((songs+1))
  alive $pos && stop "own v2 process still running after row $pos"
  if [ $rc != 0 ] && usage_limit_hit $f; then
    if [ "$ANS" = 0 ]; then echo "$pos a2" > $RERUN; else echo "$pos resume" > $RERUN; fi
    touch $KEY5; log "O paused: key-5 refused; per owner 11:07 'as recommended' O resumes on key-3/4's remainder only after the frozen lines end"
    log "row $pos: attempt folder $f kept; rerun mode $(cut -d' ' -f2 $RERUN) (a2 = zero-token refusal, fresh -a2 folder; resume = answered calls, same checkpoint and --out, nothing resent); no keyswitch"
    missing $((pos+1)) "credit: key-5 dry (§33)"; exit 4
  fi
  python -I -c "import sys; sys.exit(0 if float(sys.argv[2])-float(sys.argv[1])<=6.00 else 1)" $S $S2 || { echo "$id $s $arm" > $ALARM; log "TAIL ALARM: row $pos charged > 6.00; lane O paused until research writes C:/GIT/MidiGenesis-out/midi/O-GO-$id-s$s-$arm"; exit 6; }
  case "$UNC" in 0|None|-) ;; *) stop "row $pos: uncertain $UNC > 0; never resent";; esac
  case "$DWR" in 0|None|-) ;; *) stop "row $pos: dispatched-without-result $DWR > 0; never resent";; esac
  case "$RBC" in 0|None|-) ;; *) stop "row $pos: a cap refusal (cap stop)";; esac
  case "$rc" in 0) ;; 3) log "row $pos rc 3: not resent, next row"; stops=$((stops+1));; *) stop "row $pos rc=$rc (no resend)";; esac
  pos=$((pos+1))
done
st $O/end.json --key-ring-ledger
log "O rows $FROW..80 END: songs $songs, rc 3 stops $stops, optimised spent $(jf $O/end.json "j['shares']['optimised']['spent_usd']"); other lane: $OTHER"
