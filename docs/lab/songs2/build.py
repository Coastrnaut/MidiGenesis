"""Lab round 2: four more AI-authored MGL songs, H and E versions (research only; no product code).
H = melody written by the AI as THEMEs exactly as long as the harmony loop, chord tones on beats 1 and 3.
E = the same plan with the melody tracks replaced by the top cookbook lead engine (with a REGISTER).
Before compiling, every THEME is checked offline: each bar's durations must sum to the bar length, the theme must
span whole bars, and its strong-beat onsets are checked against the chords of the harmony it plays over.
Writes NAME_H.mgl / NAME_E.mgl here, compiles seeds 1-3 into OUT, runs `analyze` and ../songs/fit.py, prints a table
and writes OUT/summary.json.
Every compiled song is also kept in out/experiments/lab-songs2/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py).
Usage: python -I build.py OUT_DIR"""
import json, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import melody as melody_lab
from fractions import Fraction as F

HERE = os.path.dirname(os.path.abspath(__file__))
B = os.path.normpath(os.path.join(HERE, "..", "..", "..", "build", "windows-msvc", "Release", "midigenesis.exe"))
sys.path.insert(0, os.path.join(HERE, ".."))
from keep_songs import Songs, command_of  # noqa: E402
FIT = os.path.normpath(os.path.join(HERE, "..", "songs", "fit.py"))
SEEDS = [1, 2, 3]

