"""Parse T2-run.log as t2run.sh writes it (shas 068667a9, d4c04da9, 611ed183; ks.sh keyswitch lines).

Process fields only. Read per row: row, block, run session, attempt, key label, send start/end time, rc, minutes,
preceding MIDI batch (as logged on the block start line) and stop reason. Never read: S, W, C, gate numbers, the
'send end' result text after 'minutes=' (charged, calls, committed, plan, ...), the raw dry-run tail lines, and any
'concurrent paid line' / 'agents active' field (stale start-time env fields, lead's note; b20 item 3).

Usage: python -I -B t2_runlog.py T2-run.log [--start-key SESSION=LABEL ...]   (prints JSON)
"""
import json
import re
import sys

STAMP = re.compile(r"^(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d) EST (.*)$")
STALE = re.compile(r"(?:Round 8 )?(?:concurrent paid line|agents active)", re.I)
# Driver messages (t2run.sh line numbers at 611ed183 in brackets).
P = {
    "session": re.compile(r"^T2 blocks (\d+)\.\.(\d+) start: driver t2run\.sh"),                 # [28]
    "block": re.compile(r"^T2 block (\d+) start: rows ([\d ]+); preceding MIDI batch (\S+)"),    # [33]
    "skipped": re.compile(r"^row (\d+) skipped \(before first row (\d+)\)"),                    # [37]
    "timestop": re.compile(r"^time stop \(Sat 22:30\): row (\d+) not started"),                 # [36]
    "reserve": re.compile(r"^reserve share reached 100\.00 .*: study ends"),                     # [43]
    "dryrun": re.compile(r"^row (\d+) dry run rc=(\S*) worst=\S* \(refused, nothing sent\)"),    # [47]
    "config": re.compile(r"^row (\d+) block (\d+) (\S+) s(\d+) t(\d+) k(\d+): S="),             # [50]
    "gatefail": re.compile(r"^credit gate fails before row (\d+)"),                             # [51]
    "start": re.compile(r"^row (\d+) send start$"),                                             # [52]
    "end": re.compile(r"^row (\d+) send end: rc=(\S+) minutes=(-?\d+)"),                        # [61]
    "keyref": re.compile(r"^row (\d+): key refusal ended the song"),                            # [66]
    "rc3": re.compile(r"^row (\d+) rc 3 \(cap or refusal stop\), not resent"),                  # [71]
    "alarm": re.compile(r"^TAIL ALARM: row (\d+) charged > 6\.00"),                             # [64]
    "stop": re.compile(r"^STOP: (.*)$"),                                                        # [21]
    "switched": re.compile(r"^DISCLOSURE \(register\): T2 row (\d+) stopped on .* HTTP 400 on ([^;]+);"),  # ks.sh 20
    "kswfail": re.compile(r"^key switch: (.*)$"),                                               # ks.sh 10,11,15,19
    "blockend": re.compile(r"^T2 block (\d+) end: (\d+) of 4 rows run"),                        # [73]
    "sessend": re.compile(r"^T2 blocks (\d+)\.\.(\d+) END: songs (\d+), stops (\d+)"),           # [79]
}


def next_key(label):
    """ks.sh order 2->3->4->5: next label with the trailing number + 1."""
    m = re.match(r"^(.*?)(\d+)$", label or "")
    return f"{m.group(1)}{int(m.group(2)) + 1}" if m else None


