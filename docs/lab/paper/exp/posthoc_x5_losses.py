"""POST HOC, EXPLORATORY (not preregistered): what the X5 roundtrip loses, and whether the decompiler says so.

For every X5 piece (original project vs its compile -> decompile -> compile `.rt.mgproj`) this reads the saved files,
takes the multiset difference of canonical note events (channel, onset, duration, pitch, velocity), and classifies each
lost event as a "same-pitch overlap" when, in the original project, another note on the same channel with the same
pitch overlaps it in time. It also counts added events.

With --exe it re-runs `mgl decompile` (offline, pinned binary) on each original into OUTDIR/decompile/ and keeps the
full stdout and stderr, so the decompiler messages can be categorised (the original run kept a 300-character tail).
usage: python -I posthoc_x5_losses.py RUNDIR OUTDIR [--exe PATH]
"""
import json
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import canonical_events, load_project  # noqa: E402


def overlap_index(p):
    """(channel, pitch) -> list of (onset, end) of every original note."""
    idx = defaultdict(list)
    for t in p["tracks"]:
        for n in t["notes"]:
            idx[(t.get("channel"), n[3])].append((n[1], n[1] + n[2]))
    return idx


def is_same_pitch_overlap(ev, idx):
    ch, on, dur, pitch, _vel = ev
    end = on + dur
    hits = 0
    for s, e in idx[(ch, pitch)]:
        if s < end and on < e:
            hits += 1
    return hits >= 2  # itself plus at least one other overlapping same-pitch note


def categorise(text):
    cats = Counter()
    for line in text.splitlines():
        line = line.strip()
        if not line:
            continue
        low = line.lower()
        if "overlap" in low or "drop" in low or "discard" in low or "lost" in low:
            cats["mentions overlap/drop/loss"] += 1
        elif "metadata" in low:
            cats["metadata entries not carried"] += 1
        elif "split" in low:
            cats["chord split at bar line"] += 1
        elif "recorded engine" in low or "kept exactly" in low:
            cats["recorded engines kept as notes"] += 1
        elif "rename" in low:
            cats["rename"] += 1
        elif low.startswith("wrote") or "written" in low:
            cats["output written"] += 1
        else:
            cats["other"] += 1
    return cats


def main() -> int:
    run, out = sys.argv[1], sys.argv[2]
    exe = os.path.abspath(sys.argv[sys.argv.index("--exe") + 1]) if "--exe" in sys.argv else None
    os.makedirs(out, exist_ok=True)
    rows = json.load(open(os.path.join(run, "x567_results.json"), encoding="utf-8"))["X5"]["rows"]
    res_rows, tot = [], Counter()
    all_msgs = Counter()
    for r in rows:
        name = r["piece"]
        orig_path = os.path.join(run, name.split("/")[0], name.split("/")[1] if name.startswith("mgl/")
                                 else name.split("/")[1] + "_prose_s1.mgproj")
        base = os.path.basename(orig_path).replace(".mgproj", "")
        rt_path = os.path.join(run, "x5", base + ".rt.mgproj")
        po, prt = load_project(orig_path), load_project(rt_path)
        a, b = Counter(canonical_events(po)), Counter(canonical_events(prt))
        lost, added = a - b, b - a
        idx = overlap_index(po)
        n_lost = sum(lost.values())
        n_ovl = sum(c for ev, c in lost.items() if is_same_pitch_overlap(ev, idx))
        row = {"piece": name, "events": sum(a.values()), "lost": n_lost, "lost_same_pitch_overlap": n_ovl,
               "added": sum(added.values()), "identical": n_lost == 0 and not added}
        if exe:
            d = os.path.join(out, "decompile")
            os.makedirs(d, exist_ok=True)
            pr = subprocess.run([exe, "mgl", "decompile", orig_path, "--out", os.path.join(d, base + ".mgl")],
                                capture_output=True, text=True)
            text = pr.stdout + "\n" + pr.stderr
            open(os.path.join(d, base + ".messages.txt"), "w", encoding="utf-8").write(text)
            cats = categorise(text)
            row["decompile_rc"] = pr.returncode
            row["decompile_message_categories"] = dict(cats)
            row["decompile_mentions_overlap_or_drop"] = bool(re.search(r"overlap|drop|discard|lost", text, re.I))
            all_msgs.update(cats)
        if not row["identical"]:
            tot["pieces_not_identical"] += 1
            tot["lost"] += n_lost
            tot["lost_same_pitch_overlap"] += n_ovl
            tot["added"] += row["added"]
            if exe and row["decompile_mentions_overlap_or_drop"]:
                tot["non_identical_pieces_whose_messages_mention_overlap_or_drop"] += 1
        res_rows.append(row)
    res = {"label": "post hoc, exploratory", "totals_over_non_identical": dict(tot),
           "message_categories_all_pieces": dict(all_msgs), "rows": res_rows}
    json.dump(res, open(os.path.join(out, "posthoc_x5_losses.json"), "w"), indent=1)
    print(json.dumps(res["totals_over_non_identical"], indent=1))
    print(json.dumps(res["message_categories_all_pieces"], indent=1))
    for row in res_rows:
        if not row["identical"]:
            print(row["piece"], row["lost"], row["lost_same_pitch_overlap"], row["added"],
                  row.get("decompile_mentions_overlap_or_drop"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
