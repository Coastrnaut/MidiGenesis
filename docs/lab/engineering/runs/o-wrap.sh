#!/bin/sh
# Lane O wrapper (lead). Protocol O: research/paper fed116b43 docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md,
# sha256 febea772db7773e2b74513e7fb69deaa048ae410841d01011144868ae2998ee9 (§5, O1-O8); rulings-2026-12-10.md §33, §34 O-f,
# §39, §42 (O-min label), §43 (preset, plan, keys, share, GO name, reruns, cap priority); checklist agents-1210b/b30.
# Usage: sh o-wrap.sh ROW aisong <args...>     ROW = o-order.txt position 1..80
#        sh o-wrap.sh - spend-total <args...>  read-only (--out, --key-ring-ledger, --also-ledger)
# Exit 97 and nothing run on any mismatch. Every binary start is logged first ("BINARY-START"). No environment overrides.
# Per aisong line: the row gives pair, brief, seed and arm. Fixed (M3's command): claude / claude-opus-5-5, --effort high,
# --duration 180, --timeout 600, --repo freeze-mg769; no plan options (M3 passed none). O's preset (§43.1) on both arms:
# --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536; O adds --role-tool-turns 32 (no --role-tools),
# O-min (T0, §39) adds exactly --role-tools off (no --role-tool-turns). --share optimised --stream optimised, --keys key-5
# (keys 3-4 only with the §33 marker o-frozen-lines-ended, set by the lead by hand); the active key must be in --keys.
# Order: the current row again (a resume) or the next; O-min rows may be skipped only while o-capclose exists (§43.8).
# Send: --cap <= min(S + W, S0 + 300.00), S = the optimised share's spent (v2 spend-total on the optimised ledger),
# W = this line's own dry run, S0 = S at O's first send (o-s0.txt). No send at or after Sat 2026-12-12 22:30 EST.
# Tests only: --mock yes --key-ring-ledger <scratch ledger> (the scripted adapter, nothing sent). Overrides O_LOG (log
# file), O_OUT (output folder, default .../midi/O) and O_STATE (state folder: o-state.txt, o-s0.txt, scratch files) must
# point outside MidiGenesis-out, MidiGenesis-tmp and the studio folder; --mock yes needs all three; a send needs --mock yes
# when any is set. Without overrides everything is the real record: one log, C:/GIT/MidiGenesis-out/midi/O-run.log.
T=C:/GIT/MidiGenesis-tmp
EXE=C:/GIT/MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release/mg_qt_tests.exe
WANT=128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa
MAN=C:/GIT/MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/bin-manifest.sha256; MAN_SHA=0524fbeeaae0b37f312a0c04c04a978f9e91cabff402dbfd435e5ed7b58b3ab2
ORDER=$T/o-order.txt; ORDER_SHA=be395fc4495895641c6acbe8e380b53bc95e078158b7f4b668910a3c744d9616
BRIEFS=C:/GIT/MidiGenesis-out/midi/briefs/m-batch-briefs-v1.txt; BRIEFS_SHA=76e4d18c3718e9c89ccb1770d57863eee99ee2923746566af2a92dd8a1d86994
REPO_OK=C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769
OPT_LEDGER="$LOCALAPPDATA/MidiGenesis/MidiGenesis Studio/optimised/keyring-ledger.json"
LOG=${O_LOG:-C:/GIT/MidiGenesis-out/midi/O-run.log}; ODIR=${O_OUT:-C:/GIT/MidiGenesis-out/midi/O}; SDIR=${O_STATE:-C:/GIT/MidiGenesis-tmp}
OVR=""; for v in "$O_LOG" "$O_OUT" "$O_STATE"; do [ -n "$v" ] || continue; OVR=1
  case "$v" in *MidiGenesis-out*|*MidiGenesis-tmp*|*"MidiGenesis Studio"*|*[Hh]oldout*) echo "REFUSED (O wrapper): override '$v' points at a real record folder; nothing run" >&2; exit 97;; esac; done
