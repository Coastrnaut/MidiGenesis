"""RP-363: how many ideas stated in a plan can be found in the notes of its MIDI file, and how many in other songs.

  python -X utf8 -I ideas.py MIDIGENESIS_OUT RUNS11_F1            tables; writes per-statement.csv beside this script
  python -X utf8 -I ideas.py MIDIGENESIS_OUT RUNS11_F1 --planted  removes one idea of each kind and shows what the rules see

The rules are fixed in ../stated-ideas-in-midi.md. Standard library only. Reads plan files and MIDI files, no prompt and no reply.
"""
import csv, hashlib, random, re, struct, sys, tempfile
from collections import Counter, defaultdict
from math import comb
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
KINDS = {1: "tune returns", 2: "tune returns changed", 3: "energy moves inside a section", 4: "energy step to next section", 5: "high point",
         6: "silent part", 7: "register", 8: "part busier or thinner", 9: "cadence", 10: "chords", 11: "word in a section's name"}
WORDS = {"RISE": "up", "BUILD": "up", "SWELL": "up", "LIFT": "up", "FADE": "down", "CLIMAX": "top", "PEAK": "top", "DROP": "more",
         "BREAK": "less", "BREAKDOWN": "less", "STOP": "less"}
MAJOR, MINOR = (0, 2, 4, 5, 7, 9, 11), (0, 2, 3, 5, 7, 8, 10)


# ---- MIDI: notes per track as [start, length, pitch, velocity], and the first tick of every bar ----

def read_midi(path):
    data = path.read_bytes()
    count, ppq = struct.unpack(">HH", data[10:14])
    at, tracks, metres = 14, {}, []
    for _ in range(count):
        size = struct.unpack(">I", data[at + 4:at + 8])[0]
        d, i, t, status, name, notes, open_, chan = data[at + 8:at + 8 + size], 0, 0, 0, "", [], defaultdict(list), None
        at += 8 + size

        def number():
            nonlocal i
            v = 0
            while True:
                b = d[i]; i += 1; v = v << 7 | b & 127
                if b < 128: return v
        while i < len(d):
            t += number()
            if d[i] >= 128: status = d[i]; i += 1
            if status == 255:
                kind = d[i]; i += 1; n = number(); body = d[i:i + n]; i += n
                if kind == 3: name = body.decode("utf-8", "replace")
                if kind == 88: metres.append((t, body[0], 2 ** body[1]))
            elif status in (240, 247): n = number(); i += n
            else:
                a = d[i]; i += 1; b = 0
                if status >> 4 not in (12, 13): b = d[i]; i += 1
                if status >> 4 == 9 and b:
                    chan = status & 15; note = [t, 0, a, b]; notes.append(note); open_[a].append(note)
                elif status >> 4 in (8, 9) and open_[a]:
                    note = open_[a].pop(0); note[1] = t - note[0]
        if notes or name: tracks.setdefault(name, {"channel": chan, "notes": []}); tracks[name]["notes"] += notes; tracks[name]["channel"] = chan if chan is not None else tracks[name]["channel"]
    for tr in tracks.values(): tr["notes"].sort()
    return {"ppq": ppq, "metres": sorted(set(metres)) or [(0, 4, 4)], "tracks": tracks}


def write_midi(song, path):
    def number(v):
        out = [v & 127]
        while v >> 7: v >>= 7; out.insert(0, v & 127 | 128)
        return bytes(out)

    def chunk(events):
        out, last = b"", 0
        for t, _, e in sorted(events): out += number(t - last) + e; last = t
        out += b"\0\xff\x2f\0"
        return b"MTrk" + struct.pack(">I", len(out)) + out
    parts = [chunk([(t, 0, bytes([255, 88, 4, n, d.bit_length() - 1, 24, 8])) for t, n, d in song["metres"]])]
    for name, tr in song["tracks"].items():
        c, ev = tr["channel"] or 0, [(0, 0, b"\xff\x03" + number(len(name.encode())) + name.encode())]
        for s, l, p, v in tr["notes"]: ev += [(s, 2, bytes([144 | c, p, v])), (s + l, 1, bytes([128 | c, p, 0]))]
        parts.append(chunk(ev))
    path.write_bytes(b"MThd" + struct.pack(">IHHH", 6, 1, len(parts), song["ppq"]) + b"".join(parts))


