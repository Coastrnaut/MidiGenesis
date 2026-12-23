"""Group R69: small made-up charts for the format differences that run60.py did not try.
Each item holds charts, what the page says the reader does (read), what the text says (text) and a control where the thing works.
Run: python -I run69.py            both programs, every chart twice, table on stdout, all files in OUT
The expectations were written and committed before the first run; changes after it are named in the page (three charts: E2 bar, E3 map, E5 kind)."""
import subprocess, os, sys, json, hashlib
from concurrent.futures import ThreadPoolExecutor
T = "C:/GIT/MidiGenesis-tmp/"
BINS = {"1996": T + "check-1996e5c352/bin/midigenesis.exe", "5a4c": T + "studio-5a4c65af3e/bin/midigenesis.exe"}
OUT = T + "research-r/chk-r69/"
EXAMPLE = OUT + "in/example.txt"  # git show 1996e5c352:resources/factory/guides/harness-industrial-example.txt

class Midi:
    """tracks by number ("09") -> name, notes (tick, length, pitch, velocity), bends (tick, half steps), cc (tick, number, value), programs"""
    def __init__(s, path):
        d = open(path, "rb").read(); s.sha = hashlib.sha256(d).hexdigest(); s.tr = {}; i = 14; count = 0
        while i < len(d):
            end = i + 8 + int.from_bytes(d[i + 4:i + 8], "big"); j = i + 8; t = run = 0; on = {}
            r = dict(name="", notes=[], bends=[], cc=[], prog=[])
            def var(j):
                v = 0
                while True:
                    v = v * 128 + (d[j] & 127); j += 1
                    if d[j - 1] < 128: return v, j
            while j < end:
                dt, j = var(j); t += dt; st = d[j]
                if st >= 0x80: j += 1
                else: st = run
                if st >= 0xF0:
                    kind = d[j] if st == 0xFF else None
                    if st == 0xFF: j += 1
                    n, j = var(j)
                    if kind == 3: r["name"] = d[j:j + n].decode("utf-8", "replace")
                    j += n; continue
                run = st; k = st >> 4; a = d[j]; b = d[j + 1] if k not in (12, 13) else 0; j += 1 if k in (12, 13) else 2
                if k == 9 and b: on.setdefault(a, []).append((t, b))
                elif k in (8, 9):
                    if on.get(a): q, v = on[a].pop(0); r["notes"].append((q, t - q, a, v))
                elif k == 14: r["bends"].append((t, ((a | b << 7) - 8192) / 4096))
                elif k == 11: r["cc"].append((t, a, b))
                elif k == 12: r["prog"].append(a)
            r["notes"].sort(); s.tr["%02d" % count] = r; count += 1; i = end

class R:
    """one export: rc, msg (stdout + stderr) and the lanes by their track number"""
    def __init__(s, rc, msg, midi, funk=False): s.rc, s.msg, s.m, s.funk = rc, msg, midi, funk
    def lane(s, no): return s.m.tr["%02d" % (FUNK_TRACK[no] if s.funk else no)]
    def n(s, no): return s.lane(no)["notes"]
    def at(s, no): return [round(x[0] / 120 + 1) for x in s.n(no)]        # step from 1, counted through the song
    def len(s, no): return [round(x[1] / 120, 2) for x in s.n(no)]        # sounding length in sixteenths
    def p(s, no): return [x[2] for x in s.n(no)]
    def v(s, no): return [x[3] for x in s.n(no)]
    def b(s, no): return [(round(t / 120 + 1, 2), round(x, 2)) for t, x in s.lane(no)["bends"]]
    def c(s, no, k=11): return [(round(t / 120 + 1, 2), v) for t, q, v in s.lane(no)["cc"] if q == k]
    def says(s, *w): return any(x in s.msg for x in w)
BASS, SUB, SEQ, GTL, LEAD, LEAD2, ARP, PAD, KICK, SNARE, HATS = 9, 10, 11, 12, 17, 18, 19, 21, 1, 2, 3  # industrial track numbers
near = lambda a, b, tol=3: len(a) == len(b) and all(abs(x - y) <= tol for x, y in zip(a, b))
def chart(body, metre="4/4", extra=""):
    return f'CHART 3\n{extra}SONG "Trial"\nTEMPO 100\nMETRE {metre}\nKEY C D Eb F G Ab Bb\n{body}END OF SONG\n'
def sec(n, body, more=""): return f'SECTION "A" bars={n}{more}\n{body}'
def take(n): return chart('SECTION "A" bars=1\nTAKE BASS 0 %d 36 100\n' % n)
ITEMS = []
def item(no, what, charts, read, text, control, **opts): ITEMS.append((no, what, charts, read, text, control, opts))

