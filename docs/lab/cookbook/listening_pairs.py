"""Render 10 blind A/B listening pairs. Same preset and seed per pair; only one role's engine differs.
Writes .mid + .wav named pairNN_A / pairNN_B, a listening sheet without the key, and key.json separately.
Every song is also kept in out/experiments/cookbook-listening-pairs/<run-utc>/songs/ (RP-185); that folder's index
names the engines (the answer key), so it is never the listening folder."""
import json, os, random, subprocess, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from keep_songs import Songs  # noqa: E402

B = r"C:/GIT/MidiGenesis/build/windows-msvc/Release/midigenesis.exe"
OUT = sys.argv[1]
SEED = 1
# (preset, role, engine_x, engine_y, why)  None = preset default
PAIRS = [
    ("downtempo", "lead", "af_sonata", None, "top-ranked lead vs preset default"),
    ("boom_bap", "lead", "contour_flat", "antecedent_consequent", "top-ranked (suspected flat) vs a motif-rich phrase engine"),
    ("synthwave", "lead", "motif_interpolation", None, "top-ranked lead vs default (largest gain, +0.19)"),
    ("piano_solo", "lead", "phrase_compound_period", None, "top-ranked lead vs default (+0.18)"),
    ("jazz", "lead", "search_cadence_target", None, "top-ranked lead vs default (+0.12)"),
    ("singer_songwriter", "lead", "motif_interval_contraction", "thue_morse_rhythm", "top-ranked vs bottom-ranked lead"),
    ("progressive_trance", "lead", "lsys_dragon_turns", "phrase_sentence", "metric-gaming check: winner under 'more is better' vs winner under target bands"),
    ("classical", "lead", "motif_interval_contraction", None, "top-ranked lead vs default"),
    ("ambient", "bass", "bass_pedal", "bi_chromatic_walk", "top vs bottom bass"),
    ("synthwave", "drums", "drums_four_on_floor", "drums_ambient_pulse", "top vs bottom drums (metrics barely separate drums)"),
]


def gen(preset, role, engine, stem, songs):
    mid, proj, wav = stem + ".mid", stem + ".mgproj", stem + ".wav"
    args = ["generate", "--preset", preset, "--seed", str(SEED), "--out", mid, "--project", proj]
    if engine:
        args += ["--strategy", f"{role}={engine}"]
    g = subprocess.run([B] + args, capture_output=True, text=True)
    if g.returncode:
        raise SystemExit(f"generate failed {preset} {engine}: {g.stderr or g.stdout}")
    r = subprocess.run([B, "render", proj, "--out", wav], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"render failed {stem}: {r.stderr or r.stdout}")
    songs.keep(mid, "pairs", os.path.basename(stem), SEED, command=" ".join(a for a in args if not a.endswith((".mid", ".mgproj"))), sources=[proj])
    os.remove(proj)  # the kept copy above has it
    return g.stdout.splitlines()[0].split("bars=")[1], r.stdout.strip().split("seconds=")[1].split()[0]


def main():
    os.makedirs(OUT, exist_ok=True)
    rng = random.Random(20261202)
    songs = Songs("cookbook-listening-pairs")
    key, sheet = [], []
    for i, (preset, role, x, y, why) in enumerate(PAIRS, 1):
        a, b = (x, y) if rng.random() < 0.5 else (y, x)
        info = {}
        for lab, eng in (("A", a), ("B", b)):
            info[lab] = gen(preset, role, eng, os.path.join(OUT, f"pair{i:02d}_{lab}"), songs)
        key.append({"pair": i, "preset": preset, "role": role, "A": a or "(preset default)", "B": b or "(preset default)",
                    "ranked_higher": "A" if a == x else "B", "why": why})
        sheet.append(f"| {i:02d} | {preset} | {role} | {info['A'][1]} s | | | |")
    json.dump(key, open(os.path.join(OUT, "key.json"), "w"), indent=1)
    open(os.path.join(OUT, "sheet_rows.md"), "w").write("\n".join(sheet))
    print("ok", len(key))


if __name__ == "__main__":
    main()