def bar_starts(song, bars):
    out, t = [], 0
    for _ in range(bars + 1):
        out.append(t)
        n, d = [(n, d) for at, n, d in song["metres"] if at <= t][-1]
        t += song["ppq"] * 4 * n // d
    return out


# ---- The plan ----

def items(text):
    """The parts between ; of the outer braces; IN blocks stay whole."""
    out, depth, cur = [], 0, ""
    for ch in text[text.index("{") + 1:text.rindex("}")]:
        depth += (ch == "{") - (ch == "}")
        if ch == ";" and not depth: out.append(cur.strip()); cur = ""
        else: cur += ch
    return [x for x in out + [cur.strip()] if x]


def statements(text):
    """Statements, each joined to one line; a statement may run over several lines."""
    text, out, depth = re.sub(r"//.*", "", text), [], 0
    for line in text.splitlines():
        if not line.strip(): continue
        if depth: out[-1] += " " + line
        elif line.strip().startswith("{"): out[-1] += " " + line
        else: out.append(line.strip())
        depth += line.count("{") - line.count("}")
    return out


def pc(name): return ("C D EF G A B".index(name[0]) + name.count("#") - name[1:].count("b")) % 12


def midi_pitch(text):
    m = re.fullmatch(r"([A-G][#b]*)(-?\d+)", text)
    return "C D EF G A B".index(m[1][0]) + m[1].count("#") - m[1][1:].count("b") + 12 * (int(m[2]) + 1)


def chord(sym, key):
    """(root, tones) as pitch classes, or None when the symbol cannot be read."""
    m = re.fullmatch(r"([A-G][#b]*)([^/]*)(?:/([A-G][#b]*))?", sym)
    if m: root, suffix, bass = pc(m[1]), m[2], m[3] and pc(m[3])
    else:
        m = re.fullmatch(r"([#b]?)(VII|VI|IV|V|III|II|I|vii|vi|iv|v|iii|ii|i)([^/]*)(?:/([#b]?)(VII|VI|IV|V|III|II|I|vii|vi|iv|v|iii|ii|i))?", sym)
        if not m: return None
        num = ("I", "II", "III", "IV", "V", "VI", "VII")
        degree = lambda sign, r: (MINOR if key[1] == "MINOR" else MAJOR)[num.index(r.upper())] + (sign == "#") - (sign == "b")
        root = key[0] + degree(m[1], m[2]) + (degree(m[4], m[5]) if m[5] else 0)
        suffix, bass = ("" if m[2].isupper() or m[3][:1] == "m" else "m") + m[3], None
    s, tones = suffix, {0}
    minor = bool(re.match(r"m(?!aj)|dim|°|ø", s))
    tones |= {2} if "sus2" in s else {5} if "sus" in s else set() if s == "5" else {3 if minor else 4}
    tones |= {6} if re.search(r"b5|dim|°|ø", s) else {8} if re.search(r"#5|aug|\+", s) else {7}
    if re.search(r"maj(7|9|11|13)|M7", s): tones |= {11}
    elif "dim7" in s or "°7" in s: tones |= {9}
    elif re.search(r"(?<!add)(?<![b#])(7|9|11|13)", s): tones |= {10}
    if re.search(r"6", s): tones |= {9}
    if "b9" in s: tones |= {1}
    elif "#9" in s: tones |= {3}
    elif "9" in s: tones |= {2}
    if not re.fullmatch(r"(m|maj|M|min|dim|aug|sus|add|no|\+|°|ø|b|#|\d|\(|\))*", s): return None
    out = {(root + x) % 12 for x in tones}
    return root % 12, out | ({bass} if bass is not None else set())


def harmony_bars(text):
    def expand(t):
        while True:
            m = re.search(r"\[([^\[\]]*)\]\s*(?:x(\d+))?", t)
            if not m: return t
            t = t[:m.start()] + " | ".join([m[1].strip().strip("|")] * int(m[2] or 1)) + t[m.end():]
    return [b.split() for b in expand(text).split("|") if b.strip()]