# planted statements: text = the planted statement
item("P1", "planted TRUE: `!` on an X of a guitar lane adds 10", {"a": chart("PAT g GTL\nG X... .... X... .... : C2 C2!\n" + sec(1, "1 g\n"))},
     lambda r: near(r["a"].v(GTL), [112, 122]), lambda r: near(r["a"].v(GTL), [112, 122]), lambda r: len(r["a"].n(GTL)) == 2)
item("P2", "planted FALSE: `mute` also removes the bends of the muted lane", {
     "a": chart("PAT s SEQ\nBEND 1 0 > -2 4\nM C2 16\n" + sec(1, "1 s\n1 mute SEQ\n1:1-4 k\n").replace("SECTION", "PAT k KICK\nkick X...\nSECTION")),
     "ctl": chart("PAT s SEQ\nBEND 1 0 > -2 4\nM C2 16\n" + sec(1, "1 s\n"))},
     lambda r: not r["a"].n(SEQ) and len(r["a"].b(SEQ)) > 5, lambda r: not r["a"].n(SEQ) and not r["a"].b(SEQ), lambda r: len(r["ctl"].n(SEQ)) == 1)

item("D2", "marks on a chug: ' / \\ ~ dropped, ! works", {
     "X": chart("PAT g GTL\nG X... X... X... X... : C2' C2/ C2\\ C2~\n" + sec(1, "1 g\n")),
     "plain": chart("PAT g GTL\nG X... X... X... X... : C2 C2 C2 C2\n" + sec(1, "1 g\n")),
     "O": chart("PAT g GTL\nG O--- O--- O--- O--- : C2' C2/ C2\\ C2~\n" + sec(1, "1 g\n"))},
     lambda r: r["X"].m.sha == r["plain"].m.sha, lambda r: bool(r["X"].b(GTL)) and bool(r["X"].c(GTL, 1)),
     lambda r: bool(r["O"].b(GTL)) and bool(r["O"].c(GTL, 1)) and r["O"].len(GTL)[0] < 2)
D5 = "PAT a SEQ\nM C2 16\nBAR 2\nBEND 1 0 > -2 4\nSWELL 1 20 > 100 8\nM D2 16\nPAT b = a\nCLEAR 2\nBAR 2\nM G2 16\n"
item("D5", "CLEAR leaves BEND and SWELL, they act on the new note", {
     "a": chart(D5 + sec(4, "1-2 a\n3-4 b\n")),
     "ctl": chart("PAT a SEQ\nM C2 16\nBAR 2\nM D2 16\nPAT b = a\nCLEAR 2\nBAR 2\nM G2 16\n" + sec(4, "1-2 a\n3-4 b\n"))},
     lambda r: r["a"].p(SEQ) == [36, 38, 36, 43] and any(x >= 49 and y == -2 for x, y in r["a"].b(SEQ)) and any(x >= 49 for x, y in r["a"].c(SEQ)),
     lambda r: not any(x >= 49 for x, y in r["a"].b(SEQ)), lambda r: r["ctl"].p(SEQ) == [36, 38, 36, 43] and not r["ctl"].b(SEQ))
D8 = "PAT a SEQ metre=3/4\nG X... X... X... : C2 D2 E2\n"
item("D8", "loop with skip=2: 3/4 pattern in 4/4", {
     "a": chart(D8 + sec(4, "1-4 a loop skip=2\n")), "all": chart(D8 + sec(4, "1-4 a loop\n")),
     "ctl": chart("PAT a SEQ\nG X... X... X... X... : C2 D2 E2 F2\n" + sec(4, "1-4 a skip=2\n"))},
     lambda r: [x for x in r["all"].at(SEQ) if x not in r["a"].at(SEQ)] == [25, 29, 33] and {17, 21} <= set(r["a"].at(SEQ)),
     lambda r: not [x for x in r["a"].at(SEQ) if 17 <= x <= 32], lambda r: not [x for x in r["ctl"].at(SEQ) if 17 <= x <= 32] and len(r["ctl"].n(SEQ)) == 12)
D9 = "PAT a SEQ\nG X... X... X... X... : C2 D2 E2 F2\n"
item("D9", "a shorter bar 4 cuts the pattern, no warning; a shorter bar 1 warns", {
     "a": chart(D9 + sec(4, "METRE 4 3/4\n1-4 a\n")), "first": chart(D9 + sec(4, "METRE 1 3/4\n1-4 a\n")), "ctl": chart(D9 + sec(4, "1-4 a\n"))},
     lambda r: len(r["a"].n(SEQ)) == 15 and not r["a"].says("pattern a has bars", "warning chart") and r["first"].says("pattern a has bars"),
     lambda r: r["a"].says("pattern a has bars"), lambda r: len(r["ctl"].n(SEQ)) == 16 and not r["ctl"].says("pattern a has bars"))
