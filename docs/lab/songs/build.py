"""Lab: AI-authored MGL songs, two versions per brief.
H = melody written by the AI as THEMEs whose length equals the harmony loop and whose strong beats sit on chord tones.
E = the same plan with the melody given to the top cookbook lead engine (with a REGISTER).
Writes NAME_H.mgl / NAME_E.mgl here, compiles seeds 1-3 into OUT, analyzes and fit-checks; prints a summary.
Every compiled song is also kept in out/experiments/lab-songs/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py).
Usage: python -I build.py OUT_DIR"""
import json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
B = os.path.join(HERE, "..", "..", "..", "build", "windows-msvc", "Release", "midigenesis.exe")
sys.path.insert(0, os.path.join(HERE, ".."))
from keep_songs import Songs, command_of  # noqa: E402
SEEDS = [1, 2, 3]

SONGS = {
"lofi_window_seat": dict(brief="lofi hip-hop study beat, mellow jazzy keys, laid-back drums", head='''MGL 1
COMPOSITION "Window Seat"
KEY F_MAJOR
TEMPO 78
METER 4/4
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.25; HARMONY home }
SECTION A1 16 BARS { TYPE VERSE; ENERGY 0.45; HARMONY home }
SECTION B1 8 BARS { TYPE CHORUS; ENERGY 0.55; HARMONY lift }
SECTION A2 16 BARS { TYPE VERSE; ENERGY 0.5; HARMONY home }
SECTION B2 8 BARS { TYPE CHORUS; ENERGY 0.6; HARMONY lift }
SECTION OUTRO 4 BARS { TYPE OUTRO; ENERGY 0.25; HARMONY home }
HARMONY home { Fmaj7 | Em7 A7 | Dm7 | Cm7 F7 }
HARMONY lift { Bbmaj7 | Am7 | Gm7 | C7 }''', themes='''THEME HOME_TUNE { MOTIF C5 Bb4 A4 A4 G4 E4 B4 C#5 D5 E5 D5 C#5 D5 C5 A4 G4 F4 G4 Bb4 C5 A4 R; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4. 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }
THEME LIFT_TUNE { MOTIF F5 Eb5 D5 D5 C5 Bb4 C5 B4 A4 G4 A4 B4 Bb4 C5 D5 F5 E5 D5 C5 D5 E5 G5 R; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }''',
 accomp='''TRACK DRUMS { ENGINE pc_brush_accents; ROLE DRUMS; IN INTRO { MUTE } }
TRACK BASS { ENGINE tresillo_bass; ROLE BASS; REGISTER F1..F3; PROGRAM 33 }
TRACK KEYS { ENGINE gv_ghost_variation; ROLE PIANO; PROGRAM 4 }''',
 h='''TRACK LEAD_A { ROLE LEAD; THEME HOME_TUNE; SECTIONS A1, A2; PROGRAM 11 }
TRACK LEAD_B { ROLE LEAD; THEME LIFT_TUNE; SECTIONS B1, B2; PROGRAM 11 }''',
 e='''TRACK LEAD { ENGINE antecedent_consequent; ROLE LEAD; REGISTER C4..C6; SECTIONS A1, B1, A2, B2; PROGRAM 11 }''',
 weights=None),

"pop_paper_planes": dict(brief="upbeat pop song with a catchy chorus", head='''MGL 1
COMPOSITION "Paper Planes"
KEY C_MAJOR
TEMPO 116
METER 4/4
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.3; HARMONY verse }
SECTION VERSE1 16 BARS { TYPE VERSE; ENERGY 0.45; HARMONY verse }
SECTION PRE1 4 BARS { TYPE BUILD; ENERGY 0.6; HARMONY pre }
SECTION CHORUS1 16 BARS { TYPE CHORUS; ENERGY 0.8; HARMONY chorus }
SECTION VERSE2 16 BARS { TYPE VERSE; ENERGY 0.5; HARMONY verse }
SECTION PRE2 4 BARS { TYPE BUILD; ENERGY 0.65; HARMONY pre }
SECTION CHORUS2 16 BARS { TYPE CHORUS; ENERGY 0.85; HARMONY chorus }
SECTION BRIDGE 8 BARS { TYPE BRIDGE; ENERGY 0.55; HARMONY bridge }
SECTION CHORUS3 16 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY chorus }
SECTION OUTRO 4 BARS { TYPE OUTRO; ENERGY 0.3; HARMONY chorus }
HARMONY verse { C | G | Am | F }
HARMONY pre { Dm | Em | F | G7 }
HARMONY chorus { F | G | C | Am }
HARMONY bridge { Am | F | C | G }''', themes='''THEME VERSE_TUNE { MOTIF E4 E4 F4 E4 G4 R D4 D4 E4 D4 B3 R C4 C4 D4 E4 E4 D4 C4 C4 D4 E4 F4; RHYTHM 1/8 1/8 1/8 1/8 1/4 1/4 1/8 1/8 1/8 1/8 1/4 1/4 1/8 1/8 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/2 }
THEME PRE_TUNE { MOTIF F4 E4 F4 A4 G4 F4 G4 A4 G4 B4 A4 B4 C5 B4 C5 A4 B4 C5 D5 E5 F5; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 1/2 }
THEME HOOK { MOTIF A4 C5 C5 A4 G4 A4 B4 D5 D5 B4 A4 B4 C5 D5 E5 G5 F5 E5 E5 D5 C5 A4 R; RHYTHM 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }''',
 accomp='''TRACK DRUMS { ENGINE drums_broken_beat; ROLE DRUMS; IN INTRO { MUTE }; IN CHORUS1 { ENGINE drums_rock }; IN CHORUS2 { ENGINE drums_rock }; IN CHORUS3 { ENGINE drums_rock } }
TRACK BASS { ENGINE bi_contrary_to_lead; ROLE BASS; REGISTER C2..E3; PROGRAM 33 }
TRACK KEYS { ENGINE comp_broken; ROLE PIANO; PROGRAM 0 }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; SECTIONS CHORUS1, CHORUS2, BRIDGE, CHORUS3; PROGRAM 89 }''',
 h='''TRACK VOX_VERSE { ROLE LEAD; THEME VERSE_TUNE; SECTIONS VERSE1, VERSE2; PROGRAM 80 }
TRACK VOX_PRE { ROLE LEAD; THEME PRE_TUNE; SECTIONS PRE1, PRE2; PROGRAM 80 }
TRACK VOX_HOOK { ROLE LEAD; THEME HOOK; SECTIONS CHORUS1, CHORUS2, CHORUS3; PROGRAM 80 }
TRACK BRIDGE_LEAD { ENGINE motif_interval_contraction; ROLE LEAD; REGISTER C4..C6; SECTIONS BRIDGE; PROGRAM 80 }''',
 e='''TRACK LEAD { ENGINE motif_interval_contraction; ROLE LEAD; REGISTER C4..C6; SECTIONS VERSE1, PRE1, CHORUS1, VERSE2, PRE2, CHORUS2, BRIDGE, CHORUS3; PROGRAM 80 }''',
 weights=None),

"synthwave_night_drive": dict(brief="synthwave night drive, pulsing octave bass, big chorus lead", head='''MGL 1
COMPOSITION "Night Drive"
KEY A_MINOR
TEMPO 100
METER 4/4
SECTION INTRO 8 BARS { TYPE INTRO; ENERGY 0.3; HARMONY verse }
SECTION VERSE1 16 BARS { TYPE VERSE; ENERGY 0.5; HARMONY verse }
SECTION CHORUS1 16 BARS { TYPE CHORUS; ENERGY 0.85; HARMONY chorus }
SECTION VERSE2 16 BARS { TYPE VERSE; ENERGY 0.55; HARMONY verse }
SECTION CHORUS2 16 BARS { TYPE CHORUS; ENERGY 0.9; HARMONY chorus }
SECTION OUTRO 8 BARS { TYPE OUTRO; ENERGY 0.3; HARMONY verse }
HARMONY verse { Am | F | C | G }
HARMONY chorus { F | G | Em | Am }''', themes='''THEME VERSE_TUNE { MOTIF E5 D5 C5 B4 A4 A4 G4 F4 A4 G4 A4 C5 E5 D5 R; RHYTHM 1/4. 1/8 1/4 1/8 1/8 1/4. 1/8 1/4 1/4 1/4. 1/8 1/4 1/4 1/2. 1/4 }
THEME HOOK { MOTIF C5 D5 E5 F5 D5 E5 F5 G5 E5 G5 A5 B5 A5 R; RHYTHM 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/4 1/8 1/8 1/2 1/2. 1/4 }''',
 accomp='''TRACK DRUMS { ENGINE drums_four_on_floor; ROLE DRUMS; IN INTRO { MUTE } }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; PROGRAM 38 }
TRACK ARP { ENGINE arp_evolving; ROLE ARPEGGIO; REGISTER A5..A6; PROGRAM 81 }
TRACK CHORDS { ENGINE comp_ostinato; ROLE CHORDS; REGISTER C3..G4; SECTIONS CHORUS1, CHORUS2; PROGRAM 90 }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4; PROGRAM 89 }''',
 h='''TRACK LEAD_V { ROLE LEAD; THEME VERSE_TUNE; SECTIONS VERSE1, VERSE2; PROGRAM 81 }
TRACK LEAD_C { ROLE LEAD; THEME HOOK; SECTIONS CHORUS1, CHORUS2; PROGRAM 81 }''',
 e='''TRACK LEAD { ENGINE motif_interpolation; ROLE LEAD; REGISTER C4..C6; SECTIONS VERSE1, CHORUS1, VERSE2, CHORUS2; PROGRAM 81 }''',
 weights="synthwave"),

"folk_hill_road": dict(brief="gentle folk waltz in 3/4 with a singable fiddle tune", head='''MGL 1
COMPOSITION "Hill Road"
KEY G_MAJOR
TEMPO 108
METER 3/4
SECTION A1 16 BARS { TYPE VERSE; ENERGY 0.45; HARMONY tune_a }
SECTION B1 16 BARS { TYPE CHORUS; ENERGY 0.6; HARMONY tune_b }
SECTION A2 16 BARS { TYPE VERSE; ENERGY 0.5; HARMONY tune_a }
SECTION B2 16 BARS { TYPE CHORUS; ENERGY 0.65; HARMONY tune_b }
HARMONY tune_a { G | C | D | G | Em | C | D | G }
HARMONY tune_b { C | G | Am | D | C | G | D | G }''', themes='''THEME TUNE_A { MOTIF D5 C5 B4 C5 D5 D5 E5 F#5 G5 G5 F#5 E5 E5 D5 C5 A4 B4 C5 B4; RHYTHM 1/4 1/4 1/4 1/2 1/4 1/4 1/4 1/4 1/2. 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/2. }
THEME TUNE_B { MOTIF E5 D5 C5 B4 D5 C5 B4 A4 F#4 A4 G4 A4 B4 D5 B4 A4 G4 F#4 G4; RHYTHM 1/4. 1/8 1/4 1/2 1/4 1/2 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/2 1/4 1/4 1/4 1/4 1/2. }''',
 accomp='''TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3; PROGRAM 32 }
TRACK GUITAR { ENGINE at_waltz; ROLE PIANO; PROGRAM 24 }
TRACK DRUMS { ENGINE pc_brush_accents; ROLE DRUMS; SECTIONS B1, B2 }''',
 h='''TRACK FIDDLE_A { ROLE LEAD; THEME TUNE_A; SECTIONS A1, A2; PROGRAM 40 }
TRACK FIDDLE_B { ROLE LEAD; THEME TUNE_B; SECTIONS B1, B2; PROGRAM 40 }''',
 e='''TRACK FIDDLE { ENGINE motif_interval_contraction; ROLE LEAD; REGISTER D4..D6; PROGRAM 40 }''',
 weights=None),
}