def read_plan(text):
    p = {"sections": [], "tracks": [], "harmony": {}, "themes": {}, "patches": [], "key": (0, "MAJOR"), "comments": text.count("//"), "loose": Counter()}
    for st in statements(text):
        w = st.split()
        if w[0] == "PICKUP": raise SystemExit("a plan with a pickup: bar numbers would be wrong")
        if w[0] == "KEY" and "AT" not in w: a, _, b = w[1].partition("_"); p["key"] = (pc(a.replace("SHARP", "#").replace("FLAT", "b")), b or "MAJOR")
        if w[0] == "SECTION":
            it = {x.split()[0]: x.split()[1:] for x in items(st)} if "{" in st else {}
            p["sections"].append({"name": w[1], "bars": int(w[2]), "harmony": it.get("HARMONY", ["main"])[0], "tension": float(it["TENSION"][0]) if "TENSION" in it else None,
                                  "energy": [float(x) for x in it.get("ENERGY", []) if x != "TO"]})
        if w[0] == "HARMONY":
            it = items(st)
            p["harmony"][w[1]] = {"bars": harmony_bars(it[0]), "cadence": [x.split()[1:] for x in it if x.startswith("CADENCE")], "moves": any(x.startswith("MODULATE") for x in it)}
        if w[0] in ("THEME", "PHRASE"): p["themes"][w[1]] = {"phrase": w[0] == "PHRASE", "from": w[3] if len(w) > 3 and w[2] == "FROM" else None, "items": items(st)}
        if w[0] == "PATCH": n = [int(x) for x in re.findall(r"\d+", st.split("{")[0].split("BAR")[-1])]; p["patches"].append((w[2], n[0], n[-1], "NOTE " in st))
        if w[0] == "TRACK":
            t = {"name": w[1], "base": {}, "only": None, "in": defaultdict(dict), "role": "", "register": None}
            for x in items(st):
                k, *rest = x.split()
                if k == "SECTIONS": t["only"] = [s.strip() for s in x[8:].split(",")]
                elif k == "IN":
                    for y in items(x): t["in"][rest[0]][y.split()[0]] = y.split()[1:]
                elif k == "ROLE": t["role"] = rest[0]
                elif k == "REGISTER": t["register"] = [midi_pitch(v) for v in "".join(rest).split("..")]
                else: t["base"][k] = rest
            p["tracks"].append(t)
        for k in ("VARIATION", "GROOVE", "FOLLOW"): p["loose"][k] += len(re.findall(rf"\b{k}\s+[\w.]", st)) if w[0] == "TRACK" else 0
    at = 0
    for s in p["sections"]: s["at"] = at; at += s["bars"]
    p["bars"] = at
    return p


def cell(t, name):
    """The settings of a track in a section, or None when the plan makes it silent there."""
    own = t["in"].get(name, {})
    if t["only"] is not None and name not in t["only"] or "MUTE" in own: return None
    c = {**t["base"], **own}
    if "THEME" in own and "ENGINE" not in own: c.pop("ENGINE", None)
    if "ENGINE" in own and "THEME" not in own: c.pop("THEME", None)
    if "ENGINE" in c and "THEME" in c: c.pop("THEME")
    return c


def tune_length(p, name):
    th = p["themes"].get(name)
    if th is None: return 0
    if th["phrase"]: return sum(tune_length(p, x.split()[0]) for x in th["items"] if x.split()[0] != "REST")
    for x in th["items"]:
        if x.split()[0] in ("MOTIF", "INTERVALS"): return sum(v != "R" for v in x.split()[1:])
    return tune_length(p, th["from"]) if th["from"] else 0


def is_drum(t): return t["role"] in ("DRUMS", "PERCUSSION") or t["base"].get("ENGINE", [""])[0].startswith("drums_")


# ---- The stated ideas of a plan ----