item("D13", "min=3 compares the sounding length: C4' 3 is left out", {
     "a": chart("PAT a LEAD\nM C4' 3 D4 3 E4 10\n" + sec(1, "1 a\n1 ARP from LEAD min=3\n")), "ctl": chart("PAT a LEAD\nM C4' 3 D4 3 E4 10\n" + sec(1, "1 a\n1 ARP from LEAD\n"))},
     lambda r: r["a"].p(ARP) == [62, 64], lambda r: r["a"].p(ARP) == [60, 62, 64], lambda r: r["ctl"].p(ARP) == [60, 62, 64])
item("D14", "an echo past the end of the place or section is left out", {
     "a": chart("PAT a SEQ\nM r 14 C4 2\n" + sec(2, "1-2 a\n1-2 ARP from SEQ later=3\n") + 'SECTION "B" bars=1\n1 a\n'),
     "place": chart("PAT a SEQ\nM r 14 C4 2\n" + sec(2, "1-2 a\n1 ARP from SEQ later=3\n")),
     "ctl": chart("PAT a SEQ\nM r 8 C4 8\n" + sec(2, "1-2 a\n1-2 ARP from SEQ later=3\n"))},
     lambda r: r["a"].at(ARP) == [18] and r["place"].at(ARP) == [], lambda r: r["a"].at(ARP) == [18, 34], lambda r: r["ctl"].at(ARP) == [12, 28])
item("D15", "SUB from BASS up=-12: E1 stays E1; a chord keeps its first written note", {
     "a": chart("PAT a BASS\nM E1 16\n" + sec(1, "1 a\n1 SUB from BASS up=-12\n")), "chord": chart("PAT a BASS\nM [G2 E2] 16\n" + sec(1, "1 a\n1 SUB from BASS\n")),
     "ctl": chart("PAT a BASS\nM E2 16\n" + sec(1, "1 a\n1 SUB from BASS up=-12\n"))},
     lambda r: r["a"].p(SUB) == [28] and r["chord"].p(SUB) == [43], lambda r: r["a"].p(SUB) == [16], lambda r: r["ctl"].p(SUB) == [28])
K = "PAT k KICK\nkick X...X...X...\n"; E = "PAT q SEQ\nG XXXX XXXX XXXX XXXX : C2\nPAT f SEQ\nM C2 16\nM D2 16\nM E2 16\n"
item("D18", "steps outside the bar do nothing; step 0 = last step before; bare mute; from=0; from past the end", {
     "mute34": chart(K + sec(4, "1-4 k\n4:13-16 mute ALL\n"), "3/4"), "ctl34": chart(K + sec(4, "1-4 k\n4:9-12 mute ALL\n"), "3/4"), "all34": chart(K + sec(4, "1-4 k\n"), "3/4"),
     "back": chart(E + sec(2, "1-2 q\n2:9-5 mute ALL\n")), "zero": chart(E + sec(2, "1-2 q\n2:0-4 mute ALL\n")), "ctl": chart(E + sec(2, "1-2 q\n2:1-4 mute ALL\n")),
     "bare": chart(E + sec(2, "1-2 q\n2 mute\n")), "all": chart(E + sec(2, "1-2 q\n")), "past": chart(E + sec(2, "1-2 q\n2:17-20 mute ALL\n")),
     "from0": chart(E + sec(3, "1-3 f from=0\n")), "from5": chart(E + sec(3, "1-3 f from=5\n")), "from2": chart(E + sec(3, "1-3 f from=2\n"))},
     lambda r: r["mute34"].m.sha == r["all34"].m.sha and all(r[k].m.sha == r["all"].m.sha for k in ("back", "bare", "past"))
         and set(r["all"].at(SEQ)) - set(r["zero"].at(SEQ)) == {16, 17, 18, 19, 20} and r["from0"].p(SEQ) == [40, 36, 38] and r["from5"].p(SEQ) == [38, 40, 36],
     lambda r: r["mute34"].rc != 0 or r["back"].rc != 0,
     lambda r: len(r["all34"].n(KICK)) - len(r["ctl34"].n(KICK)) == 1 and set(r["all"].at(SEQ)) - set(r["ctl"].at(SEQ)) == {17, 18, 19, 20} and r["from2"].p(SEQ) == [38, 40, 36])
