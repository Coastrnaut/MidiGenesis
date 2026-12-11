"""b64: LP1 listening packet draw and blind codes (b5 Revision 2 sections 3 and 7; rulings §34 O-h, §44).

Standard library only. Run as:  python -I -B draw_codes.py --pairs pairs.csv --pool pool.csv --key KEY.json
                                    --packet-dir PACKET_DIR [--lanes M,T1,T1b,T2,RR,O-prod]

It reads two CSV files of song ids and never opens a song, an index, a result or a song folder.
  pairs.csv  pair_id,brief_id,seed_label,f_file,f_sha256,f_rc,o_file,o_sha256,o_rc,complete   (b5 2.1)
  pool.csv   lane,file,sha256   (one row per indexed song of a part B lane; only .mid rows are used)
It writes one file, the answer key, to --key. The key must lie outside --packet-dir and must not exist yet.
Stdout shows counts and hashes only, never a code-to-song mapping.

Random numbers: a copy of mg::RandomStream (src/core/random.cpp): xoshiro256** seeded through SplitMix64,
below(n) by rejection, shuffle() as RandomStream::shuffle (from the back). The draw stream (20261210) picks songs;
the order stream (20261211) sets sides, order and codes. Call order is pinned in runbook.md section 6.
Exit codes as the studio table: 0 ok, 2 usage, 3 I/O, 5 validation, 7 refused.
"""
import argparse, csv, hashlib, io, json, os, re, sys

MASK = (1 << 64) - 1
ALPHABET = "23456789ABCDEFGHJKMNPQRSTUVWXYZ"   # b5 section 7: no 0, O, 1, I, L
DEFAULT_LANES = "M,T1,T1b,T2,RR,O-prod"         # b5 section 2 item 2, config order
PAIR_COLS = ["pair_id", "brief_id", "seed_label", "f_file", "f_sha256", "f_rc",
             "o_file", "o_sha256", "o_rc", "complete"]
POOL_COLS = ["lane", "file", "sha256"]
HEX64 = re.compile(r"^[0-9a-f]{64}$")


class Stop(Exception):
    def __init__(self, code, msg):
        super().__init__(msg)
        self.code = code


def splitmix64(state):
    state = (state + 0x9E3779B97F4A7C15) & MASK
    z = state
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK
    return state, z ^ (z >> 31)


def rotl(x, k):
    return ((x << k) | (x >> (64 - k))) & MASK


class RandomStream:
    def __init__(self, seed):
        st, self.s = seed & MASK, []
        for _ in range(4):
            st, v = splitmix64(st)
            self.s.append(v)

    def next(self):
        s = self.s
        result = (rotl((s[1] * 5) & MASK, 7) * 9) & MASK
        t = (s[1] << 17) & MASK
        s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3]; s[2] ^= t
        s[3] = rotl(s[3], 45)
        return result

    def below(self, bound):
        if bound <= 0:
            raise ValueError("below(0)")
        threshold = ((1 << 64) - bound) % bound
        while True:
            r = self.next()
            if r >= threshold:
                return r % bound

    def shuffle(self, v):                     # RandomStream::shuffle, from the back
        for i in range(len(v), 1, -1):
            j = self.below(i)
            v[i - 1], v[j] = v[j], v[i - 1]

    def partial_draw(self, v, k):              # pinned partial Fisher-Yates, from the front
        v = list(v)
        for i in range(min(k, len(v))):
            j = i + self.below(len(v) - i)
            v[i], v[j] = v[j], v[i]
        return v[:k]


def blocked(p):
    return "holdout" in str(p).lower()


def inside(path, folder):
    a = os.path.normcase(os.path.realpath(os.path.abspath(path)))
    b = os.path.normcase(os.path.realpath(os.path.abspath(folder)))
    try:
        return os.path.commonpath([a, b]) == b
    except ValueError:                         # different drives
        return False


def read_csv(path, cols):
    try:
        raw = open(path, "rb").read()
    except OSError as e:
        raise Stop(3, f"cannot read {path}: {e}")
    rows = list(csv.DictReader(io.StringIO(raw.decode("utf-8-sig"), newline="")))
    if not rows and cols:
        head = raw.decode("utf-8-sig").splitlines()[:1]
        if not head or [c.strip() for c in head[0].split(",")] != cols:
            raise Stop(5, f"{path}: header must be {','.join(cols)}")
        return [], hashlib.sha256(raw).hexdigest()
    missing = [c for c in cols if c not in rows[0]]
    if missing:
        raise Stop(5, f"{path}: missing columns {missing}")
    for r in rows:
        if None in r or any(v is None for v in r.values()):
            raise Stop(5, f"{path}: ragged row {r}")
        for k in cols:
            r[k] = r[k].strip()
            if blocked(r[k]):
                raise Stop(7, f"{path}: a row names a forbidden path")
    return rows, hashlib.sha256(raw).hexdigest()