MARKER=$T/o-frozen-lines-ended; CAPCLOSE=$T/o-capclose; LANECAP=300.00
LABEL_O="optimised build v2 65bcd68d7, MIDI lane exploratory comparison O; not RC1, not evidence of record"
LABEL_OMIN="exploratory tools-off pilot on development briefs"
POS=$1; [ $# -gt 0 ] && shift; CMD=$1; [ $# -gt 0 ] && shift
now() { date '+%Y-%m-%d %H:%M:%S EST'; }
refuse() { echo "$(now) REFUSED (O wrapper, row $POS): $1; nothing run" | tee -a "$LOG"; exit 97; }
binstart() { echo "$(now) BINARY-START (O wrapper, row $POS): $1" >> "$LOG"; }
case "$CMD" in
  aisong) ALLOW=" --provider --model --share --stream --keys --cap --effort --timeout --repo --seed --brief-id --brief --duration --checkpoint --keep-copy --out --work --dry-run --aisong-repairs --role-max-tokens --session-output-tokens --role-tool-turns --role-tools --mock --key-ring-ledger "
          case "$POS" in ''|0*|*[!0-9]*) refuse "first argument must be a row number 1..80";; esac
          [ "$POS" -ge 1 ] && [ "$POS" -le 80 ] || refuse "row must be 1..80";;
  spend-total) ALLOW=" --out --key-ring-ledger --also-ledger "; [ "$POS" = - ] || refuse "spend-total takes '-' as its row";;
  *) case "$CMD $*" in *[Ff][Uu][Ll][Ll][Ss][Oo][Nn][Gg]*) refuse "fullsong is never allowed (its --mock and --dry-run both send)";; esac
     refuse "command '$CMD' is not allowed (aisong, spend-total only)";;
esac
case " $* " in *" "[Ff][Uu][Ll][Ll][Ss][Oo][Nn][Gg]" "*) refuse "fullsong is never allowed (its --mock and --dry-run both send)";; esac
# every option once, '--opt value' form, from the allowlist; values land in V_<option without dashes>
cur=""; seen=" "
for a in "$@"; do
  if [ -n "$cur" ]; then
    case "$cur" in --brief) ;; *) case "$a" in --*) refuse "value of $cur starts with '--'";; esac;; esac
    eval "V_$(echo "$cur" | tr -d '-')=\$a"; cur=""; continue
  fi
  case "$a" in
    --*=*) refuse "option form '$a' (use '--opt value')";;
    --*) case "$ALLOW" in *" $a "*) ;; *) refuse "option '$a' is not on the O allowlist for $CMD";; esac
         case "$seen" in *" $a "*) refuse "option '$a' is repeated";; esac; seen="$seen$a "; cur=$a;;
    *) refuse "stray argument '$a'";;
  esac