D19 = "PAT a SEQ\nM C2 16\nPAT b SEQ\nM G2 16\n"
item("D19", "over with skip= or once: the left out bars are empty", {
     "skip": chart(D19 + sec(4, "1-4 a\n1-4 b over skip=2,4\n")), "once": chart(D19 + sec(4, "1-4 a\n1-4 b over once\n")),
     "ctl": chart(D19 + sec(4, "1-4 a\n1-4 b over\n")), "ctl2": chart(D19 + sec(4, "1-4 a\n1 b over\n"))},
     lambda r: r["skip"].at(SEQ) == [1, 33] and r["skip"].p(SEQ) == [43, 43] and r["once"].at(SEQ) == [1],
     lambda r: r["skip"].p(SEQ) == [43, 36, 43, 36], lambda r: r["ctl"].p(SEQ) == [43] * 4 and r["ctl2"].p(SEQ) == [43, 36, 36, 36])

E1 = chart("PAT a SEQ\nM C2 16\n" + sec(1, "1 a\n"), extra="SOUND SEQ 81 vol=90\n")
item("E1", "SOUND is kept; --sound-programs writes the program", {"a+--sound-programs": E1, "ctl": E1},
     lambda r: r["a+--sound-programs"].lane(SEQ)["prog"] == [81], lambda r: r["a+--sound-programs"].lane(SEQ)["prog"] == [], lambda r: r["ctl"].lane(SEQ)["prog"] == [])
L = "+--legacy-reader"; HAT = "PAT k KIT\nkick X...X...X...X...\nsnare ....X.......X...\n"
item("E2", "refused M, PUMP, DROP, BARS lines leave traces (--legacy-reader); a refused SWELL line leaves none", {
     "m" + L: chart("PAT a SEQ\nM C2 4 D2 four\nM E2 16\n" + sec(1, "1 a\n")), "m": chart("PAT a SEQ\nM C2 4 D2 four\nM E2 16\n" + sec(1, "1 a\n")),
     "pump" + L: chart("PAT a SEQ\nPUMP 200\nM C2 16\n" + sec(1, "1 a\n")), "drop" + L: chart(HAT + "DROP snare wobble\n" + sec(1, "1 k\n")),
     "bars" + L: chart("PAT a SEQ\nM C2 16\nBARS 65\n" + sec(2, "1-2 a\n")), "bar" + L: chart("PAT a SEQ\nM C2 16\nBAR 99\nM D2 16\n" + sec(2, "1-2 a\n")),
     "ctl" + L: chart("PAT a SEQ\nSWELL 1 20 100\nM C2 16\n" + sec(1, "1 a\n")), "kit": chart(HAT + sec(1, "1 k\n")), "two": chart("PAT a SEQ\nM C2 16\n" + sec(2, "1-2 a\n"))},
     lambda r: r["m"].rc != 0 and r["m" + L].p(SEQ) == [36, 40] and r["m" + L].at(SEQ) == [1, 1] and len(r["pump" + L].c(SEQ)) > 0
         and not r["drop" + L].n(SNARE) and r["bars" + L].at(SEQ) == [1] and r["bar" + L].p(SEQ) == [36],
     lambda r: r["m" + L].p(SEQ) == [40] and not r["pump" + L].c(SEQ) and len(r["drop" + L].n(SNARE)) == 2 and r["bar" + L].p(SEQ) == [36, 38],
     lambda r: not r["ctl" + L].c(SEQ) and r["ctl" + L].p(SEQ) == [36] and len(r["kit"].n(SNARE)) == 2 and r["two"].at(SEQ) == [1, 17])
item("E3", "a TAKE note past the section's end: built with MAP lines, up to four quarters", {
     "map": take(2400).replace("SONG", "MAP exact\nSONG", 1), "far": take(1920 + 1921).replace("SONG", "MAP exact\nSONG", 1), "edge": take(1920 + 1920).replace("SONG", "MAP exact\nSONG", 1), "nomap": take(2400), "ctl": take(1920)},
     lambda r: r["map"].rc == 0 and r["map"].n(BASS)[0][1] == 2400 and r["edge"].rc == 0 and r["far"].rc != 0, lambda r: r["map"].rc != 0,
     lambda r: r["nomap"].rc != 0 and r["ctl"].n(BASS)[0][1] == 1920)
def inside(w): return {"pat": chart(f"PAT a SEQ\n{w}\nM C2 16\n" + sec(1, "1 a\n")), "drum": chart(f"PAT a SEQ\nM C2 16\nPAT k KICK\n{w}\nkick X...\n" + sec(1, "1 a\n1 k\n")),
                       "sec": chart("PAT a SEQ\nM C2 16\n" + sec(1, f"{w}\n1 a\n"))}
