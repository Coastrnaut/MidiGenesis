"""E49: write again, in plain Python, the sentences that the fuzz tool made (rules copied from src/mgl/grammar_fuzz.cpp and
src/core/random.cpp at 3190b5597), and print the four that the parser rejected. No product program runs.
Use: python -I e49_sentences.py <mgl-1.grammar.json of that commit> <.../E49-r2/E-49>
Check: for each recorded call the number of valid sentences and the two coverage shares must come out the same."""
import json, sys
M = (1 << 64) - 1
rotl = lambda x, k: ((x << k) | (x >> (64 - k))) & M
def splitmix(x):
    x = (x + 0x9E3779B97F4A7C15) & M; z = x
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & M; z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & M
    return x, z ^ (z >> 31)
class Rng:
    def __init__(s, seed):
        s.seed, s.s, st = seed, [], seed
        for _ in range(4): st, v = splitmix(st); s.s.append(v)
    def sub(s, name):
        h = 1469598103934665603
        for c in name.encode(): h = ((h ^ c) * 1099511628211) & M
        return Rng(splitmix(s.seed ^ rotl(h, 17) ^ 0xD1B54A32D192ED03)[1])
    def next(s):
        a = s.s; r = (rotl(a[1] * 5 & M, 7) * 9) & M; t = (a[1] << 17) & M
        a[2] ^= a[0]; a[3] ^= a[1]; a[1] ^= a[2]; a[0] ^= a[3]; a[2] ^= t; a[3] = rotl(a[3], 45); return r
    def below(s, n):
        th = ((1 << 64) - n) % n
        while True:
            r = s.next()
            if r >= th: return r % n
    def range(s, a, b): return a + s.below(b - a + 1)
    def chance(s, p): return (s.next() >> 11) / 9007199254740992.0 < p
    def shuffle(s, v):
        for i in range(len(v), 1, -1):
            j = s.below(i); v[i - 1], v[j] = v[j], v[i - 1]
CLS = {"Integer", "Decimal", "Fraction", "String", "Identifier", "Symbol", "Keyword"}
class Parse:                                       # right-hand side -> tree (kind, text, quote, kids, ids)
    def __init__(s, t): s.t, s.i = t, 0
    def at(s, c):
        while s.i < len(s.t) and s.t[s.i] in " \t\r\n": s.i += 1
        return s.i < len(s.t) and s.t[s.i] == c
    def alt(s):
        b = [s.seq()]
        while s.at("|"): s.i += 1; b.append(s.seq())
        return b[0] if len(b) == 1 else {"k": "Alt", "kids": b}
    def seq(s):
        b = [s.item()]
        while s.at(","): s.i += 1; b.append(s.item())
        return b[0] if len(b) == 1 else {"k": "Seq", "kids": b}
    def item(s):
        s.at(" "); c = s.t[s.i]
        if c in "\"'":
            e = s.t.index(c, s.i + 1); w = s.t[s.i + 1:e]; s.i = e + 1; return {"k": "Term", "q": c, "t": w, "kids": []}
        if c in "[{(":
            s.i += 1; x = s.alt(); assert s.at({"[": "]", "{": "}", "(": ")"}[c]); s.i += 1
            return x if c == "(" else {"k": "Opt" if c == "[" else "Rep", "kids": [x]}
        j = s.i
        while j < len(s.t) and (s.t[j].isalnum() or s.t[j] == "_"): j += 1
        w = s.t[s.i:j]; s.i = j; return {"k": "Term", "q": "", "t": w, "kids": []}
PR = json.load(open(sys.argv[1], encoding="utf8"))["productions"]
BY = {p["name"]: p for p in PR}; TREE, IDS, OPENS = {}, {}, {}
def number(n, p, c):
    if n["k"] == "Alt":
        n["ids"] = [f"{p}#{c[0] + i}" for i in range(len(n["kids"]))]; c[0] += len(n["kids"]); IDS[p] += n["ids"]
    for k in n["kids"]: number(k, p, c)
rep = lambda n: n["k"] == "Rep" or any(rep(k) for k in n["kids"])
for p in PR: TREE[p["name"]] = Parse(p["rhs"]).alt(); IDS[p["name"]] = []; number(TREE[p["name"]], p["name"], [0]); OPENS[p["name"]] = rep(TREE[p["name"]])
INF = 1 << 20; H = {p["name"]: INF for p in PR}
def height(n):
    if n["k"] == "Term": return 0 if n["q"] or n["t"] in CLS else (INF if H.get(n["t"], INF) >= INF else H[n["t"]] + 1)
    if n["k"] in ("Opt", "Rep"): return 0
    return (max if n["k"] == "Seq" else min)(height(k) for k in n["kids"])
