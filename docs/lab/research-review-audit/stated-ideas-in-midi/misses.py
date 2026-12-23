"""Why a stated idea was not found: facts for every miss of ideas.py. Looked at after the main count; it changes no number there.

  python -X utf8 misses.py MIDIGENESIS_OUT RUNS11_F1
"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ideas as I

NAME = "C C# D D# E F F# G G# A A# B".split()


def loud(song, a, b):
    """Mean velocity and number of notes that start from a to b."""
    v = [n[3] for t in song.midi["tracks"].values() for n in t["notes"] if a <= n[0] < b]
    return (sum(v) / len(v) if v else 0), len(v)


def written(p, name):
    """The written pitches of a tune with a MOTIF of its own; none for a derived one."""
    th = p["themes"][name]
    if th["phrase"]: return [x for y in th["items"] if y.split()[0] != "REST" for x in written(p, y.split()[0])]
    return [I.midi_pitch(v) for x in th["items"] if x.startswith("MOTIF") for v in x.split()[1:] if v != "R"]


def tunes_and_register(songs):
    """Tracks that only play tunes written inside their own REGISTER: does a note sound outside it?"""
    rows = []
    for s in songs:
        for i in s.ideas:
            if i["kind"] != 7: continue
            t = s.plan["tracks"][i["track"]]
            names = {c["THEME"][0] for c in [t["base"], *t["in"].values()] if "THEME" in c}
            if not names or "ENGINE" in t["base"] or any("ENGINE" in c for c in t["in"].values()) or any(s.plan["themes"][n]["from"] for n in names) or any(x[0] == t["name"] and x[3] for x in s.plan["patches"]): continue
            w, ns = [x for n in names for x in written(s.plan, n)], [n[2] for n in s.tracks[i["track"]]["notes"]]
            if not w or min(w) < i["lo"] or max(w) > i["hi"]: continue
            outside = [x for x in ns if not i["lo"] <= x <= i["hi"]]
            rows.append((s.set, s.brief, t["name"], "FOLLOW" in t["base"], len(outside), len(ns), max([max(i["lo"] - x, x - i["hi"]) for x in outside], default=0)))
    for f in (True, False):
        r = [x for x in rows if x[3] == f]
        print(f"written tunes inside their REGISTER, {'with' if f else 'without'} FOLLOW: {len(r)}, with a note outside: {sum(x[4] > 0 for x in r)}")
    for x in rows:
        if x[4]: print("  ", *x[:3], f"{x[4]} of {x[5]} notes, at most {x[6]} semitones outside")


def later_looks(songs):
    """Two other readings, chosen after the result: mean velocity for kinds 3 and 4, and the last four bars for kind 9."""
    def by_velocity(i, s):
        a, b = i["a"], i.get("b")
        if s.span(a) is None or b and s.span(b) is None: return None
        if b: one, two = loud(s, *s.span(b)), loud(s, *s.span(a))
        else:
            h, x, y = a["bars"] // 2, a["at"], a["at"] + a["bars"]
            one, two = loud(s, s.at[x], s.at[x + h]), loud(s, s.at[y - h], s.at[y])
        return (two[0] - one[0]) * i["sign"] > 0

    def four_bars(i, s):
        if s.span(i["a"]) is None: return None
        end, r = i["a"]["at"] + i["a"]["bars"], []
        for bar in range(max(i["a"]["at"], end - 4), end):
            x, y = s.at[bar], s.at[bar + 1]
            for u, v in ((x, (x + y) // 2), ((x + y) // 2, y)):
                q = I.heard_root(s, u, v)
                if q is not None and (not r or r[-1] != (q - s.plan["key"][0]) % 12): r.append((q - s.plan["key"][0]) % 12)
        return bool(r) and (r[-1] == 7 if i["cadence"] == "HALF" else tuple(r[-2:]) == {"AUTHENTIC": (7, 0), "PLAGAL": (5, 0)}[i["cadence"]])
    print("\nlater look | stated | found | share in other songs")
    for name, kinds, rule in (("energy inside a section, by mean velocity", (3,), by_velocity), ("energy step, by mean velocity", (4,), by_velocity), ("cadence in the last four bars", (9,), four_bars)):
        own, other = [], []
        for s in songs:
            ref = I.others(s, songs)
            for i in s.ideas:
                if i["kind"] in kinds:
                    own.append(rule(i, s)); g = [v for v in (rule(i, r) for r in ref) if v is not None]
                    if g: other.append(sum(g) / len(g))
        print(f"{name} | {len(own)} | {sum(own)} | {sum(other) / len(other):.2f}")


def second_seed(songs, f1):
    """Set F compiled at seed 7301 (RP-215's files): which statements change their result?"""
    n, changed = 0, []
    for s in songs:
        if s.set != "F": continue
        r = I.Song(s.plan, I.read_midi(f1 / f"{s.brief}-s7301.mid"))
        for i in s.ideas:
            a, b = I.judge(i, s.plan, s), I.judge(i, s.plan, r); n += 1
            if a != b: changed.append((i["kind"], s.brief, i["what"], a, b))
    print(f"set F at seed 7301: {len(changed)} of {n} results differ from seed 1:", changed)


def main():
    songs = I.load(Path(sys.argv[1]), Path(sys.argv[2]))
    velocity = {}
    for s in songs:
        p = s.plan
        for i in s.ideas:
            k, a = i["kind"], i.get("a")
            hit = I.judge(i, p, s)
            if k in (3, 4):
                if k == 3:
                    h, x, y = a["bars"] // 2, a["at"], a["at"] + a["bars"]
                    one, two = loud(s, s.at[x], s.at[x + h]), loud(s, s.at[y - h], s.at[y])
                else: one, two = loud(s, *s.span(i["b"])), loud(s, *s.span(a))
                ok = (two[0] - one[0]) * i["sign"] > 0
                c = velocity.setdefault((k, s.set), [0, 0, 0, 0]); c[0] += 1; c[1] += hit; c[2] += ok; c[3] += ok and not hit
            if hit: continue
            say = ""
            if k in (3, 4): say = f"mean velocity {one[0]:.0f} to {two[0]:.0f} ({'as' if ok else 'NOT as'} stated), notes {one[1]} to {two[1]}"
            if k == 7:
                ns = [n[2] for n in s.tracks[i["track"]]["notes"]]; t = p["tracks"][i["track"]]
                say = f"register {i['lo']}..{i['hi']}, notes {min(ns)}..{max(ns)}, inside {sum(i['lo'] <= n <= i['hi'] for n in ns) / len(ns):.2f}, " + ("written tune" if "THEME" in t["base"] or any("THEME" in c for c in t["in"].values()) else "engine")
            if k == 1:
                f = i["secs"][0]; say = f"tune of {i['n']} notes; " + "; ".join(f"{x['name']} {s.line(i['track'], x, i['n'], min(f['bars'], x['bars']))[:6]}" for x in i["secs"][:3])
            if k == 9:
                e = a["at"] + a["bars"]; hb = p["harmony"][a["harmony"]]["bars"]; r = []
                for bar in (e - 2, e - 1):
                    x, y = s.at[bar], s.at[bar + 1]
                    for u, v in ((x, (x + y) // 2), ((x + y) // 2, y)):
                        q = I.heard_root(s, u, v); r.append("-" if q is None else NAME[q])
                say = f"key {NAME[p['key'][0]]} {p['key'][1]}, chords stated {hb[-2:]}, roots read {r}"
            if k == 10:
                bad = []
                for bar in range(a["bars"]):
                    x, y = s.at[a["at"] + bar], s.at[a["at"] + bar + 1]; time = [0] * 12
                    for tr, drum in zip(s.tracks, s.drum):
                        for st, l, q, _ in [] if drum else tr["notes"]: time[q % 12] += max(0, min(st + l, y) - max(st, x))
                    root, tones = i["chords"][bar % len(i["chords"])][0]
                    bad.append(f"{p['harmony'][a['harmony']]['bars'][bar % len(i['chords'])]}: root {'yes' if time[root] else 'NO'}, chord tones {sum(time[t] for t in tones) / sum(time):.2f}" if sum(time) else "no pitched note")
                say = "; ".join(bad[:4])
            if k == 2: say = str(s.line(i["track"], a, i["n"])[:6]) + " against " + str(s.line(i["track0"], i["b"], i["n"])[:6])
            print(k, s.set, s.brief, i["what"], "|", say)
    print("\nenergy statements | stated | found by strength | found by mean velocity | by velocity only")
    for key, c in sorted(velocity.items()): print(*key, "|", " | ".join(map(str, c)))
    later_looks(songs)
    tunes_and_register(songs)
    second_seed(songs, Path(sys.argv[2]))


main()