E4 = {k + w[0]: v for w in ("LANE SEQ channel=3", "PPQ 480", "MAP exact") for k, v in inside(w).items()}
E4.update({"out": "MAP exact\n" + chart("PAT a SEQ\nM C2 16\n" + sec(1, "1 a\n")), "ctl": chart("PAT a SEQ\nM C2 16\n" + sec(1, "1 a\n"), extra="LANE SEQ channel=3\nPPQ 480\n")})
item("E4", "LANE, PPQ, MAP inside a pattern or section: unknown word, unknown drum, unreadable place", E4,
     lambda r: all(r["pat" + c].rc and r["pat" + c].says("unknown pattern line") and r["drum" + c].says("unknown drum") and r["sec" + c].says("cannot read the place") for c in "LPM"),
     lambda r: all(r[k + c].says("line outside a PAT or SECTION") for k in ("pat", "drum", "sec") for c in "LPM"),
     lambda r: r["out"].says("line outside a PAT or SECTION") and r["ctl"].rc == 0)
def part(o): return chart("PAT a mine\nM C4 16\n" + sec(1, "1 a\n"), extra=f"PART mine notes {o}\n")
item("E5", "PART vol=loud passes, program=loud is refused", {"a": part("program=81 vol=loud rev=x"), "bad": part("program=loud"), "ctl": part("program=81")},
     lambda r: r["a"].rc == 0 and r["a"].m.sha == r["ctl"].m.sha, lambda r: r["a"].rc != 0, lambda r: r["bad"].rc != 0 and r["ctl"].rc == 0)
def lane(o): return chart("PAT a SEQ\nM C2 16\n" + sec(1, "1 a\n"), extra=f"LANE SEQ channel=3{o}\n")
item("E6", "LANE takes name= as its last option", {"a": lane(' name="My own line"'), "early": lane(' name="My own line" program=81'), "bad": lane(" colour=red"), "ctl": lane(" program=81")},
     lambda r: r["a"].rc == 0 and r["a"].lane(SEQ)["name"] == "My own line" and r["early"].rc != 0, lambda r: r["a"].rc != 0,
     lambda r: r["bad"].rc != 0 and r["ctl"].lane(SEQ)["prog"] == [81])
def pairs(r, no): return [(n[0] - w, min((t for t, _ in r.lane(no)["bends"] if abs(t - w) < 60), default=None) - w) for n, w in zip(r.n(no), range(480, 480 + 1920 * 16, 1920))]
item("E7", "a glide starts at the note's real start only when the note is early", {
     "a": chart("PAT a BASS\nBEND 5 0 > -2 4\nM r 4 C2 12\n" + sec(16, "1-16 a\n")), "ctl": chart("PAT a SEQ\nBEND 5 0 > -2 4\nM r 4 C2 12\n" + sec(16, "1-16 a\n"))},
     lambda r: all(b == min(n, 0) for n, b in pairs(r["a"], BASS)) and any(n > 0 for n, b in pairs(r["a"], BASS)) and any(n < 0 for n, b in pairs(r["a"], BASS)),
     lambda r: all(b == n for n, b in pairs(r["a"], BASS)), lambda r: all(b == n == 0 for n, b in pairs(r["ctl"], SEQ)))
item("E8", "the product's own example: BEND below the last G line of `replies` is never played, with a warning", {"a": None, "ctl": "moved"},
     lambda r: r["a"].says("chart.control.outside") and not r["a"].b(13), lambda r: bool(r["a"].b(13)), lambda r: bool(r["ctl"].b(13)) and not r["ctl"].says("chart.control.outside"))
item("E9", "a control below the last line: played after drum rows and N lines, not after G M S A", {
     "drum": chart("PAT a SNARE\nsnare XXXXXXXXXXXXXXXX\nSWELL 1 20 > 100 8\n" + sec(1, "1 a\n")), "n": chart("PAT a SEQ\nN 1:16:C2:100\nSWELL 1 20 > 100 8\nDIP 9 -1 4\n" + sec(1, "1 a\n")),
     **{k: chart(f"PAT a {'ANVIL' if k == 'A' else 'SEQ'}\n{v}\nSWELL 1 20 > 100 8\n" + sec(1, "1 a\n"))
        for k, v in {"G": "G X--- ---- ---- ---- : C2", "M": "M C2 16", "S": "S " + "C2 " * 16, "A": "A A... .... .... ...."}.items()}, "ctl": chart("PAT a SEQ\nSWELL 1 20 > 100 8\nM C2 16\n" + sec(1, "1 a\n"))},
     lambda r: len(r["drum"].c(SNARE)) > 5 and len(r["n"].c(SEQ)) > 5 and len(r["n"].b(SEQ)) > 3 and all(r[k].says("chart.control.outside") for k in "GMSA") and not any(r[k].c(SEQ) for k in "GMS") and not r["A"].c(7),
     lambda r: not r["drum"].c(SNARE) and not r["n"].c(SEQ), lambda r: len(r["ctl"].c(SEQ)) > 5)
