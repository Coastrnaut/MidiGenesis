"""Trial of the draft entry's comparison on made songs (group R98; development material, never usable in the entry).
python -I new_songs.py WS_PROGRAM GENERATOR E64_ROWS_JSON WORK_FOLDER
Two kinds: 3 songs from the offline generator, 3 songs written at random by this script. Compared: the song as a MIDI file can carry it
(overlaps trimmed here, not by the program) against the file with marks; and against the plain file, which shows the metrics at risk."""
import importlib.util, json, os, random, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
program, generator, rows, work = (os.path.abspath(a) for a in sys.argv[1:5])
sys.argv = ["causes.py", program, work, rows, work]  # no song names: only the functions are used
spec = importlib.util.spec_from_file_location("causes", os.path.join(here, "causes.py"))
c = importlib.util.module_from_spec(spec); spec.loader.exec_module(c)
ROLES = "lead bass chords pad arpeggio piano strings winds brass guitar other".split()


def made(number, model):
    """A song nobody composed: random roles, programs, theme tags, lengths and overlaps, on the frame of `model`."""
    rng, song, next_id = random.Random(f"R98-development-{number}"), json.loads(json.dumps(model)), 1000000
    song["tracks"] = [json.loads(json.dumps(next(t for t in model["tracks"] if t["role"] != "drums"))) for _ in range(5)]
    for i, track in enumerate(song["tracks"]):
        track.update(name=f"PART{i}", role=rng.choice(ROLES), channel=i, program=rng.randrange(128), notes=[])
        track["id"] = next_id = next_id + 1
        start, tag = 0, rng.random() < 0.3
        while start < 16 * 1920:
            next_id += 1
            track["notes"].append([next_id, start, rng.choice([120, 240, 480, 960, 1920]), rng.randrange(40, 90), rng.randrange(40, 120), 0, False, "THEME" if tag else ""])
            start += rng.choice([120, 240, 240, 480, 480, 960])
    song["nextId"] = next_id + 1
    return song


totals = {"at risk": {}, "moved": {}}
for number in range(1, 7):
    folder = os.path.join(work, f"dev-{number}")
    os.makedirs(folder, exist_ok=True)
    base = os.path.join(folder, "base.mgproj")
    if number <= 3:
        done = subprocess.run([generator, "generate", "--prompt", ["a slow sad waltz for strings", "fast rock with guitars", "calm piano and flute"][number - 1],
                               "--seed", str(980000 + number), "--out", folder + "/song.mid", "--project", base], capture_output=True, encoding="utf-8", stdin=subprocess.DEVNULL, timeout=300)
        if done.returncode:
            print(number, "generator exit", done.returncode, done.stdout[-300:], done.stderr[-300:]); continue
        model = model if number > 1 else c.load(base)
    else:
        c.save(made(number, model), base)
    first = c.export(base, folder + "/first", "mgproj")[0]  # the program's own reading of the song
    song = c.load(first)
    trimmed = json.loads(json.dumps(song)); overlaps = c.trim(trimmed)
    carried = c.save(trimmed, folder + "/carried/song.mgproj")
    marks = c.export(first, folder + "/marks", "mid", "--song-marks")[0]
    plain = c.export(first, folder + "/plain", "mid")[0]
    back = c.load(c.export(marks, folder + "/back", "mgproj")[0])
    notes = lambda s: [[n[1:5] for n in sorted(t["notes"], key=lambda n: (n[1], n[3], n[2]))] for t in s["tracks"]]
    a, b, p, whole = (c.analyse(x)[0] for x in (carried, marks, plain, first))
    risk = [m for m in c.moved(whole, p) if m in c.MARKED]
    moves = [m for m in c.moved(a, b) if m in c.MARKED]
    unknown = [m for m in c.MARKED if a[m]["unknown"] and b[m]["unknown"]]
    print(f"dev-{number}: tracks {len(song['tracks'])}/{len(back['tracks'])}, overlaps {overlaps}, same notes {notes(trimmed) == notes(back)}, "
          f"roles kept {[t['role'] for t in song['tracks']] == [t['role'] for t in back['tracks']]}, at risk {len(risk)}, moved {moves}, no value {len(unknown)}")
    for m in risk: totals["at risk"][m] = totals["at risk"].get(m, 0) + 1
print("at risk in at least one of the songs:", len(totals["at risk"]), "of 39; never:", sorted(set(c.MARKED) - set(totals["at risk"])))