def ideas(p):
    out, no = [], Counter()
    secs, energy = p["sections"], lambda s: sum(s["energy"]) / len(s["energy"]) if s["energy"] else None
    add = lambda kind, what, **k: out.append({"kind": kind, "what": what, **k})
    patched = lambda t, s: any(n == t["name"] and notes and a <= s["at"] + s["bars"] and b > s["at"] for n, a, b, notes in p["patches"])
    where = defaultdict(list)
    for i, t in enumerate(p["tracks"]):
        cells = [(s, cell(t, s["name"])) for s in secs]
        for s, c in cells:
            if c is None:
                if patched(t, s): no["silent part that a PATCH line fills"] += 1
                else: add(6, f"{t['name']} silent in {s['name']}", track=i, a=s)
            elif "THEME" in c: where[(i, c["THEME"][0])].append(s)
        if t["register"] and not is_drum(t): add(7, f"{t['name']} register", track=i, lo=t["register"][0], hi=t["register"][1])
        base = float(t["base"].get("DENSITY", [1])[0])
        plain = [s for s, c in cells if c is not None and "DENSITY" not in t["in"].get(s["name"], {}) and "ENGINE" not in t["in"].get(s["name"], {}) and "THEME" not in c]
        for s, c in cells:
            own = t["in"].get(s["name"], {})
            if c is None or "DENSITY" not in own or "ENGINE" not in c: continue
            d = float(own["DENSITY"][0]) - base
            if abs(d) < .0999: continue
            if "ENGINE" in own or not plain: no["density line without a section to compare with"] += 1
            else: add(8, f"{t['name']} {'busier' if d > 0 else 'thinner'} in {s['name']}", track=i, a=s, others=plain, sign=1 if d > 0 else -1)
    for (i, name), ss in where.items():
        if len(ss) > 1: add(1, f"{p['tracks'][i]['name']} plays {name} again", track=i, secs=ss, n=min(12, tune_length(p, name)))
    for name, th in p["themes"].items():
        if not th["from"]: continue
        tr = [x.split()[1:] for x in th["items"] if x.startswith("TRANSFORM")]
        new = [(i, s) for (i, n), ss in where.items() if n == name for s in ss]
        old = [(i, s) for (i, n), ss in where.items() if n == th["from"] for s in ss]
        if len(tr) != 1 or tr[0][0] not in ("TRANSPOSE", "INVERT", "RETROGRADE", "AUGMENT", "DIMINISH"): no["changed tune: none or several changes, or another kind"] += 1
        elif not new or not old: no["changed tune: one of the two is never played on its own"] += 1
        else:
            i, s = new[0]; same = [x for x in old if x[0] == i] or old
            add(2, f"{name} from {th['from']} {' '.join(tr[0])}", track=i, a=s, track0=same[0][0], b=same[0][1], n=tune_length(p, th["from"]), change=tr[0])
    for s in secs:
        if len(s["energy"]) == 2 and abs(s["energy"][1] - s["energy"][0]) >= .0999 and s["bars"] > 1:
            add(3, f"{s['name']} energy {s['energy'][0]} to {s['energy'][1]}", a=s, sign=1 if s["energy"][1] > s["energy"][0] else -1)
    for s, u in zip(secs, secs[1:]):
        if s["energy"] and u["energy"] and abs(energy(u) - energy(s)) >= .0999: add(4, f"{s['name']} to {u['name']}", b=s, a=u, sign=1 if energy(u) > energy(s) else -1)
        if s["tension"] is not None and u["tension"] is not None and abs(u["tension"] - s["tension"]) >= .0999: no["TENSION step"] += 1
    if all(s["energy"] for s in secs) and secs:
        top = max(energy(s) for s in secs); best = [s for s in secs if energy(s) > top - 1e-9]
        if len(best) < len(secs): add(5, "high point in " + ", ".join(s["name"] for s in best), secs=best, all=secs)
    for k, s in enumerate(secs):
        h = p["harmony"].get(s["harmony"])
        if h:
            read = [[chord(c, p["key"]) for c in b] for b in h["bars"]]
            if any(c is None for b in read for c in b): no["chord line my reader cannot read"] += 1
            else: add(10, f"chords of {s['name']}", a=s, chords=read)
            for c in h["cadence"]:
                n = int(c[3]) if len(c) > 3 else len(h["bars"])
                if h["moves"] or n != len(h["bars"]) or s["bars"] % len(h["bars"]) or s["bars"] < 2: no["cadence cut off, elsewhere or with a change of key"] += 1
                else: add(9, f"{c[0]} at the end of {s['name']}", a=s, cadence=c[0])
        for w in re.findall(r"[A-Z]+", s["name"].upper()):
            how = WORDS.get(w)
            if how in ("more", "less") and not k: no["word in a name, first section"] += 1
            elif how: add(11, s["name"], a=s, how=how, all=secs, b=secs[k - 1] if k else None)
    no["comment"] = p["comments"]
    no["name that says call, answer or reply"] = sum(bool(re.search(r"CALL|ANSWER|REPLY|RESPONSE", n)) for n in list(p["themes"]) + [t["name"] for t in p["tracks"]])
    for k, n in p["loose"].items(): no[k + " line"] = n
    return out, +no


# ---- The rules: True, False, or None when the song has no such place ----

