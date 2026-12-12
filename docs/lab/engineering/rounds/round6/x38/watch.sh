#!/usr/bin/env bash
# emits: subrun/arm lines from the driver log, a progress line every 30 min, a STALL line when no wire write for 30 min
LOG="$1"; RUN="$2"; last=0; lastprog=$(date +%s); seen=$(wc -l < "$LOG")
while true; do
  n=$(wc -l < "$LOG"); if [ "$n" -gt "$seen" ]; then tail -n +$((seen+1)) "$LOG"; seen=$n; fi
  grep -q "ARM DONE\|stop:\|refuse:\|^exit=" "$LOG" && exit 0
  w=$(ls -t "$RUN"/*/wire.jsonl "$RUN"/wire.jsonl 2>/dev/null | head -1)
  now=$(date +%s)
  if [ -n "$w" ]; then age=$(( now - $(stat -c %Y "$w") )); [ $age -gt 1800 ] && echo "STALL: no wire write for ${age}s in $w"; fi
  if [ $((now - lastprog)) -ge 1500 ]; then cells=$(cat "$RUN"/*/cells.jsonl 2>/dev/null | wc -l); echo "progress: $cells cells done in $RUN"; lastprog=$now; fi
  sleep 60
done