KEY_METRICS = ["melody.motif_recurrence", "melody.stepwise_ratio", "melody.interval_entropy", "melody.range_usage",
               "longform.theme_recurrence", "arrangement.register_collisions", "harmony.chord_tone_ratio",
               "arrangement.section_contrast"]


def run(args):
    return subprocess.run([B] + args, capture_output=True, text=True)


def main(out):
    os.makedirs(out, exist_ok=True)
    songs = Songs("lab-songs")
    summary = {}
    for name, s in SONGS.items():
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
                    print(name, ver, seed, "COMPILE FAILED", c.stdout[-300:], c.stderr[-300:]); continue
                songs.keep(mid, ver, name, seed, command=command_of(c.args), sources=[path, proj])
                a = json.loads(run(["analyze", proj] + (["--weights", s["weights"]] if s["weights"] else [])).stdout)
                f = json.loads(subprocess.run([sys.executable, "-I", os.path.join(HERE, "fit.py"), proj], capture_output=True, text=True).stdout)
                leads = {k: x for k, x in f.items() if x["role"] == "lead"}
                runs.append({"seed": seed, "gate": a["hardGatePassed"], "composite": (a.get("composite") or {}).get("score"),
                             "metrics": {m: a["metrics"][m].get("value") for m in KEY_METRICS if m in a["metrics"]},
                             "lead_fit": leads})
            summary[f"{name}_{ver}"] = runs
    json.dump(summary, open(os.path.join(out, "summary.json"), "w"), indent=1)
    for k, runs in summary.items():
        if not runs:
            continue
        def avg(f):
            xs = [f(r) for r in runs if f(r) is not None]
            return sum(xs) / len(xs) if xs else float("nan")
        sbc = avg(lambda r: sum((x["strong_beat_chord_tones"] or 0) * x["notes"] for x in r["lead_fit"].values()) / max(1, sum(x["notes"] for x in r["lead_fit"].values())))
        rng = runs[0]["lead_fit"]
        print(f"{k:28s} gate={all(r['gate'] for r in runs)} " + " ".join(f"{m.split('.')[1][:12]}={avg(lambda r, m=m: r['metrics'].get(m)):.2f}" for m in KEY_METRICS)
              + f" lead_strong_ct={sbc:.2f} lead_range=" + ",".join(f"{x['range'][0]}-{x['range'][1]}" for x in rng.values()))


if __name__ == "__main__":
    main(sys.argv[1])