class Song:
    def __init__(self, plan, midi):
        self.plan, self.midi = plan, midi
        self.at = bar_starts(midi, plan["bars"])
        self.tracks = [midi["tracks"].get(t["name"], {"notes": [], "channel": None}) for t in plan["tracks"]]
        self.drum = [is_drum(t) or tr["channel"] == 9 for t, tr in zip(plan["tracks"], self.tracks)]

    def span(self, s): return (self.at[s["at"]], self.at[s["at"] + s["bars"]]) if s["at"] + s["bars"] < len(self.at) else None

    def strength(self, a, b, bars): return sum(n[3] for tr in self.midi["tracks"].values() for n in tr["notes"] if a <= n[0] < b) / bars

    def of(self, s): return self.strength(*self.span(s), s["bars"])

    def halves(self, s):
        h = s["bars"] // 2; a, b = s["at"], s["at"] + s["bars"]
        return self.strength(self.at[a], self.at[a + h], h), self.strength(self.at[b - h], self.at[b], h)

    def line(self, track, s, n, bars=None):
        """The first n notes from the start of a section: (place in quarters, pitch), the highest note where several start together."""
        a, b = self.at[s["at"]], self.at[s["at"] + (bars or s["bars"])]
        top = {}
        for st, _, p, _ in self.tracks[track]["notes"]:
            if a <= st < b: top[st] = max(p, top.get(st, 0))
        return [((st - a) / self.midi["ppq"], p) for st, p in sorted(top.items())][:n]

    def partner(self, plan, i):
        """The track of this song that stands for track i of another plan: the same place among the tracks of the same role."""
        role = plan["tracks"][i]["role"]
        mine = [k for k, t in enumerate(self.plan["tracks"]) if t["role"] == role]
        place = [k for k, t in enumerate(plan["tracks"]) if t["role"] == role].index(i)
        return mine[min(place, len(mine) - 1)] if mine else None


def steps(line): return [(b[1] > a[1]) - (b[1] < a[1]) for a, b in zip(line, line[1:])]


def alike(x, y, scale=1.0, turn=1, places=True):
    if len(x) != len(y) or len(x) < 4: return False
    if places and any(abs(a[0] * scale - b[0]) > .0625 for a, b in zip(x, y)): return False
    u, v = steps(x), steps(y)
    return sum(turn * a == b for a, b in zip(u, v)) >= .8 * len(u)


def heard_root(song, a, b):
    """The triad (of 24) that covers most of the sounding time from a to b; the lowest note counts twice."""
    weight, low = [0.0] * 12, None
    for tr, drum in zip(song.tracks, song.drum):
        for s, l, p, _ in [] if drum else tr["notes"]:
            t = min(s + l, b) - max(s, a)
            if t > 0: weight[p % 12] += t; low = p if low is None else min(low, p)
    if low is None: return None
    weight[low % 12] *= 2
    return max(((weight[r] + weight[(r + 7) % 12] + weight[(r + third) % 12], weight[r], r) for r in range(12) for third in (3, 4)))[2]


