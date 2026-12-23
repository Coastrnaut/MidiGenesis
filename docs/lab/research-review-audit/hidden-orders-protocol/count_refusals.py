"""RP-789: counts recorded provider calls and the reasons of refused ones, from the call list in each result.json only.

Request logs, prompts and replies are never opened. Run: python -X utf8 -I count_refusals.py C:/GIT/MidiGenesis-out
"""
import collections
import json
import re
import subprocess
import sys
from pathlib import Path

root = Path(sys.argv[1])
closed = re.compile("holdout|steer|codex|wire|prompt|reply|transcript", re.I)
names = subprocess.run(["git", "-C", str(root), "ls-files"], capture_output=True, text=True, check=True).stdout.splitlines()
files = [n for n in names if n.endswith("/result.json") and not closed.search(n) and not n.startswith("rc1/offline/")]

calls, with_list, mocks, doubles = {}, 0, 0, 0
for name in files:
    data = json.loads((root / name).read_text(encoding="utf-8"))
    summary = data.get("wire") if isinstance(data, dict) else None
    rows = summary.get("results") if isinstance(summary, dict) else None
    if not isinstance(rows, list):
        continue
    with_list += 1
    if data.get("mock") or data.get("is_mock"):
        mocks += len(rows)
        continue
    for row in rows:  # the same run is stored in several folders: count each call once
        key = row.get("request_id") or (row.get("utc"), row.get("id"), row.get("wall_ms"))
        doubles += key in calls
        calls.setdefault(key, row)

count = collections.Counter()
for row in calls.values():
    side = "local" if str(row.get("response_model")).startswith("qwen") else "Claude"
    text = str(row.get("failure_message"))
    reason = ("answered" if row.get("ok") else "refused: credit used up" if "credit balance" in text else
              "refused: spending limit" if "usage limits" in text else str(row.get("failure_code")))
    count[side, reason, row.get("http_status")] += 1
times = sorted(str(row.get("utc")) for row in calls.values())
print(f"{len(files)} result files, {with_list} with a call list; {mocks} mock rows and {doubles} second copies left out; {len(calls)} calls")
print("first", times[0], "last", times[-1])
for key, n in sorted(count.items(), key=lambda item: -item[1]):
    print(n, *key)
