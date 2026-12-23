"""List the parts of MGL plans whose register or section length is below the measured limit of their engine.

python -I scan64.py LIMITS.md PLAN.mgl [PLAN.mgl ...]      (python -I scan64.py --self LIMITS.md runs the planted cases)
Reading only. Limits: docs/lab/reference/catalog/engine-limits.md. A part without REGISTER uses its instrument's range
and is listed as "no register". ROLE and PROGRAM are not checked; comments are cut."""
import re, sys
STEP = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)

def midi(p):
    m = re.fullmatch(r"([A-G])(#|b|)(-?\d+)", p)
    return 12 * (int(m[3]) + 1) + STEP[m[1]] + {"#": 1, "b": -1, "": 0}[m[2]]

def limits(path):
    out = {}
    for line in open(path, encoding="utf-8"):
        m = re.match(r"\| `(\w+)` \| \w+ \| (\w+) \| (\w+) / ", line)
        if m: out[m[1]] = tuple(999 if v == "none" else int(v) for v in m.groups()[1:])
    return out

def block(text, i):
    """The text between the brace at i and its partner."""
    depth, j = 0, i
    while True:
        depth += {"{": 1, "}": -1}.get(text[j], 0)
        j += 1
        if depth == 0: return text[i + 1:j - 1]

def scan(text, lim):
    text = re.sub(r"//[^\n]*", "", text)
    secs = {m[1]: int(m[2]) for m in re.finditer(r"\bSECTION\s+(\w+)\s+(\d+)\s+BARS?\b", text)}
    cells, bad, free = 0, [], []
    for m in re.finditer(r"\bTRACK\s+(\w+)\s*\{", text):
        body = block(text, m.end() - 1)
        inner = {n[1]: block(body, n.end() - 1) for n in re.finditer(r"\bIN\s+(\w+)\s*\{", body)}
        own = body
        for b in inner.values(): own = own.replace("{" + b + "}", "")
        eng, reg = re.search(r"\bENGINE\s+(\w+)", own), re.search(r"\bREGISTER\s+(\S+?)\.\.([A-G][#b]?-?\d+)", own)
        only = re.search(r"\bSECTIONS\s+([\w,\s]+?)\s*(?:;|$)", own)
        names = [s for s in re.split(r"[,\s]+", only[1]) if s in secs] if only else list(secs)
        span = midi(reg[2]) - midi(reg[1]) if reg else None
        for s in names:
            sub = inner.get(s, "")
            if re.search(r"\bMUTE\b", sub): continue
            e = re.search(r"\bENGINE\s+(\w+)", sub) or (None if re.search(r"\b(THEME|PHRASE)\b", sub) else eng)
            if not e: continue
            cells += 1
            bars, width = lim.get(e[1], (999, 999))
            if secs[s] < bars or (span is not None and span < width): bad.append((m[1], s, e[1], secs[s], span, bars, width))
            if span is None: free.append((m[1], s, e[1], secs[s], width))
    return cells, bad, free

if __name__ == "__main__":
    if sys.argv[1] == "--self":
        lim = limits(sys.argv[2])
        plan = "SECTION A 4 BARS { }\nSECTION B 4 BARS { }\nTRACK BASS { ENGINE bass_walking; REGISTER C2..%s; IN B { %s } }"
        assert [b[:2] for b in scan(plan % ("G2", ""), lim)[1]] == [("BASS", "A"), ("BASS", "B")]
        assert scan(plan % ("C4", ""), lim)[1] == []
        assert [b[1] for b in scan(plan % ("G2", "MUTE"), lim)[1]] == ["A"]
        assert [b[1] for b in scan(plan % ("C4", "ENGINE af_ground_bass"), lim)[1]] == ["B"]
        print("planted cases: 4 of 4 as expected;", len(lim), "engines with limits")
    else:
        lim, tot = limits(sys.argv[1]), [0, 0, 0]
        for p in sys.argv[2:]:
            c, b, f = scan(open(p, encoding="utf-8").read(), lim)
            tot = [tot[0] + c, tot[1] + len(b), tot[2] + len(f)]
            for x in b: print(p.replace("\\", "/").split("/")[-1], "BELOW track %s section %s engine %s: %s bars, span %s; limit %s bars, span %s" % x)
            wide = [x for x in f if x[4] > 12]
            for x in wide: print(p.replace("\\", "/").split("/")[-1], "NO REGISTER, wide limit:", x)
        print("plans %d, engine cells %d, below a limit %d, without REGISTER %d" % (len(sys.argv) - 2, *tot))