def judge(idea, plan, song):
    k, own = idea["kind"], song.plan is plan
    need = [idea[x] for x in ("a", "b") if idea.get(x)] + idea.get("secs", []) + idea.get("others", []) + (idea.get("all", []) if k in (5, 11) else [])
    if any(song.span(s) is None for s in need): return None
    trk = idea.get("track")
    if trk is not None and not own:
        trk = song.partner(plan, trk)
        if trk is None: return None
    a = idea.get("a")
    if k == 1:
        first = idea["secs"][0]
        return all(alike(song.line(trk, first, idea["n"], min(first["bars"], s["bars"])), song.line(trk, s, idea["n"], min(first["bars"], s["bars"]))) for s in idea["secs"][1:])
    if k == 2:
        t0 = idea["track0"] if own else song.partner(plan, idea["track0"])
        if t0 is None: return None
        x, y, (op, *arg) = song.line(t0, idea["b"], idea["n"]), song.line(trk, a, idea["n"]), idea["change"]
        if op == "TRANSPOSE":
            return alike(x, y) and (sum(n[1] for n in y) - sum(n[1] for n in x)) * int(arg[0]) > 0
        if op == "INVERT": return alike(x, y, turn=-1)
        if op == "RETROGRADE": return alike([(0, n[1]) for n in reversed(x)], y, places=False)
        f = eval_ratio(arg[0])
        return alike(x, y, scale=f if op == "AUGMENT" else 1 / f)
    if k == 3: lo, hi = song.halves(a); return (hi - lo) * idea["sign"] > 0
    if k == 4: return (song.of(a) - song.of(idea["b"])) * idea["sign"] > 0
    if k == 5: return max(idea["all"], key=song.of) in idea["secs"]
    if k == 6: x, y = song.span(a); return not any(x <= n[0] < y for n in song.tracks[trk]["notes"])
    if k == 7:
        ns = song.tracks[trk]["notes"]
        return bool(ns) and sum(idea["lo"] <= n[2] <= idea["hi"] for n in ns) >= .95 * len(ns)
    if k == 8:
        per_bar = lambda ss: sum(x <= n[0] < y for s in ss for x, y in [song.span(s)] for n in song.tracks[trk]["notes"]) / sum(s["bars"] for s in ss)
        if not per_bar([a]) and not per_bar(idea["others"]): return False if own else None
        return (per_bar([a]) - per_bar(idea["others"])) * idea["sign"] > 0
    shift = song.plan["key"][0] - plan["key"][0]
    if k == 9:
        end, roots = a["at"] + a["bars"], []
        for bar in (end - 2, end - 1):
            x, y = song.at[bar], song.at[bar + 1]; mid = (x + y) // 2
            for u, v in ((x, mid), (mid, y)):
                r = heard_root(song, u, v)
                if r is not None and (not roots or roots[-1] != (r - song.plan["key"][0]) % 12): roots.append((r - song.plan["key"][0]) % 12)
        want = {"AUTHENTIC": [(7, 0)], "PLAGAL": [(5, 0)], "DECEPTIVE": [(7, 9), (7, 8)]}.get(idea["cadence"])
        return bool(roots) and roots[-1] == 7 if want is None else tuple(roots[-2:]) in want
    if k == 10:
        good = places = 0
        for bar in range(a["bars"]):
            x, y = song.at[a["at"] + bar], song.at[a["at"] + bar + 1]; cs = idea["chords"][bar % len(idea["chords"])]
            for j, (root, tones) in enumerate(cs):
                u, v = x + (y - x) * j // len(cs), x + (y - x) * (j + 1) // len(cs); time = [0] * 12
                for tr, drum in zip(song.tracks, song.drum):
                    for s, l, p, _ in [] if drum else tr["notes"]: time[(p - shift) % 12] += max(0, min(s + l, v) - max(s, u))
                places += 1
                good += time[root] > 0 and sum(time[t] for t in tones) >= sum(time) * 2 / 3
        return good >= places * 2 / 3
    how = idea["how"]
    if how in ("up", "down"): lo, hi = song.halves(a); return hi > lo if how == "up" else hi < lo
    if how == "top": return max(idea["all"], key=song.of) is a
    return song.of(a) > song.of(idea["b"]) if how == "more" else song.of(a) < song.of(idea["b"])


def eval_ratio(t): a, _, b = t.partition("/"); return float(a) / float(b or 1)


# ---- Songs ----

def load(out, f1):
    songs = []
    fixtures = sorted((ROOT / "tests/fixtures/r6/main/songs").glob("main-*.mgl")) + sorted((ROOT / "tests/fixtures/album").glob("0*.mgl"))
    for f in fixtures:
        if (f1 / f"{f.stem}-s1.mgl").read_text(encoding="utf-8").split() != f.read_text(encoding="utf-8").split(): raise SystemExit(f"{f.stem}: the compiled plan is another one")
        songs.append(("F", f.stem, f, f1 / f"{f.stem}-s1.mid"))
    base = out / "rp031/stage2/songs"
    rows, used = list(csv.DictReader(open(base / "index.csv", encoding="utf-8"))), set()
    order = sorted(range(len(rows)), key=lambda i: (int(rows[i]["d_candidate"] or 0), int(rows[i]["engine_seed"]), i))
    for r in (rows[i] for i in order):
        key = ("C" if r["arm"] == "claude" else "D", r["brief_id"])
        if key in used: continue
        used.add(key)
        for a, b in (("path", "sha256"), ("plan_path", "plan_sha256")):
            if hashlib.sha256((base / r[a]).read_bytes()).hexdigest() != r[b]: raise SystemExit(f"{r[a]}: wrong hash")
        songs.append((*key, base / r["plan_path"], base / r["path"]))
    out = []
    for st, brief, plan, mid in sorted(songs, key=lambda s: ("FDC".index(s[0]), s[1])):
        p = read_plan(plan.read_text(encoding="utf-8")); s = Song(p, read_midi(mid)); s.set, s.brief, s.file = st, brief, mid
        s.ideas, s.no = ideas(p)
        out.append(s)
    return out