SONGS = {
# ---------------------------------------------------------------- 1. boom-bap
"boombap_corner_light": dict(brief="boom-bap hip-hop beat with a jazzy sample-like keys loop", head='''MGL 1
COMPOSITION "Corner Light"
KEY D_MINOR
TEMPO 90
METER 4/4
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.3; HARMONY loop }
SECTION VERSE1 16 BARS { TYPE VERSE; ENERGY 0.55; HARMONY loop }
SECTION HOOK1 8 BARS { TYPE CHORUS; ENERGY 0.7; HARMONY hook }
SECTION VERSE2 16 BARS { TYPE VERSE; ENERGY 0.6; HARMONY loop }
SECTION HOOK2 8 BARS { TYPE CHORUS; ENERGY 0.75; HARMONY hook }
SECTION OUTRO 4 BARS { TYPE OUTRO; ENERGY 0.3; HARMONY loop }
HARMONY loop { Dm9 | Gm7 | Bbmaj7 | A7 }
HARMONY hook { Gm9 | C9 | Fmaj7 | A7 }''',
 themes='''THEME SAMPLE { MOTIF D5 C5 A4 F4 E4 F4 G4 Bb4 D5 R A4 Bb4 C5 D5 C5 A4 G4 A4 Bb4 C#5 E5; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4. 1/8 1/4 1/4 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4. 1/8 }
THEME HOOK_TUNE { MOTIF D5 D5 R C5 Bb4 A4 E5 E5 R D5 C5 Bb4 F5 F5 R E5 C5 A4 C#5 D5 E5 G5; RHYTHM 1/8 1/8 1/8 1/8 1/4 1/4 1/8 1/8 1/8 1/8 1/4 1/4 1/8 1/8 1/8 1/8 1/4 1/4 1/4 1/8 1/8 1/2 }''',
 theme_harm={"SAMPLE": "loop", "HOOK_TUNE": "hook"},
 accomp='''TRACK DRUMS { ENGINE drums_breakbeat; ROLE DRUMS; IN INTRO { MUTE }; IN HOOK1 { ENGINE pc_breakbeat_variation }; IN HOOK2 { ENGINE pc_breakbeat_variation } }
TRACK BASS { ENGINE bi_syncopated_anticipation; ROLE BASS; REGISTER E1..G2; PROGRAM 33; IN INTRO { MUTE } }
TRACK KEYS { ENGINE gv_ghost_variation; ROLE PIANO; REGISTER F2..F4; PROGRAM 4; DENSITY 0.6; IN HOOK1 { DENSITY 1 }; IN HOOK2 { DENSITY 1 } }''',
 h='''TRACK SAMPLE_TOP { ROLE LEAD; THEME SAMPLE; SECTIONS INTRO, VERSE1, VERSE2, OUTRO; PROGRAM 4 }
TRACK HOOK_VIBES { ROLE LEAD; THEME HOOK_TUNE; SECTIONS HOOK1, HOOK2; PROGRAM 11 }''',
 e='''TRACK LEAD { ENGINE contour_flat; ROLE LEAD; REGISTER C4..C6; PROGRAM 4; IN HOOK1 { PARAM rest = 0.1 } }''',
 weights=None),

# ---------------------------------------------------------------- 2. cinematic
"cinematic_first_light": dict(brief="cinematic heroic theme with strings and brass building to a climax", head='''MGL 1
COMPOSITION "First Light"
KEY D_MAJOR
TEMPO 96
METER 4/4
SECTION OPENING 8 BARS { TYPE INTRO; ENERGY 0.25; HARMONY hero }
SECTION THEME 8 BARS { TYPE VERSE; ENERGY 0.45; HARMONY hero }
SECTION BUILD 8 BARS { TYPE BUILD; ENERGY 0.7; HARMONY rise }
SECTION CLIMAX 16 BARS { TYPE CLIMAX; ENERGY 0.95; HARMONY hero }
SECTION CODA 4 BARS { TYPE OUTRO; ENERGY 0.35; HARMONY coda }
HARMONY hero { D | Bm | G | A | D | F#m | G A | D }
HARMONY rise { Bm | G | D | A | Bm | G | Em | A }
HARMONY coda { Bb | C | D | D }''',
 themes='''THEME HERO { MOTIF D4 E4 F#4 A4 B4 A4 F#4 G4 A4 B4 D5 E5 C#5 B4 D5 C#5 D5 E5 A5 F#5 E5 D5 B4 C#5 E5 D5; RHYTHM 1/4. 1/8 1/4 1/4 1/4. 1/8 1/2 1/4. 1/8 1/4 1/4 1/2 1/4 1/4 1/4. 1/8 1/4 1/4 1/2 1/4 1/4 1/4 1/4 1/4 1/4 1/1 }
THEME HERO_HIGH FROM HERO { TRANSFORM TRANSPOSE 12 }
THEME RISE { MOTIF F#4 G4 A4 B4 G4 A4 B4 D5 A4 B4 C#5 D5 C#5 B4 C#5 E5 D5 C#5 D5 F#5 D5 E5 F#5 G5 E5 F#5 G5 B5 A5; RHYTHM 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/1 }''',
 theme_harm={"HERO": "hero", "HERO_HIGH": "hero", "RISE": "rise"},
 accomp='''TRACK LOW { ENGINE bass_pedal; ROLE BASS; REGISTER E1..D3; PROGRAM 43 }
TRACK STRINGS_PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER G2..D4; PROGRAM 49; IN BUILD { MUTE }; IN CLIMAX { MUTE } }
TRACK OSTINATO { ENGINE comp_ostinato; ROLE PIANO; REGISTER A2..A4; SECTIONS BUILD, CLIMAX; PROGRAM 48 }
TRACK TIMPANI { ENGINE drums_half_time; ROLE DRUMS; SECTIONS BUILD, CLIMAX }''',
 h='''TRACK HORNS { ROLE BRASS; THEME HERO; SECTIONS THEME, CLIMAX; PROGRAM 60 }
TRACK VIOLINS { ROLE STRINGS; THEME RISE; SECTIONS BUILD; PROGRAM 48 }
TRACK VIOLINS_HI { ROLE STRINGS; THEME HERO_HIGH; SECTIONS CLIMAX; PROGRAM 48 }''',
 e='''TRACK LEAD { ENGINE motif_interpolation; ROLE LEAD; REGISTER D4..D6; SECTIONS THEME, BUILD, CLIMAX; PROGRAM 60 }''',
 weights="cinematic"),

# ---------------------------------------------------------------- 3. neo-soul
"neosoul_slow_hours": dict(brief="neo-soul / R&B ballad with extended chords (9ths and 11ths)", head='''MGL 1
COMPOSITION "Slow Hours"
KEY Eb_MAJOR
TEMPO 68
METER 4/4
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.25; HARMONY verse }
SECTION VERSE1 8 BARS { TYPE VERSE; ENERGY 0.4; HARMONY verse }
SECTION CHORUS1 8 BARS { TYPE CHORUS; ENERGY 0.6; HARMONY chorus }
SECTION VERSE2 8 BARS { TYPE VERSE; ENERGY 0.45; HARMONY verse }
SECTION CHORUS2 8 BARS { TYPE CHORUS; ENERGY 0.65; HARMONY chorus }
SECTION OUTRO 4 BARS { TYPE OUTRO; ENERGY 0.25; HARMONY chorus }
HARMONY verse { Abmaj9 | Gm7 | Fm9 | Bb13 }
HARMONY chorus { Ebmaj9 | Cm11 | Abmaj9 | Bb13 }''',
 themes='''THEME VERSE_TUNE { MOTIF R Bb4 C5 Eb5 C5 Ab4 G4 F4 Bb4 C5 Bb4 Ab4 G4 F4 C5 Bb4 Ab4 G4 F4; RHYTHM 1/8 1/8 1/8 1/8 1/4 1/4 1/4. 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4. 1/8 1/2 1/4 1/4 }
THEME CHORUS_TUNE { MOTIF D5 Eb5 F5 Eb5 D5 C5 G4 Bb4 Eb5 F5 G5 F5 Eb5 Bb4 F4 C5; RHYTHM 1/4. 1/8 1/4 1/8 1/8 1/2 1/4 1/4 1/4. 1/8 1/4 1/8 1/8 1/2 1/4 1/4 }''',
 theme_harm={"VERSE_TUNE": "verse", "CHORUS_TUNE": "chorus"},
 accomp='''TRACK DRUMS { ENGINE drums_broken_beat; ROLE DRUMS; IN INTRO { MUTE }; IN OUTRO { MUTE } }
TRACK BASS { ENGINE bi_syncopated_anticipation; ROLE BASS; REGISTER E1..G2; PROGRAM 33 }
TRACK RHODES { ENGINE gv_ghost_variation; ROLE PIANO; REGISTER G2..G4; PROGRAM 4 }
TRACK STRINGS { ENGINE pad_voice_led; ROLE PAD; REGISTER G5..G6; SECTIONS CHORUS1, CHORUS2, OUTRO; PROGRAM 49 }''',
 h='''TRACK VOX_VERSE { ROLE LEAD; THEME VERSE_TUNE; SECTIONS VERSE1, VERSE2; PROGRAM 85 }
TRACK VOX_CHORUS { ROLE LEAD; THEME CHORUS_TUNE; SECTIONS CHORUS1, CHORUS2; PROGRAM 85 }''',
 e='''TRACK VOX { ENGINE antecedent_consequent; ROLE LEAD; REGISTER C4..C6; SECTIONS VERSE1, CHORUS1, VERSE2, CHORUS2; PROGRAM 85 }''',
 weights=None),

# ---------------------------------------------------------------- 4. deep house
"deephouse_after_hours": dict(brief="deep house groove with a vocal-like hook", head='''MGL 1
COMPOSITION "After Hours"
KEY A_MINOR
TEMPO 122
METER 4/4
SECTION INTRO 8 BARS { TYPE INTRO; ENERGY 0.3; HARMONY groove }
SECTION GROOVE 16 BARS { TYPE VERSE; ENERGY 0.55; HARMONY groove }
SECTION HOOK1 16 BARS { TYPE CHORUS; ENERGY 0.8; HARMONY groove }
SECTION BREAK 8 BARS { TYPE BREAKDOWN; ENERGY 0.35; HARMONY breakdown }
SECTION HOOK2 16 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY groove }
SECTION OUTRO 8 BARS { TYPE OUTRO; ENERGY 0.3; HARMONY groove }
HARMONY groove { Am9 | Fmaj9 | Dm9 | Em7 }
HARMONY breakdown { Fmaj9 | G | Em7 | Am9 }''',
 themes='''THEME HOOK { MOTIF R E5 E5 D5 C5 B4 A4 R E5 E5 D5 C5 A4 R A5 A5 G5 F5 E5 D5 E5 G5 E5 B4 R; RHYTHM 1/8 1/8 1/8 1/8 1/4 1/8 1/8 1/8 1/8 1/8 1/8 1/4 1/4 1/8 1/8 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }
THEME ADLIB { MOTIF C5 A4 G4 B4 D5 C5 B4 G4 A4 B4; RHYTHM 1/2 1/4 1/4 1/2 1/4 1/4 1/2 1/4 1/4 1/1 }''',
 theme_harm={"HOOK": "groove", "ADLIB": "breakdown"},
 accomp='''TRACK DRUMS { ENGINE drums_four_on_floor; ROLE DRUMS; IN BREAK { MUTE } }
TRACK BASS { ENGINE tresillo_bass; ROLE BASS; REGISTER E1..C3; PROGRAM 38; IN BREAK { MUTE } }
TRACK STABS { ENGINE at_ostinato_development; ROLE CHORDS; REGISTER F2..F4; PROGRAM 4; IN INTRO { MUTE } }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER A5..A6; SECTIONS BREAK, HOOK2; PROGRAM 89 }''',
 h='''TRACK VOX_HOOK { ROLE LEAD; THEME HOOK; SECTIONS HOOK1, HOOK2; PROGRAM 54 }
TRACK VOX_ADLIB { ROLE LEAD; THEME ADLIB; SECTIONS BREAK; PROGRAM 54 }''',
 e='''TRACK VOX { ENGINE motif_interval_contraction; ROLE LEAD; REGISTER C4..C6; SECTIONS HOOK1, BREAK, HOOK2; PROGRAM 54 }''',
 weights="techno"),
}