def check_pairs(rows):
    seen = set()
    for r in rows:
        key = (r["brief_id"], r["seed_label"])
        if not r["pair_id"] or not r["brief_id"] or not r["seed_label"] or key in seen:
            raise Stop(5, f"pairs: empty or duplicate brief/seed {key}")
        seen.add(key)
        if r["complete"] not in ("yes", "no"):
            raise Stop(5, f"pairs: complete must be yes or no ({r['pair_id']})")
        if r["complete"] == "yes":
            for side in ("f", "o"):
                if r[f"{side}_rc"] != "0" or not HEX64.match(r[f"{side}_sha256"]) \
                        or not r[f"{side}_file"].lower().endswith(".mid"):
                    raise Stop(5, f"pairs: complete row {r['pair_id']} needs rc 0, a .mid file and a sha256")
        if r["complete"] == "yes" and r["f_sha256"] == r["o_sha256"]:
            raise Stop(5, f"pairs: {r['pair_id']} has the same song on both sides")


def mapping_sha256(lines):
    """sha256 of the sorted 'packet file name<TAB>source sha256' lines, LF-joined with a final LF.
    Lets the operator compare this key with the packet tool's key without reading either (runbook step 9)."""
    return hashlib.sha256(("\n".join(sorted(lines)) + "\n").encode("utf-8")).hexdigest()