def others(song, songs):
    rest = [s for s in songs if s.brief != song.brief]
    same = [s for s in rest if s.plan["bars"] == song.plan["bars"]]
    return same if len(same) >= 3 else [s for s in rest if abs(s.plan["bars"] - song.plan["bars"]) <= .1 * song.plan["bars"]]


# ---- Numbers ----

def exact(k, n):
    def bound(ok):
        lo, hi = 0.0, 1.0
        for _ in range(60):
            m = (lo + hi) / 2
            lo, hi = (m, hi) if ok(m) else (lo, m)
        return lo
    tail = lambda p, r: sum(comb(n, i) * p ** i * (1 - p) ** (n - i) for i in r)
    return (0.0 if k == 0 else bound(lambda p: tail(p, range(k, n + 1)) < .025), 1.0 if k == n else bound(lambda p: tail(p, range(0, k + 1)) > .025))


def interval(groups):
    """groups: per brief a list of (value); the share over all values, briefs drawn with replacement."""
    if len(groups) < 5: return None
    rng, sums, out = random.Random(20261223), [(sum(g), len(g)) for g in groups], []
    for _ in range(10000):
        d = rng.choices(sums, k=len(sums)); out.append(sum(x for x, _ in d) / sum(n for _, n in d))
    out.sort(); return out[249], out[9749]


def table(rows, songs, title):
    print(f"\n{title}\nkind | plans | stated | found | share | other songs | difference | not compared | plans with all found")
    for k in KINDS:
        r = [x for x in rows if x["kind"] == k]
        if not r: print(f"{k} {KINDS[k]} | 0"); continue
        def by(values):
            g = defaultdict(list)
            for x, v in values: g[x["brief"]].append(v)
            return list(g.values())
        fmt = lambda i: "not given" if i is None else f"{i[0]:.2f} to {i[1]:.2f}"
        c = [x for x in r if x["chance"] is not None]
        own = sum(x["found"] for x in r) / len(r)
        plans = defaultdict(list)
        for x in r: plans[(x["set"], x["brief"])].append(x["found"])
        full = sum(all(v) for v in plans.values()); e = exact(full, len(plans))
        line = f"{k} {KINDS[k]} | {len(plans)} | {len(r)} | {sum(x['found'] for x in r)} | {own:.2f} ({fmt(interval(by([(x, x['found']) for x in r])))})"
        if c:
            line += f" | {sum(x['chance'] for x in c) / len(c):.2f} | {sum(x['found'] - x['chance'] for x in c) / len(c):+.2f} ({fmt(interval(by([(x, x['found'] - x['chance']) for x in c])))})"
        else: line += " | - | -"
        print(line + f" | {len(r) - len(c)} | {full} of {len(plans)} ({e[0]:.2f} to {e[1]:.2f})")


# ---- Planted: one idea removed from the notes ----

def copy_song(s, midi=None):
    m = midi or {**s.midi, "tracks": {n: {"channel": t["channel"], "notes": [list(x) for x in t["notes"]]} for n, t in s.midi["tracks"].items()}}
    c = Song(s.plan, m); c.set, c.brief, c.ideas, c.no = s.set, s.brief, s.ideas, s.no
    return c