KEY_METRICS = ["melody.motif_recurrence", "melody.stepwise_ratio", "melody.interval_entropy", "melody.range_usage",
               "arrangement.register_collisions", "harmony.chord_tone_ratio", "arrangement.section_contrast"]

# ---------------------------------------------------------------- offline theme checker
NOTE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
QUAL = {"": [0, 4, 7], "m": [0, 3, 7], "7": [0, 4, 7, 10], "maj7": [0, 4, 7, 11], "m7": [0, 3, 7, 10],
        "9": [0, 4, 7, 10, 14], "maj9": [0, 4, 7, 11, 14], "m9": [0, 3, 7, 10, 14], "m11": [0, 3, 7, 10, 14, 17],
        "13": [0, 4, 7, 10, 14, 21], "6": [0, 4, 7, 9], "sus4": [0, 5, 7], "7sus4": [0, 5, 7, 10]}


def pc(name):
    m = re.match(r"([A-G])([#b]*)", name)
    return (NOTE[m.group(1)] + m.group(2).count("#") - m.group(2).count("b")) % 12, m.end()


def chord_pcs(sym):
    root, i = pc(sym)
    return {(root + x) % 12 for x in QUAL[sym[i:].split("/")[0]]}


def dur(tok):
    base, dots = tok.rstrip("."), len(tok) - len(tok.rstrip("."))
    d = F(base)
    return d * (2 - F(1, 2 ** dots))


