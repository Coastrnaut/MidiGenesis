"""Causes of the E64 moves, taken apart on a few songs (group R98; rules in ../lifting-the-e64-marks.md).
python -I causes.py WS_PROGRAM SONG_FOLDER E64_ROWS_JSON WORK_FOLDER SONG...
Per song: the plan's project file, copies of it with one thing changed (overlaps trimmed; roles as a plain MIDI import guesses
them; roles guessed and theme tags removed; all three) and the MIDI files."""
import hashlib, json, os, subprocess, sys

PROGRAM, SONGS, ROWS, WORK = (os.path.abspath(a) for a in sys.argv[1:5])
SEED = "20261203"
MARKED = json.load(open(ROWS, encoding="utf-8"))  # E64's 39 metrics -> their recorded moves


def studio(*args):
    done = subprocess.run([PROGRAM, "studio", *args, "--seed", SEED, "--json"], capture_output=True, encoding="utf-8",
                          stdin=subprocess.DEVNULL, timeout=300, env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
    answer = json.loads(done.stdout)
    if done.returncode or not answer["ok"]:
        raise RuntimeError(f"{args}: exit {done.returncode} {answer.get('error')}")
    return answer


def export(source, folder, kind, *extra):
    os.makedirs(folder, exist_ok=True)
    answer = studio("export", "--input", source, "--format", kind, "--out", folder, *extra)
    return os.path.join(folder, answer["result"]["files"][0]["name"]), answer["warnings"]


def analyse(path):
    answer = studio("analyze", "--all", "--input", path)
    return {m["id"]: m for m in answer["result"]["report"]["metrics"]}, answer["warnings"]


def load(path):
    return json.loads(open(path, "rb").read().split(b"\n", 1)[1])


def save(song, path):
    body = json.dumps(song, ensure_ascii=False).encode()
    head = {"contentSha256": hashlib.sha256(body).hexdigest(), "format": "midigenesis.project", "formatVersion": 1}
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "wb").write(json.dumps(head).encode() + b"\n" + body + b"\n")
    return path


def trim(song):
    """The export's own rule for two notes of one pitch that overlap on a track: the earlier one ends one tick
    before the later; if the later one then starts too early, as when both start together, it starts one tick after that end."""
    count = 0
    for track in song["tracks"]:
        last = {}
        for note in sorted(track["notes"], key=lambda n: (n[1], n[3], n[0])):
            before = last.get(note[3])
            if before and note[1] < before[1] + before[2]:
                end = max(before[1] + 1, min(before[1] + before[2], note[1] - 1))
                before[2] = end - before[1]
                if note[1] <= end:
                    note[1], note[2] = end + 1, max(1, note[1] + note[2] - end - 1)
                count += 1
            last[note[3]] = note
    return count


def moved(a, b):
    return sorted(m for m in set(a) & set(b) if (a[m]["unknown"], None if a[m]["unknown"] else a[m]["value"])
                  != (b[m]["unknown"], None if b[m]["unknown"] else b[m]["value"]))


def show(label, names, expected):
    inside, outside = [m for m in names if m in MARKED], [m for m in names if m not in MARKED]
    print(f"  {label}: {len(inside)} of the 39 moved (E64 recorded {expected}), {len(outside)} others {outside if len(outside) < 6 else ''}")
    return set(inside)


for name in sys.argv[5:]:
    here = os.path.join(WORK, name)
    recorded = {m for m, moves in MARKED.items() if name in [x[0] for x in moves]}
    base, _ = export(os.path.join(SONGS, name + ".mgl"), here + "/project", "mgproj")
    plain, said = export(base, here + "/plain", "mid")
    marks, _ = export(base, here + "/marks", "mid", "--song-marks")
    song = load(base)
    back = load(export(plain, here + "/back", "mgproj")[0])
    notes = lambda s: [[n[1:5] for n in sorted(t["notes"], key=lambda n: (n[1], n[3], n[2]))] for t in s["tracks"]]
    changed = sum(x != y for t, u in zip(notes(song), notes(back)) for x, y in zip(t, u))
    roles = [(t["name"], t["role"], u["role"]) for t, u in zip(song["tracks"], back["tracks"])]
    trimmed, guessed = load(base), load(base)
    overlaps = trim(trimmed)
    for t, (_, _, role) in zip(guessed["tracks"], roles):
        t["role"] = role
    untagged = json.loads(json.dumps(guessed))
    tags = sum(bool(n[7]) for t in untagged["tracks"] for n in t["notes"])
    for t in untagged["tracks"]:
        for n in t["notes"]:
            n[7] = ""
    both = json.loads(json.dumps(untagged)); trim(both)
    pairs = sum(a[3] == b[3] and a[1] <= b[1] < a[1] + a[2] and a is not b for t in song["tracks"] for a in t["notes"] for b in t["notes"])
    print(f"{name}: tracks {len(song['tracks'])}/{len(back['tracks'])}, notes changed in the file {changed}, "
          f"overlaps trimmed {overlaps} (pairs {pairs}), trimmed plan has the file's notes {notes(both) == notes(back)}, theme tags {tags}, "
          f"roles changed {[r for r in roles if r[1] != r[2]]}")
    values = {k: analyse(p) for k, p in {
        "plan": base, "plain": plain, "marks": marks, "trimmed": save(trimmed, here + "/trimmed/song.mgproj"),
        "guessed": save(guessed, here + "/guessed/song.mgproj"), "untagged": save(untagged, here + "/untagged/song.mgproj"), "both": save(both, here + "/both/song.mgproj")}.items()}
    trimmed_marks = analyse(export(here + "/trimmed/song.mgproj", here + "/trimmed-marks", "mid", "--song-marks")[0])
    v = {k: x[0] for k, x in values.items()}
    all_plain = show("plan -> plain file", moved(v["plan"], v["plain"]), len(recorded))
    print("     same metrics as E64 recorded:", all_plain == recorded, "| only now", sorted(all_plain - recorded), "| only then", sorted(recorded - all_plain))
    by_overlap = show("plan -> file with marks (roles kept)", moved(v["plan"], v["marks"]), "-")
    show("trimmed plan -> its file with marks (both kept)", moved(v["trimmed"], trimmed_marks[0]), "-")
    trimmed_only = show("plan -> trimmed plan (notes only)", moved(v["plan"], v["trimmed"]), "-")
    roles_only = show("plan -> plan with guessed roles (roles only)", moved(v["plan"], v["guessed"]), "-")
    tags_too = show("plan -> plan with guessed roles, no theme tags", moved(v["plan"], v["untagged"]), "-")
    print("     notes only = file with marks:", trimmed_only == by_overlap, "| not explained:", sorted(all_plain - trimmed_only - tags_too))
    show("plan with all three changes -> plain file", moved(v["both"], v["plain"]), "-")
    print("     notes:", sorted(trimmed_only)); print("     roles:", sorted(roles_only))
    print("     program said at export:", said, "| at analysis of the plain file:", values["plain"][1])
    json.dump({k: {m: None if x["unknown"] else x["value"] for m, x in a.items()} for k, a in v.items()}, open(here + "/values.json", "w"))
