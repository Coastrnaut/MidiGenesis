# Load every findings row (research/paper docs/lab/paper/findings) with a short reference "<RP>#n" (base table row n)
# or "<RP>a#n" (addenda row n). Same row set and #2 duplicate keying as rp-split/all-rows-frozen.tsv.
import csv, glob, os, re, sys, collections
import importlib.util
_s = importlib.util.spec_from_file_location("pilotrows", os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pilot", "work", "rows.py"))
_m = importlib.util.module_from_spec(_s); _s.loader.exec_module(_m); code = _m.code  # pilot alias codes
csv.field_size_limit(10**9)
FIND = os.path.join(os.path.dirname(__file__), "..", "..", "..", "paper", "findings")
LANES = {  # lane -> list of (table, first_row, last_row); rows already in the pilot map are excluded
    "L1": [("RP-252", 1, 1075)], "L2": [("RP-252", 1076, 99999)],
    "L3": [("RP-257", 1, 99999), ("RP-250", 1, 99999)],
    "L4": [("RP-255", 1, 99999), ("RP-255-addenda", 1, 99999), ("RP-249", 1, 99999), ("RP-249-addenda", 1, 99999)],
    "L5": [("RP-247", 1, 99999), ("RP-247-addenda", 1, 99999), ("RP-254", 1, 99999), ("RP-254-addenda", 1, 99999)],
    "L6": [(t, 1, 99999) for rp in ("RP-253", "RP-256", "RP-258") for t in (rp, rp + "-addenda")],
    "L7": "rest",
}
def ref(table, n):
    return table[3:6] + ("a" if table.endswith("addenda") else "") + "#" + str(n)
def all_rows():
    seen = collections.Counter(); out = []
    for f in sorted(glob.glob(os.path.join(FIND, "RP-*.tsv"))):
        t = os.path.basename(f)[:-4]
        if t.endswith("-outcomes"): continue
        for n, r in enumerate(csv.DictReader(open(f, encoding="utf-8", newline=""), delimiter="\t"), 1):
            k = r["row_key"]; seen[k] += 1
            r["key"] = k if seen[k] == 1 else f"{k}#{seen[k]}"
            r["table"] = t; r["parent"] = t[:6]; r["n"] = n; r["ref"] = ref(t, n); r["code"] = code(r)
            out.append(r)
    return out
def pilot_keys():
    p = os.path.join(os.path.dirname(__file__), "..", "pilot", "pilot-map.tsv")
    return {l.split("\t")[0] for l in open(p, encoding="utf-8").read().splitlines()[1:] if l}
def lane_rows(lane, rows=None):
    # 12-12 speed-up: each lane is halved; "<LANE>" is the first half, "<LANE>b" the second half
    if lane.endswith("b"):
        full = _lane_rows(lane[:-1], rows); return full[(len(full) + 1) // 2:]
    full = _lane_rows(lane, rows); return full[:(len(full) + 1) // 2]
def _lane_rows(lane, rows=None):
    rows = rows or all_rows(); pk = pilot_keys()
    named = {t for v in LANES.values() if v != "rest" for t, _, _ in v}
    def inl(r):
        if LANES[lane] == "rest": return r["table"] not in named
        return any(r["table"] == t and a <= r["n"] <= b for t, a, b in LANES[lane])
    return [r for r in rows if inl(r) and not (r["table"] in ("RP-250", "RP-252", "RP-257") and r["key"] in pk)]
if __name__ == "__main__":  # python -I lanerows.py L3 [first last]  -> one line per row of the lane
    rs = lane_rows(sys.argv[1]); a, b = (int(sys.argv[2]), int(sys.argv[3])) if len(sys.argv) > 3 else (1, len(rs))
    print(f"# lane {sys.argv[1]}: {len(rs)} rows; showing {a}-{b}", file=sys.stderr)
    for i, r in enumerate(rs[a - 1:b], a):
        sp = r["source_path"].replace("docs/lab/", "~")
        print(f'{i}|{r["ref"]}|{r["code"]}|{sp}:{r["lines"]}|{r["subtype"][2:]}|{r["summary"]}|W:{r.get("would_change_if","")[:60]}')