def parse_themes(text):
    out = {}
    for name, body in re.findall(r"THEME (\w+)(?: FROM \w+)? \{([^}]*)\}", text):
        m = re.search(r"MOTIF ([^;]+);\s*RHYTHM ([^;}]+)", body)
        if m:
            out[name] = (m.group(1).split(), [dur(t) for t in m.group(2).split()])
    return out


def parse_harmonies(head):
    return {n: [b.split() for b in body.split("|")] for n, body in re.findall(r"HARMONY (\w+) \{([^};]*)", head)}


def check_theme(name, motif, rhythm, harm, bar=F(1)):
    """Return (problems, strong_ct, strong_n). Assumes 4/4 (all four songs)."""
    probs = []
    if len(motif) != len(rhythm):
        probs.append(f"{name}: {len(motif)} pitches vs {len(rhythm)} durations")
    total = sum(rhythm)
    if total != bar * len(harm):
        probs.append(f"{name}: length {total} whole notes, harmony loop is {len(harm)} bars")
    t, ct, n = F(0), 0, 0
    for p, d in zip(motif, rhythm):
        b, pos = int(t // bar), t % bar
        if pos + d > bar:
            probs.append(f"{name}: {p} at bar {b + 1} pos {pos} crosses the barline")
        if p != "R" and pos in (0, F(1, 2)) and b < len(harm):
            chords = harm[b]
            sym = chords[int(pos * len(chords))]
            n += 1
            if pc(p)[0] in chord_pcs(sym):
                ct += 1
            else:
                probs.append(f"{name}: strong-beat {p} at bar {b + 1} pos {pos} not in {sym} (warning)")
        t += d
    return probs, ct, n


def check_song(s):
    harms = parse_harmonies(s["head"])
    themes = parse_themes(s["themes"])
    report = []
    for name, (motif, rhythm) in themes.items():
        h = harms[s["theme_harm"][name]]
        probs, ct, n = check_theme(name, motif, rhythm, h)
        report += probs
        report.append(f"{name}: strong-beat chord tones {ct}/{n}")
    return report


def run(args):
    return subprocess.run([B] + args, capture_output=True, text=True)


def main(out, only=None):
    os.makedirs(out, exist_ok=True)
    songs = Songs("lab-songs2")
    summary = {}
    for name, s in SONGS.items():
        if only and name not in only:
            continue
        for line in check_song(s):
            print("  check", line)
        for ver in ("H", "E"):
            plan = "\n".join([s["head"], s["themes"] if ver == "H" else "", s["accomp"], s[ver.lower()]])
            plan = "\n".join(l for l in plan.splitlines() if l.strip()) + "\n"
            path = os.path.join(HERE, f"{name}_{ver}.mgl")
            open(path, "w", newline="\n").write(plan)
            v = run(["mgl", "validate", path])
            if v.returncode:
                print(name, ver, "VALIDATE FAILED", v.stdout, v.stderr); continue
            runs = []
            for seed in SEEDS:
                mid, proj = os.path.join(out, f"{name}_{ver}_s{seed}.mid"), os.path.join(out, f"{name}_{ver}_s{seed}.mgproj")
                c = run(["mgl", "compile", path, "--seed", str(seed), "--out", mid, "--project", proj])
                if c.returncode:
                    print(name, ver, seed, "COMPILE FAILED", c.stdout[-400:], c.stderr[-400:]); continue
                songs.keep(mid, ver, name, seed, command=command_of(c.args), sources=[path, proj])
                a = json.loads(run(["analyze", proj] + (["--weights", s["weights"]] if s["weights"] else [])).stdout)
                f = json.loads(subprocess.run([sys.executable, "-I", FIT, proj], capture_output=True, text=True).stdout)
                mel_names = re.findall(r"^TRACK (\w+)", s[ver.lower()], re.M)
                leads = {k: x for k, x in f.items() if k in mel_names}
                runs.append({"seed": seed, "gate": a["hardGatePassed"], "composite": (a.get("composite") or {}).get("score"),
                             "metrics": {m: a["metrics"][m].get("value") for m in KEY_METRICS if m in a["metrics"]},
                             "lead_fit": leads, "merged_melody": melody_lab.metrics(proj, set(mel_names))})
            summary[f"{name}_{ver}"] = runs
    json.dump(summary, open(os.path.join(out, "summary.json"), "w"), indent=1)
    for k, runs in summary.items():
        if not runs:
            continue
        def avg(f):
            xs = [f(r) for r in runs if f(r) is not None]
            return sum(xs) / len(xs) if xs else float("nan")
        sbc = avg(lambda r: sum((x["strong_beat_chord_tones"] or 0) * x["notes"] for x in r["lead_fit"].values()) / max(1, sum(x["notes"] for x in r["lead_fit"].values())))
        comp = avg(lambda r: r["composite"])
        rng = runs[0]["lead_fit"]
        print(f"{k:30s} gate={all(r['gate'] for r in runs)} comp={comp:.3f} " + " ".join(f"{m.split('.')[1][:12]}={avg(lambda r, m=m: r['metrics'].get(m)):.2f}" for m in KEY_METRICS)
              + " | merged " + " ".join(f"{m[:8]}={avg(lambda r, m=m: r['merged_melody'][m]):.2f}" for m in ("stepwise", "interval_entropy", "range_usage"))
              + f" lead_strong_ct={sbc:.2f} lead_range=" + ",".join(f"{x['range'][0]}-{x['range'][1]}" for x in rng.values()))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2:] or None)