done
[ -n "$cur" ] && refuse "option $cur without a value"
has() { case "$seen" in *" $1 "*) return 0;; esac; return 1; }
STATE=$SDIR/o-state.txt; S0F=$SDIR/o-s0.txt; SL=$OPT_LEDGER; WD=$SDIR; MOCK=""
if [ "$CMD" = aisong ]; then
  if has --mock || has --key-ring-ledger; then   # tests only: the scripted adapter and a scratch ledger
    [ "$V_mock" = yes ] && [ -n "$V_keyringledger" ] || refuse "--mock yes and --key-ring-ledger go together (tests only)"
    case "$V_keyringledger" in *"MidiGenesis Studio"*|*MidiGenesis-out*|*MidiGenesis-tmp*) refuse "--key-ring-ledger must be a scratch ledger";; esac
    [ -n "$O_LOG" ] && [ -n "$O_OUT" ] && [ -n "$O_STATE" ] || refuse "--mock yes needs the scratch overrides O_LOG, O_OUT and O_STATE"
    MOCK=1; SL=$(dirname "$V_keyringledger")/optimised/keyring-ledger.json
  fi
  [ "$(sha256sum "$ORDER" | cut -c1-64)" = $ORDER_SHA ] || refuse "o-order.txt sha256 mismatch"
  [ "$(sha256sum "$BRIEFS" | cut -c1-64)" = $BRIEFS_SHA ] || refuse "m-batch-briefs-v1.txt sha256 mismatch"
  ROW=$(grep "^$POS|" "$ORDER"); [ -n "$ROW" ] || refuse "row $POS not in o-order.txt"
  PAIR=$(echo "$ROW" | cut -d'|' -f2); BID=$(echo "$ROW" | cut -d'|' -f3); SEED=$(echo "$ROW" | cut -d'|' -f4); ARM=$(echo "$ROW" | cut -d'|' -f5)
  BTEXT=$(grep "^$BID|" "$BRIEFS" | cut -d'|' -f2- | tr -d '\r'); [ -n "$BTEXT" ] || refuse "brief $BID not in the briefs file"
  [ "$V_provider" = claude ] && [ "$V_model" = claude-opus-5-5 ] || refuse "provider/model must be claude / claude-opus-5-5"
  [ "$V_effort" = high ] && [ "$V_duration" = 180 ] && [ "$V_timeout" = 600 ] || refuse "--effort high, --duration 180 and --timeout 600 are required (M3)"
  [ "$V_repo" = "$REPO_OK" ] || refuse "--repo must be $REPO_OK"
  [ "$V_share" = optimised ] && [ "$V_stream" = optimised ] || refuse "--stream optimised --share optimised are required"
  case "$V_keys" in key-5) ;; key-3|key-4|key-3,key-4) [ -f "$MARKER" ] || refuse "--keys $V_keys needs the §33 marker $MARKER (lead, by hand)";;
    *) refuse "--keys must be key-5 (or key-3/key-4 with the §33 marker)";; esac
  [ "$V_aisongrepairs" = 5 ] && [ "$V_rolemaxtokens" = 4096 ] && [ "$V_sessionoutputtokens" = 65536 ] \
    || refuse "O's preset is required on both arms: --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536 (§43.1)"
  [ "$V_briefid" = "$BID" ] && [ "$V_seed" = "$SEED" ] || refuse "line does not match row $POS (pair $PAIR $ARM $BID s$SEED)"
  [ "$V_brief" = "$BTEXT" ] || refuse "--brief text is not the m-batch-briefs-v1.txt text of $BID"
  case "$ARM" in
    O)    has --role-tools && refuse "row $POS is arm O: --role-tools is not allowed (one form: absent = on)"
          [ "$V_roletoolturns" = 32 ] || refuse "row $POS is arm O: --role-tool-turns 32 is required"; LABEL=$LABEL_O;;
    Omin) has --role-tool-turns && refuse "row $POS is arm O-min (T0): --role-tool-turns is not allowed"
          [ "$V_roletools" = off ] || refuse "row $POS is arm O-min (T0): exactly --role-tools off is required"; LABEL="$LABEL_O; $LABEL_OMIN";;
    *)    refuse "unknown arm '$ARM'";;
  esac
  case "$V_dryrun" in ''|yes|no) ;; *) refuse "--dry-run must be yes or no";; esac
  # one stream in file order: the current row again (a resume) or the next; O-min rows skipped only in cap close
  LAST=0; [ -f "$STATE" ] && read LAST _ < "$STATE"
  if [ "$POS" != "$LAST" ] && [ "$POS" != $((LAST+1)) ]; then
    [ -f "$CAPCLOSE" ] && [ -z "$MOCK" ] && [ "$POS" -gt "$LAST" ] || refuse "out of order: last row started $LAST, next allowed $((LAST+1)) (or $LAST again as a resume)"
    r=$((LAST+1)); while [ $r -lt "$POS" ]; do
      grep -q "^$r|[0-9]*|[^|]*|[45]|Omin$" "$ORDER" || refuse "out of order: skipped row $r is not an O-min row (cap priority skips O-min only)"; r=$((r+1)); done
  fi
fi
# the binary: sha256 before every start; the folder manifest once per wrapper process
H=$(sha256sum "$EXE" | cut -c1-64); [ "$H" = $WANT ] || refuse "binary sha256 $H is not the recorded 65bcd68d7 value"
[ "$(sha256sum "$MAN" | cut -c1-64)" = $MAN_SHA ] || refuse "bin-manifest.sha256 is not the recorded file"
( cd "$(dirname "$EXE")" && sha256sum -c --quiet "$MAN" >/dev/null 2>&1 ) || refuse "release folder does not match bin-manifest.sha256"
export PATH="/c/Qt/6.11.1/msvc2022_64/bin:$PATH" QT_QPA_PLATFORM=offscreen
if [ "$CMD" = spend-total ]; then binstart "spend-total $*"; exec "$EXE" real_validation spend-total "$@"; fi
WSHA=$(sha256sum "$0" | cut -c1-64)
if [ "$V_dryrun" = yes ]; then
  echo "$(now) O row $POS pair $PAIR arm $ARM dry-run (no send): $BID s$SEED wrapper=$WSHA label=\"$LABEL\"" >> "$LOG"
  binstart "aisong dry-run row $POS"; exec "$EXE" real_validation aisong "$@"