def parse_lines(lines, start_keys=None):
    """start_keys: {session number (1-based): key label at that session's start}; the driver never logs it."""
    start_keys = start_keys or {}
    sessions, rows, ignored, stale = [], [], [], 0
    sends = {}                 # row -> number of 'send start' lines so far (= attempt)
    sess = row = None
    key = src = None
    batch = {}                 # block -> preceding MIDI batch (this session)
    row_block = {}             # row -> block, from the block start line's row list (this session)

    def rec(n):
        nonlocal row
        if row is None or row["row"] != n or row["session"] != sess["session"]:
            row = {"row": n, "session": sess["session"], "block": None, "status": "logged", "attempt": None,
                   "key": key, "key_source": src, "start": None, "end": None, "rc": None, "minutes": None,
                   "preceding_midi_batch": None, "cell": None, "stop_reason": []}
            b = row_block.get(n)
            if b is not None:
                row.update(block=b, preceding_midi_batch=batch.get(b))
            rows.append(row)
        return row

    for i, raw in enumerate(lines, 1):
        line = raw.rstrip("\r\n")
        m = STAMP.match(line)
        if not m:
            ignored.append(i)  # raw dry-run tail (t2run.sh [47]) or other unstamped text: not read
            continue
        t, msg = m.groups()
        if STALE.search(msg):
            stale += 1
            msg = msg[:STALE.search(msg).start()].rstrip(" ;|")  # drop the field and everything after it
        hit = next(((k, p.match(msg)) for k, p in P.items() if p.match(msg)), (None, None))
        kind, g = hit
        if kind == "session":
            n = len(sessions) + 1
            key = start_keys.get(n)
            src = "given" if key else None
            sess = {"session": n, "start": t, "first_block": int(g[1]), "last_block": int(g[2]), "end": None,
                    "songs": None, "stops": None, "stop": None, "key_at_start": key}
            sessions.append(sess)
            row, batch, row_block = None, {}, {}
            continue
        if sess is None:
            ignored.append(i)
            continue
        if kind == "block":
            batch[int(g[1])] = g[3]
            row_block.update({int(x): int(g[1]) for x in g[2].split()})
        elif kind in ("skipped", "timestop", "dryrun", "config", "gatefail", "start", "end", "keyref", "rc3", "alarm"):
            r = rec(int(g[1]))
            if kind == "skipped":
                r["status"] = "skipped"
            elif kind == "timestop":
                r["status"] = "not_started"
                r["stop_reason"].append("time stop (Sat 22:30)")
            elif kind == "dryrun":
                r["status"] = "dry_run_refused"
                r["stop_reason"].append(f"dry run refused rc={g[2]}")
            elif kind == "config":
                r.update(block=int(g[2]), preceding_midi_batch=batch.get(int(g[2])))
                r["cell"] = {"brief": g[3], "seed": int(g[4]), "role_max_tokens": int(g[5]), "role_tool_turns": int(g[6])}
            elif kind == "gatefail":
                r["status"] = "gate_failed"
                r["stop_reason"].append("credit gate fails")
            elif kind == "start":
                sends[r["row"]] = sends.get(r["row"], 0) + 1
                r.update(status="sent", attempt=sends[r["row"]], start=t, key=key, key_source=src)
            elif kind == "end":
                r.update(end=t, rc=g[2], minutes=int(g[3]))
            elif kind == "keyref":
                r["stop_reason"].append("key refusal")
            elif kind == "rc3":
                r["stop_reason"].append("rc 3 (cap or refusal stop)")
            elif kind == "alarm":
                r["stop_reason"].append("tail alarm > 6.00 (lane paused, exit 6)")
                sess["stop"] = "tail alarm"
        elif kind == "switched":
            n, k = int(g[1]), g[2].strip()
            for r in rows:
                if r["session"] == sess["session"] and r["row"] == n and r["status"] == "sent":
                    r.update(key=k, key_source="ks.sh disclosure line")
            key, src = next_key(k), f"next after {k} (switch at row {n})"
        elif kind in ("stop", "kswfail", "reserve"):
            why = "reserve share reached 100.00: study ends" if kind == "reserve" else (
                "key switch: " + g[1] if kind == "kswfail" else g[1])
            sess["stop"] = sess["stop"] or why
            if kind == "stop" and row is not None and row["status"] == "sent" and row["end"] is not None:
                row["stop_reason"].append("STOP: " + why)
        elif kind == "blockend":
            pass
        elif kind == "sessend":
            sess.update(end=t, songs=int(g[3]), stops=int(g[4]))
        else:
            ignored.append(i)  # lead hand lines and anything else: not read
    return {"sessions": sessions, "rows": rows, "ignored_line_numbers": ignored, "stale_env_fields_dropped": stale}


def parse(path, start_keys=None):
    with open(path, encoding="utf-8", errors="replace", newline="") as f:
        return parse_lines(f.read().splitlines(), start_keys)


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    keys = {}
    while "--start-key" in a:
        j = a.index("--start-key")
        s, lab = a[j + 1].split("=", 1)
        keys[int(s)] = lab
        del a[j:j + 2]
    print(json.dumps(parse(a[0], keys), indent=1, sort_keys=True))