def loud(r): return [i + 1 for i, v in enumerate(r.v(SEQ)) if v > 92]
item("E10", "S line: every fourth sixteenth is louder, whatever unit= is", {
     "two": chart("PAT a SEQ unit=2\nS " + "C2 " * 8 + "\n" + sec(1, "1 a\n")), "half": chart("PAT a SEQ unit=0.5\nS " + "C2 " * 32 + "\n" + sec(1, "1 a\n")), "ctl": chart("PAT a SEQ\nS " + "C2 " * 16 + "\n" + sec(1, "1 a\n"))},
     lambda r: loud(r["two"]) == [1, 3, 5, 7] and loud(r["half"]) == [1, 9, 17, 25], lambda r: loud(r["two"]) == [1, 5], lambda r: loud(r["ctl"]) == [1, 5, 9, 13])

# second set, written after the first results and before its own first run
item("D5b", "CLEAR leaves DIP and CC too", {
     "a": chart("PAT a SEQ\nM C2 16\nBAR 2\nDIP 1 -1 4\nCC 1 1 20 > 100 8\nM D2 16\nPAT b = a\nCLEAR 2\nBAR 2\nM G2 16\n" + sec(2, "1-2 b\n")), "ctl": chart("PAT b SEQ\nM C2 16\nM G2 16\n" + sec(2, "1-2 b\n"))},
     lambda r: r["a"].p(SEQ) == [36, 43] and any(x >= 17 and y == -1 for x, y in r["a"].b(SEQ)) and len(r["a"].c(SEQ, 1)) > 5, lambda r: not r["a"].b(SEQ) and not r["a"].c(SEQ, 1),
     lambda r: r["ctl"].p(SEQ) == [36, 43] and not r["ctl"].b(SEQ))
item("D18b", "a use whose steps lie outside the bar plays nothing; the only remark is the empty bar, and only when no lane plays there", {
     "past": chart(E + sec(2, "1 q\n2:17-20 q\n1-2 f\n").replace("1-2 f", "1 f")), "back": chart(E + sec(2, "1,f\n").replace("1,f", "1 q\n2:9-5 q\n1 f")),
     "other": chart(E + K + sec(2, "1 q\n2:17-20 q\n1 f\n1-2 k\n")), "zero": chart(E + sec(2, "1 q\n2:0-4 q\n1 f\n")), "ctl": chart(E + sec(2, "1 q\n2:1-4 q\n1 f\n"))},
     lambda r: not [x for k in ("past", "back", "other") for x in r[k].at(SEQ) if x > 16] and all(r[k].says("no notes start in bar 2") for k in ("past", "back")) and not r["other"].says("no notes start") and r["zero"].m.sha == r["ctl"].m.sha,
     lambda r: r["past"].rc != 0, lambda r: [x for x in r["ctl"].at(SEQ) if x > 16] == [17, 18, 19, 20])
G9 = "PAT a SEQ\nG X--- ---- ---- ---- : C2\n"
item("E9b", "the warning's own advice works: BAR 1 before the control, or the control above the notes", {
     "a": chart(G9 + "BAR 1\nSWELL 1 20 > 100 8\n" + sec(1, "1 a\n")), "ctl": chart("PAT a SEQ\nSWELL 1 20 > 100 8\nG X--- ---- ---- ---- : C2\n" + sec(1, "1 a\n"))},
     lambda r: r["a"].m.sha == r["ctl"].m.sha and not r["a"].says("chart.control.outside"), lambda r: r["a"].m.sha == r["ctl"].m.sha and not r["a"].says("chart.control.outside"), lambda r: len(r["ctl"].c(SEQ)) > 5)
# third set, written after the second results
item("D9b", "a longer bar 1 gives the warning when a later bar is shorter; without a shorter bar none", {
     "a": chart(D9 + sec(4, "METRE 1 5/4\nMETRE 4 3/4\n1-4 a\n")), "long": chart(D9 + sec(4, "METRE 1 5/4\n1-4 a\n")), "ctl": chart(D9 + sec(4, "METRE 4 3/4\n1-4 a\n"))},
     lambda r: r["a"].says("pattern a has bars") and not r["long"].says("pattern a has bars"), lambda r: not r["a"].says("pattern a has bars"), lambda r: not r["ctl"].says("pattern a has bars"))