def remove(idea, s):
    k, a = idea["kind"], idea.get("a")
    inside = lambda sec: [(t["notes"], n) for t in s.midi["tracks"].values() for n in list(t["notes"]) if s.span(sec)[0] <= n[0] < s.span(sec)[1]]
    def thin(sec, limit, only=None):
        for notes, n in reversed(inside(sec)):
            if s.of(sec) < limit: break
            notes.remove(n)
    def back(sec):
        x, y = s.span(sec)
        for notes, n in inside(sec): n[0] = x + y - n[0] - 1
        for t in s.midi["tracks"].values(): t["notes"].sort()
    how = idea.get("how")
    if k in (1, 2):
        sec = idea["secs"][-1] if k == 1 else a; x, y = s.span(sec)
        for n in s.tracks[idea["track"]]["notes"]:
            if x <= n[0] < y: n[2] = 127 - n[2]
    elif k == 3 or how in ("up", "down"): back(a)
    elif k == 4 or how in ("more", "less"):
        up = idea["sign"] > 0 if k == 4 else how == "more"
        thin(*((a, s.of(idea["b"])) if up else (idea["b"], s.of(a))))
    elif k == 5 or how == "top":
        best = idea.get("secs") or [a]; limit = max(s.of(x) for x in idea["all"] if x not in best)
        for x in best: thin(x, limit)
    elif k == 6: s.tracks[idea["track"]]["notes"].append([s.span(a)[0] + 10, 100, 60, 80])
    elif k == 7:
        for n in s.tracks[idea["track"]]["notes"]: n[2] = n[2] + 36 if n[2] < 80 else n[2] - 36
    elif k == 8:
        notes = s.tracks[idea["track"]]["notes"]
        for sec in [a] if idea["sign"] > 0 else idea["others"]:
            x, y = s.span(sec); notes[:] = [n for n in notes if not x <= n[0] < y]
    else:
        x, y = s.span(a) if k == 10 else (s.at[a["at"] + a["bars"] - 2], s.span(a)[1])
        for t, drum in zip(s.tracks, s.drum):
            for n in t["notes"]:
                if not drum and n[0] < y and n[0] + n[1] > x: n[2] += 1


def planted(songs):
    results = lambda s: [judge(i, s.plan, s) for i in s.ideas]
    for k in KINDS:
        hit = next(((s, n) for s in songs for n, i in enumerate(s.ideas) if i["kind"] == k and judge(i, s.plan, s)), None)
        if not hit: print(k, KINDS[k], "| never found, no plant possible"); continue
        s, n = hit; before = results(s)
        with tempfile.TemporaryDirectory() as d:
            write_midi(s.midi, Path(d) / "same.mid"); same = results(copy_song(s, read_midi(Path(d) / "same.mid")))
        c = copy_song(s); remove(s.ideas[n], c); after = results(c)
        print(f"{k} {KINDS[k]} | {s.set} {s.brief}: {s.ideas[n]['what']} | unchanged copy keeps all {len(before)}: {same == before} | idea removed, still found: {after[n]}"
              f" | other results that changed: {[s.ideas[j]['kind'] for j in range(len(after)) if j != n and after[j] != before[j]]}")
    bad = 0
    for s in songs:
        with tempfile.TemporaryDirectory() as d:
            write_midi(s.midi, Path(d) / "same.mid"); bad += results(copy_song(s, read_midi(Path(d) / "same.mid"))) != results(s)
    print("songs whose unchanged copy gives another result:", bad, "of", len(songs))


def main():
    songs = load(Path(sys.argv[1]), Path(sys.argv[2]))
    if "--planted" in sys.argv: return planted(songs)
    rows, near = [], Counter()
    for s in songs:
        ref = others(s, songs); near[(s.set, len(ref) and "same" if all(r.plan["bars"] == s.plan["bars"] for r in ref) else "within 10%")] += 1
        for i in s.ideas:
            got = [x for x in (judge(i, s.plan, r) for r in ref) if x is not None]
            rows.append({"set": s.set, "brief": s.brief, "kind": i["kind"], "what": i["what"], "found": int(judge(i, s.plan, s)), "others": len(got), "chance": sum(got) / len(got) if got else None})
    with open(HERE / "per-statement.csv", "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow(["set", "song", "kind", "statement", "found", "other_songs", "share_in_other_songs"])
        for r in rows: w.writerow([r["set"], r["brief"], r["kind"], r["what"], r["found"], r["others"], "" if r["chance"] is None else f"{r['chance']:.3f}"])
    print("songs per set:", dict(Counter(s.set for s in songs)), "| other songs used:", dict(near))
    lost = [(s.brief, t["name"]) for s in songs for t in s.plan["tracks"] if t["name"] not in s.midi["tracks"]]
    print("tracks of a plan without a track in the MIDI file:", lost)
    for st in "FDC": table([r for r in rows if r["set"] == st], songs, "Set " + st)
    table(rows, songs, "All sets")
    print("\ncannot be checked | F | D | C")
    no = {st: sum((s.no for s in songs if s.set == st), Counter()) for st in "FDC"}
    for k in sorted(set().union(*no.values())): print(k, "|", " | ".join(str(no[st][k]) for st in "FDC"))


if __name__ == "__main__":
    main()