ch = True
while ch:
    ch = False
    for p in PR:
        h = height(TREE[p["name"]])
        if h < H[p["name"]]: H[p["name"]] = h; ch = True
class Derive:
    def __init__(s, mode, seen, rng): s.mode, s.seen, s.r = mode, seen, rng; s.toks, s.alts, s.prods, s.undo, s.scopes, s.bytes, s.last, s.prev = [], [], [], [], [set()], 0, "", 0
    def mark(s): return len(s.toks), len(s.alts), len(s.prods), len(s.undo), s.bytes, s.last, s.prev
    def back(s, m):
        del s.toks[m[0]:], s.alts[m[1]:], s.prods[m[2]:]
        while len(s.undo) > m[3]: i, w = s.undo.pop(); s.scopes[i].discard(w)
        s.bytes, s.last, s.prev = m[4:]
    def emit(s, t): s.bytes += len(t) + 1; s.toks.append(t)
    def pick(s, v): return v[s.r.below(len(v))]
    def num(s, v): s.prev = v; return str(v)
    def term(s, c, p):
        k, P, R = s.last, s.pick, s.r.range
        if c == "Integer":
            if p == "number": return s.num(P([90, 100, 120, 132]) if k == "TEMPO" else P([1, 2, 4]) if k == "=" else R(0, 1))
            if p == "interval_step": return s.num(P([-5, -3, -2, -1, 1, 2, 3, 4]))
            if p == "ratio": return s.num(P([2, 3]))
            if p == "beat": return s.num(R(1, 4))
            if k == "MGL": return s.num(1)
            if k == "PPQ": return s.num(P([96, 480, 960]))
            if k == "SECTION": return s.num(P([2, 4, 8]))
            if k == "TRANSPOSE": return s.num(P([-7, -5, -2, 2, 5, 7]))
            if k == "..": return s.num(s.prev + R(1, 2))
            lo, hi = {"BAR": (1, 4), "BARS": (1, 2), "CHANNEL": (1, 16), "PROGRAM": (0, 127), "VELOCITY": (40, 120), "CC": (0, 127), "=": (0, 127), "BEND": (-512, 512), "FRAGMENT": (1, 2)}.get(k, (1, 4))
            return s.num(R(lo, hi))
        if c == "Decimal": return P(["88.5", "101.5"]) if k == "TEMPO" else P(["0.5", "0.25"]) if k == "=" else P(["0.2", "0.4", "0.6", "0.8"])
        if c == "Fraction": return P({"meter": ["4/4", "3/4", "6/8", "7/8"], "beat": ["3/2", "5/2"], "ratio": ["3/2", "1/2"]}.get(p, ["1/4", "1/8", "1/2", "1/16", "1/8."]))
        if c == "String": return P(['"Fuzz Song"', '"Night Bus"'])
        if c == "Symbol": return P({"chord": ["C/E", "G/B", "F#m", "Bb/D"], "tonic_mode": ["F#_DORIAN", "F#_MINOR", "C#_MINOR"]}.get(p, ["F#3", "C#5", "F#4", "G#4"]))
        if c == "Keyword": return P(["BPM", "BEAT", "LENGTH"])
        t = {"chord": ["C", "Dm", "Em", "F", "G", "Am", "G7", "Dm7"], "repeat_count": ["x2", "x3", "x4"], "tonic_mode": ["C_MAJOR", "A_MINOR", "D_DORIAN", "G_MAJOR"],
             "pitch": ["C4", "D4", "E4", "G4", "A4", "C5", "E5", "G3", "A3", "C3"], "word": ["VERSE", "CHORUS", "INTRO", "OUTRO", "BASS", "PIANO", "LEAD", "PAD"], "param": ["density", "length", "rate", "octave_jump"]}
        if p in t: return P(t[p])
        if p == "follow": return "main"
        if k == "ENGINE": return P(["bass_octave", "comp_block", "arp_up", "pad_voice_led"])
        if p == "name":
            if k in ("SECTION", "IN", "SECTIONS", ","): return P(["A", "B", "VERSE_1"])
            if k in ("THEME", "FROM"): return P(["MAIN", "HOOK"])
            if k == "PHRASE": return P(["LINE", "CELL"])
            if k == "TRACK": return P(["LEAD", "BASS", "KEYS"])
            if k == "HARMONY": return "main"
            if k == "INSTRUMENT": return P(["electric_bass", "piano"])
            return P(["MAIN", "A", "LEAD"])
        return "main"
    def node(s, n, p, d, own):
        k = n["k"]
        if k == "Term":
            t = n["t"]
            if n["q"]:
                if n["q"] == '"' and (t[0].isalpha() or t[0] == "_") and p["limits"].get(t) in ("once", "once_per_document"):
                    if t in s.scopes[own]: return False
                    s.scopes[own].add(t); s.undo.append((own, t))
                s.emit(t); s.last = t; return True
            if t in CLS: s.emit(s.term(t, p["name"])); return True
            return s.prod(t, d + 1)
        if k == "Seq": return all(s.node(x, p, d, own) for x in n["kids"])
        full = d >= 6 or s.bytes > 4096
        if k == "Opt":
            if full or not s.r.chance(0.5): return True
            m = s.mark()
            if not s.node(n["kids"][0], p, d, own): s.back(m)
            return True
        if k == "Rep":
            for _ in range(0 if full else s.r.range(0, 3)):
                m = s.mark()
                if not s.node(n["kids"][0], p, d, own): s.back(m); break
            return True
        o = list(range(len(n["kids"]))); s.r.shuffle(o)
        if full: o.sort(key=lambda b: height(n["kids"][b]))
        elif s.mode != "uniform": o.sort(key=lambda b: s.seen.get(n["ids"][b], 0) + s.alts.count(n["ids"][b]))
        for b in o:
            m = s.mark(); s.alts.append(n["ids"][b])
            if s.node(n["kids"][b], p, d, own): return True
            s.back(m)
        return False
    def prod(s, name, d):
        own = len(s.scopes) - 1; m = s.mark()
        if OPENS[name]: s.scopes.append(set())
        ok = s.node(TREE[name], BY[name], d, own)
        if OPENS[name]: s.scopes.pop()
        if not ok: s.back(m); return False
        s.prods.insert(m[2], name); return True