item("D19b", "over with skip= while a drum plays: no remark at all", {
     "a": chart(D19 + K + sec(4, "1-4 a\n1-4 b over skip=2,4\n1-4 k\n")), "ctl": chart(D19 + K + sec(4, "1-4 a\n1-4 b over\n1-4 k\n"))},
     lambda r: r["a"].at(SEQ) == [1, 33] and not r["a"].says("no notes start"), lambda r: r["a"].says("no notes start"), lambda r: len(r["ctl"].n(SEQ)) == 4)
item("E5b", "PART: kit= is read for drums only, open= for a guitar or without program=, pan= always", {
     "kit": part("program=81 kit=loud"), "open": part("program=81 open=loud"), "pan": part("program=81 pan=loud"), "openonly": part("open=loud"),
     "drums": chart("PAT k mine\nkick X...\n" + sec(1, "1 k\n"), extra="PART mine drums kit=loud\n"), "guitar": chart("PAT g mine\nM C2 16\n" + sec(1, "1 g\n"), extra="PART mine guitar program=30 open=loud\n"),
     "ctl": chart("PAT k mine\nkick X...\n" + sec(1, "1 k\n"), extra="PART mine drums kit=16\n")},
     lambda r: r["kit"].rc == r["open"].rc == 0 and all(r[k].rc and r[k].says("cannot read this line") for k in ("pan", "openonly", "drums", "guitar")),
     lambda r: bool(r["kit"].rc and r["open"].rc), lambda r: r["ctl"].rc == 0)
# fourth set
chug = lambda g, m: "".join(f"PAT {l}g {l}\nG {g} : C2{m[0]} C2{m[1]} C2{m[2]} C2{m[3]}\n" for l in ("GTR", "GTW", "GTS")) + sec(1, "1 GTRg, GTWg, GTSg\n")
item("D2b", "the same on GTR, GTW and GTS, with x", {"x": chart(chug("x... x... x... x...", "'/\\~")), "plain": chart(chug("x... x... x... x...", [""] * 4)), "O": chart(chug("O--- O--- O--- O---", "'/\\~"))},
     lambda r: r["x"].m.sha == r["plain"].m.sha, lambda r: all(r["x"].b(t) for t in (13, 14, 15)), lambda r: all(r["O"].b(t) and r["O"].c(t, 1) for t in (13, 14, 15)))
item("D5c", "PUMP written under the notes holds after CLEAR of its bar", {"a": chart("PAT a SEQ\nM C2 16\nPUMP 50\nM D2 16\nCLEAR 2\nBAR 2\nM G2 16\n" + sec(2, "1-2 a\n")), "ctl": chart("PAT a SEQ\nM C2 16\nM G2 16\n" + sec(2, "1-2 a\n"))},
     lambda r: r["a"].p(SEQ) == [36, 43] and len([x for x, y in r["a"].c(SEQ) if x >= 17]) == 16, lambda r: not [x for x, y in r["a"].c(SEQ) if x >= 17], lambda r: r["ctl"].p(SEQ) == [36, 43] and not r["ctl"].c(SEQ))
LY = lambda layer, notes, bars=1: chart(f"{layer}\nPAT a {layer.split()[3]}\n{notes}\n" + sec(bars, f"1-{bars} a\n"))
item("D13b", "D13, D14 and D15 with LAYER lines, and the edge of min=3 at 2.6 steps", {
     "min": LY("LAYER ARP from LEAD min=3", "M C4' 3 D4 3 E4 10"), "later": LY("LAYER ARP from SEQ later=3", "M r 14 C4 2", 2), "sub": LY("LAYER SUB from BASS up=-12", "M E1 16"),
     "edge": LY("LAYER ARP from LEAD min=3", "N 1:2.6:C4:100 9:2.59:D4:100"), "ctl": LY("LAYER ARP from LEAD", "M C4' 3 D4 3 E4 10")},
     lambda r: r["min"].p(ARP) == [62, 64] and r["later"].at(ARP) == [18] and r["sub"].p(SUB) == [28] and r["edge"].p(ARP) == [60], lambda r: r["min"].p(ARP) == [60, 62, 64], lambda r: r["ctl"].p(ARP) == [60, 62, 64])
# the same charts as funk, without a CHART line, as the funk sheet sends them: SEQ -> SYNB, ARP -> FX, LEAD stays, BASS stays
FUNK_TRACK = {SEQ: 9, ARP: 27, LEAD: 22, BASS: 8, KICK: 1, SNARE: 2}
for no, what, ch, *tests in list(ITEMS):
    if no in ("D5", "D5b", "D8", "D9", "D13", "D14", "D18", "D18b", "D19", "D19b", "D9b", "E7", "E9b", "E10"):
        ITEMS.append((no + "-funk", what, {k: b.replace("CHART 3\n", "").replace("SEQ", "SYNB").replace("ARP", "FX") for k, b in ch.items()}, *tests))