fi
# send checks
[ -z "$OVR" ] || [ -n "$MOCK" ] || refuse "a send with O_LOG/O_OUT/O_STATE overrides needs --mock yes"
python -I -c "import datetime,sys; sys.exit(0 if datetime.datetime.now() < datetime.datetime(2026,12,12,22,30) else 1)" || refuse "time stop: no send at or after Sat 2026-12-12 22:30 EST"
[ -n "$V_cap" ] && [ -n "$V_checkpoint" ] && [ -n "$V_out" ] && [ -n "$V_keepcopy" ] && [ -n "$V_work" ] || refuse "a send line needs --cap, --checkpoint, --out, --keep-copy and --work"
NN=$(printf '%02d' "$PAIR")
case "$V_out" in "$ODIR/p${NN}_${BID}_s${SEED}_$ARM"|"$ODIR/p${NN}_${BID}_s${SEED}_$ARM"-a[2-9]) ;; *) refuse "--out must be $ODIR/p${NN}_${BID}_s${SEED}_$ARM[-a<k>]";; esac
[ "$V_checkpoint" = "$V_out/checkpoint.jsonl" ] && [ "$V_work" = "$V_out-work" ] || refuse "--checkpoint must be <out>/checkpoint.jsonl and --work <out>-work"
[ "$V_keepcopy" = "$ODIR/songs-$ARM" ] || refuse "--keep-copy must be $ODIR/songs-$ARM (one folder per arm)"
if [ -e "$V_out" ]; then [ "$POS" = "$LAST" ] && [ -f "$V_checkpoint" ] || refuse "--out $V_out exists and is not the current row's resume"; fi
# S, the active key and S0 from the optimised ledger (the scratch stream ledger in tests)
ST=$WD/o-wrap-spend.json; rm -f "$ST"
binstart "spend-total (S) row $POS"; "$EXE" real_validation spend-total --key-ring-ledger "$SL" --out "$ST" >/dev/null 2>&1 || refuse "spend-total read failed"
S=$(python -I -c "import json,sys; print('%.6f'%json.load(open(sys.argv[1],encoding='utf-8'))['shares']['optimised']['spent_usd'])" "$ST") || refuse "optimised share spent unreadable"
ACT=$(python -I -c "import json,sys; print(json.load(open(sys.argv[1],encoding='utf-8'))['key_ring']['active'])" "$ST") || refuse "active key unreadable"
case ",$V_keys," in *",$ACT,"*) ;; *) refuse "active key '$ACT' is not in --keys $V_keys";; esac
if [ -f "$S0F" ]; then read S0 _ < "$S0F"; else S0=$S; fi
# W: this line's own dry run (send-only options removed)
DARGS=""; skip=""
for x in "$@"; do if [ -n "$skip" ]; then skip=""; continue; fi
  case "$x" in --checkpoint|--keep-copy|--out|--cap|--work|--dry-run) skip=1; continue;; esac
  DARGS="$DARGS
$x"; done
DOUT=$WD/o-wrap-dry; rm -rf "$DOUT" "$DOUT.txt"; DCAP=$(python -I -c "import sys; print('%.6f'%(float(sys.argv[1])+$LANECAP))" "$S0")
binstart "aisong dry-run for W row $POS"
( IFS='
'; "$EXE" real_validation aisong $DARGS --cap "$DCAP" --dry-run yes --out "$DOUT" > "$DOUT.txt" 2>&1 ) || refuse "dry run for the bound failed"
W=$(grep -o "run worst_usd [0-9.]*" "$DOUT.txt" | awk '{print $3}'); [ -n "$W" ] || refuse "dry run gave no worst case"
OK=$(python -I -c "import sys; s,c,w,s0=map(float,sys.argv[1:5]); print('ok' if c<=min(s+w,s0+$LANECAP)+1e-6 else 'no')" "$S" "$V_cap" "$W" "$S0")
[ "$OK" = ok ] || refuse "--cap $V_cap exceeds min(S+W, S0+$LANECAP) with S=$S W=$W S0=$S0"
[ -f "$S0F" ] || { echo "$S0 $(date +%s)" > "$S0F"; echo "$(now) O S0 recorded: $S0 (optimised share spent at O's first send)${MOCK:+ (mock)}" >> "$LOG"; }
echo "$POS $(date +%s)" > "$STATE"
echo "$(now) O SEND row $POS pair $PAIR arm $ARM $BID s$SEED key=$ACT S=$S W=$W S0=$S0 cap=$V_cap${MOCK:+ (mock)} binary=$WANT wrapper=$WSHA label=\"$LABEL\" args=$*" >> "$LOG"
binstart "aisong send row $POS${MOCK:+ (mock)}"
exec "$EXE" real_validation aisong "$@"