def draw(pairs, pool, lanes, draw_seed, order_seed, a_max=20, b_size=10):
    log = []
    d, o = RandomStream(draw_seed), RandomStream(order_seed)
    # Part A steps 1-3 (draw stream)
    groups = {}
    for r in pairs:
        if r["complete"] == "yes":
            groups.setdefault(r["brief_id"], []).append(r)
    chosen = []
    for brief in sorted(groups, key=lambda b: b.encode("utf-8")):
        g = sorted(groups[brief], key=lambda r: r["seed_label"].encode("utf-8"))
        chosen.append(g[d.below(2)] if len(g) == 2 else g[0])
    dropped = sorted({r["brief_id"] for r in pairs} - set(groups), key=lambda b: b.encode("utf-8"))
    if dropped:
        log.append(f"part A briefs with no complete pair: {len(dropped)}")
    if len(chosen) > a_max:
        chosen = sorted(d.partial_draw(chosen, a_max), key=lambda r: r["brief_id"].encode("utf-8"))
    n = len(chosen)
    # Part B steps 1-5 (draw stream)
    used = {r["f_sha256"] for r in chosen} | {r["o_sha256"] for r in chosen}
    by_lane, seen_sha, dups, skipped = {l: [] for l in lanes}, {}, [], 0
    for lane in lanes:
        rows = sorted((r for r in pool if r["lane"] == lane), key=lambda r: r["file"].encode("utf-8"))
        for r in rows:
            if not r["file"].lower().endswith(".mid"):
                skipped += 1
                continue
            if not HEX64.match(r["sha256"]):
                raise Stop(5, f"pool: bad sha256 for a {lane} row")
            if r["sha256"] in used:
                continue
            if r["sha256"] in seen_sha:
                dups.append({"lane": lane, "file": r["file"], "sha256": r["sha256"], "kept_in": seen_sha[r["sha256"]]})
                continue
            seen_sha[r["sha256"]] = lane
            by_lane[lane].append(r)
    present = [l for l in lanes if by_lane[l]]
    if len(present) > b_size:
        keep = set(d.partial_draw(present, b_size))
        present = [l for l in present if l in keep]
    picks = []
    for lane in present:
        picks.append(by_lane[lane][d.below(len(by_lane[lane]))])
    rest = [r for l in lanes for r in by_lane[l] if r not in picks]
    picks += d.partial_draw(rest, max(0, b_size - len(picks)))
    # Order stream: sides, part A order, part B order, then codes
    sides = ["O_on_A"] * (n // 2) + ["O_on_B"] * (n - n // 2)
    o.shuffle(sides)
    trials = list(zip(chosen, sides))
    o.shuffle(trials)
    o.shuffle(picks)
    codes = set()

    def new_code():
        while True:
            c = "".join(ALPHABET[o.below(len(ALPHABET))] for _ in range(6))
            if c not in codes:
                codes.add(c)
                return c

    part_a = []
    for i, (r, side) in enumerate(trials, 1):
        t, c = f"A{i:02d}", new_code()
        f = {"arm": "F", "file": r["f_file"], "sha256": r["f_sha256"]}
        ob = {"arm": "O", "file": r["o_file"], "sha256": r["o_sha256"]}
        a, b = (ob, f) if side == "O_on_A" else (f, ob)
        part_a.append({"trial": t, "code": c, "pair_id": r["pair_id"], "brief_id": r["brief_id"],
                       "seed_label": r["seed_label"], "o_side": side[-1], "side_a": a, "side_b": b,
                       "file_a": f"{t}_{c}_A.wav", "file_b": f"{t}_{c}_B.wav"})
    part_b = []
    for i, r in enumerate(picks, 1):
        t, c = f"B{i:02d}", new_code()
        part_b.append({"item": t, "code": c, "lane": r["lane"], "file": r["file"], "sha256": r["sha256"],
                       "filename": f"{t}_{c}.wav"})
    selection = {"part_a": sorted(r["pair_id"] for r in chosen), "part_b": sorted(r["sha256"] for r in picks)}
    lines = [f"{t['file_a']}\t{t['side_a']['sha256']}" for t in part_a] + \
            [f"{t['file_b']}\t{t['side_b']['sha256']}" for t in part_a] + \
            [f"{b['filename']}\t{b['sha256']}" for b in part_b]
    return {
        "part_a_n": n, "part_a_o_on_side_a": sides.count("O_on_A"), "part_b_n": len(picks),
        "part_b_lanes_present": present, "part_b_pool_size": sum(len(v) for v in by_lane.values()),
        "part_b_non_mid_rows_skipped": skipped, "part_b_duplicates_dropped": dups,
        "part_a_briefs_dropped": dropped, "selection_sha256": hashlib.sha256(
            json.dumps(selection, sort_keys=True).encode("ascii")).hexdigest(),
        "mapping_sha256": mapping_sha256(lines),
        "log": log, "part_a": part_a, "part_b": part_b}


def main(argv=None):
    p = argparse.ArgumentParser(description="LP1 draw and blind codes (b5 sections 3 and 7)")
    p.add_argument("--pairs", required=True)
    p.add_argument("--pool", required=True)
    p.add_argument("--key", required=True, help="answer key path, outside the packet folder")
    p.add_argument("--packet-dir", required=True, help="the listening folder; the key may not be inside it")
    p.add_argument("--lanes", default=DEFAULT_LANES)
    p.add_argument("--draw-seed", type=int, default=20261210)
    p.add_argument("--order-seed", type=int, default=20261211)
    try:
        a = p.parse_args(argv)
    except SystemExit as e:
        return 2 if e.code else 0
    try:
        for path in (a.pairs, a.pool, a.key, a.packet_dir):
            if blocked(path):
                raise Stop(7, "a forbidden path was given; nothing was read")
        if inside(a.key, a.packet_dir):
            raise Stop(7, "listen.key_inside: the key must be written outside the packet folder")
        if os.path.exists(a.key):
            raise Stop(7, "the key already exists; it is never overwritten")
        lanes = [l.strip() for l in a.lanes.split(",") if l.strip()]
        if not lanes or len(set(lanes)) != len(lanes):
            raise Stop(2, "--lanes needs distinct lane names")
        pairs, pairs_sha = read_csv(a.pairs, PAIR_COLS)
        pool, pool_sha = read_csv(a.pool, POOL_COLS)
        check_pairs(pairs)
        unknown = sorted({r["lane"] for r in pool} - set(lanes))
        if unknown:
            raise Stop(5, f"pool: lanes not in --lanes: {unknown}")
        res = draw(pairs, pool, lanes, a.draw_seed, a.order_seed)
        key = {"schema": "lp1-draw-key.v1", "tool": "agents-1210b/b64/draw_codes.py",
               "draw_seed": a.draw_seed, "order_seed": a.order_seed, "lanes": lanes,
               "pairs_csv_sha256": pairs_sha, "pool_csv_sha256": pool_sha, **res}
        os.makedirs(os.path.dirname(os.path.abspath(a.key)), exist_ok=True)
        body = (json.dumps(key, indent=1, ensure_ascii=True) + "\n").encode("ascii")
        with open(a.key, "xb") as fh:
            fh.write(body)
    except Stop as e:
        print(f"refused ({e.code}): {e}", file=sys.stderr)
        return e.code
    print(f"draw_seed={a.draw_seed} order_seed={a.order_seed}")
    print(f"pairs_csv_sha256={pairs_sha}\npool_csv_sha256={pool_sha}")
    print(f"part_a_n={res['part_a_n']} o_on_side_a={res['part_a_o_on_side_a']} part_b_n={res['part_b_n']} "
          f"lanes_present={len(res['part_b_lanes_present'])} duplicates_dropped={len(res['part_b_duplicates_dropped'])}")
    print(f"selection_sha256={res['selection_sha256']}\nmapping_sha256={res['mapping_sha256']}")
    print(f"key_sha256={hashlib.sha256(body).hexdigest()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