def text_of(no, key, body):
    if no != "E8": return body
    s = open(EXAMPLE, encoding="utf-8").read()
    if body == "moved": s = s.replace("BEND 11 0 > -1 6\n", "", 1).replace("PAT replies GTR\nG .... ..O- .... O-.. : F#3f G3f\n", "PAT replies GTR\nG .... ..O- .... O-.. : F#3f G3f\nBEND 11 0 > -1 6\n", 1)
    return s
def run(job):
    tag, no, key, body, again = job
    name, *flags = key.split("+"); folder = f"{OUT}{tag}-{again}/"; f = folder + f"{no}-{key.replace('+--', '-')}"
    open(f + ".mgchart", "w", newline="\n", encoding="utf-8").write(text_of(no, key, body))
    if os.path.exists(f + ".mid"): os.remove(f + ".mid")  # my own output of an earlier start
    r = subprocess.run([BINS[tag], "midi-export", f + ".mgchart", "--dialect", "funk" if no.endswith("-funk") else "industrial", "--out", f + ".mid", *flags], capture_output=True, text=True, timeout=60,
                       cwd=folder, env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
    msg = (r.stdout + r.stderr).replace(folder, "")
    return tag, no, key, again, R(r.returncode, msg, Midi(f + ".mid") if os.path.exists(f + ".mid") else None, no.endswith("-funk"))
def check(job):
    """`midigenesis_ws studio chart check`: the severity and code of each finding, with its line"""
    tag, no, key = job; f = f"{OUT}{tag}-1/{no}-{key.replace('+--', '-')}.mgchart"
    r = subprocess.run([BINS[tag].replace("midigenesis.exe", "midigenesis_ws.exe"), "studio", "chart", "check", f, "--dialect", "funk" if no.endswith("-funk") else "industrial", "--json"],
                       capture_output=True, text=True, timeout=60, cwd=f"{OUT}{tag}-1/", env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
    try: return job, sorted("%s %s (line %d)" % (x["severity"], x["code"], x["line"]) for x in json.loads(r.stdout)["result"]["findings"])
    except Exception: return job, ["cannot be read: rc %d %s" % (r.returncode, r.stdout[:200] + r.stderr[:200])]
def judge(fn, r):
    try: return bool(fn(r))
    except Exception as e: return "%s: %s" % (type(e).__name__, e)
if __name__ == "__main__":
    for t in BINS:
        for a in (1, 2): os.makedirs(f"{OUT}{t}-{a}", exist_ok=True)
    jobs = [(t, no, k, b, a) for t in BINS for no, _, ch, *_ in ITEMS for k, b in ch.items() for a in (1, 2)]
    got = {}
    with ThreadPoolExecutor(4) as pool:
        for tag, no, key, again, r in pool.map(run, jobs): got[tag, no, key, again] = r
        checks = dict(pool.map(check, [j[:3] for j in jobs if j[4] == 1]))
    same = lambda a, b: (a.rc, a.msg, a.m and a.m.sha) == (b.rc, b.msg, b.m and b.m.sha)
    print("exports", len(jobs), "| twice equal:", all(same(got[t, n, k, 1], got[t, n, k, 2]) for t, n, k, a in got))
    print("two programs differ in:", sorted({(n, k) for t, n, k, a in got if not same(got["1996", n, k, 1], got["5a4c", n, k, 1])}) or "nothing")
    print("their chart checks differ in:", [k[1:] for k, v in checks.items() if k[0] == "1996" and v != checks[("5a4c",) + k[1:]]] or "nothing")
    for no, what, ch, read, text, control, _ in ITEMS:
        r = {k: got["1996", no, k, 1] for k in ch}
        print(f"\n## {no} {what}\n   as read: {judge(read, r)} | as the text says: {judge(text, r)} | control: {judge(control, r)}")
        for k in ch: print(f"   [{k}] rc {r[k].rc} :: " + r[k].msg.strip().replace("\n", " / ") + "\n      check: " + ("; ".join(checks["1996", no, k]) or "no finding"))
        if no in sys.argv[1:]:
            for k in ch:
                if r[k].m: print("  ", k, {n: {q: x[q][:24] for q in ("notes", "bends", "cc", "prog") if x[q]} for n, x in r[k].m.tr.items() if x["notes"] or x["bends"] or x["cc"]})