def campaign(seed, mode, cap=5000):
    r = Rng(seed).sub("mgl/grammar-fuzz/valid"); pc = {p["name"]: 0 for p in PR}; ac = {i: 0 for v in IDS.values() for i in v}
    out, fails, dead = [], {}, set()
    while len(out) < cap:
        best, tgt = None, None
        for p in PR:
            if p["name"] in dead: continue
            m = min([pc[p["name"]]] + [ac[i] for i in IDS[p["name"]]])
            if best is None or m < best: best, tgt = m, p["name"]
        if tgt is None or best >= 1: break
        x = Derive(mode, ac, r)
        if not x.prod(tgt, 0):
            fails[tgt] = fails.get(tgt, 0) + 1
            if fails[tgt] >= 50: dead.add(tgt)
            continue
        text = BY[tgt]["context"].replace("%s", " ".join(x.toks), 1)
        if len(text) > 4096 + 256: continue
        for n in x.prods: pc[n] += 1
        for a in x.alts: ac[a] += 1
        out.append((tgt, text, " ".join(x.toks)))
    return out, sum(v >= 1 for v in pc.values()) / len(pc), sum(v >= 1 for v in ac.values()) / len(ac)
if __name__ == "__main__":
    calls = json.load(open(sys.argv[2] + "/calls.json", encoding="utf8")); bad = {(c["seed"], c["index"]) for c in json.load(open(sys.argv[2] + "/counterexamples.json", encoding="utf8"))}
    same = n = 0; made = {}
    for c in calls:
        if c["mode"] not in ("grammar", "uniform"): continue
        out, a, b = campaign(c["seed"], "uniform" if c["mode"] == "uniform" else "coverage", c["cases_requested"]); n += 1
        same += (len(out), round(a, 9), round(b, 9)) == (c["valid"], round(c["production_coverage"], 9), round(c["alternative_coverage"], 9))
        if c["mode"] == "uniform": made[c["seed"]] = out
    print(f"calls with the same number of sentences and the same coverage: {same} of {n}")
    for seed, i in sorted(bad): print(f"\nseed {seed}, case {i}, rule {made[seed][i][0]}:\n{made[seed][i][1]}")
    def twice(text):                               # a PARAM name set twice inside one { } block?
        blocks, hit, w = [[]], False, text.split()
        for j, x in enumerate(w):
            if x == "{": blocks.append([])
            elif x == "}" and len(blocks) > 1: b = blocks.pop(); hit |= len(b) != len(set(b))
            elif x == "PARAM": blocks[-1].append(w[j + 1])
        return hit
    dup = {(s, i) for s, o in made.items() for i, (_, t, _) in enumerate(o) if twice(t)}
    print("uniform sentences:", sum(map(len, made.values())), " with a PARAM name twice in one block:", len(dup), " the same ones as the rejected ones:", dup == bad)
