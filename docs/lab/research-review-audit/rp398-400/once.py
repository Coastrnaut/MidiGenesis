"""RP-398: is an edit stored exactly once? Each check compares notes, and each has a planted fault that it must report."""
import collections, json, re, sys, time
from common import WORK, fresh, midi, run, song, start, write_project

WS = "midigenesis_ws.exe"
ADD = [{"op": "add", "track": 1, "start": 240, "duration": 240, "pitch": 72, "velocity": 88}]
UP = [{"op": "move", "notes": [11], "delta_pitch": 1}]
CHORUS = [{"op": "add", "track": 1, "start": 7920, "duration": 240, "pitch": 74, "velocity": 88}]
results = []


def edits(folder, name, operations):
    path = folder / (name + ".json")
    path.write_text(json.dumps(operations))
    return path


def new_song(name, **changes):
    folder = fresh(name)
    write_project(folder / "a.mgproj", song(**changes))
    code, text = run(WS, "import", folder / "a.mgproj", "--into", folder / "s", "--format", "mgproj")
    assert code == 0, text
    return folder


def head(folder, branch="main"):
    return json.loads(run(WS, "studio", "snapshot", "--project", folder / "s", "--branch", branch, "--json")[1])["revision"]


def versions(folder, branch="main"):
    text = run(WS, "studio", "history", "list", "--project", folder / "s", "--branch", branch, "--json")[1]
    return len(json.loads(text)["result"]["revisions"])


def notes(folder, branch="main"):
    out = folder / "read.mid"
    code, text = run(WS, "export", folder / "s", "--out", out, "--branch", branch, "--overwrite")
    assert code == 0, text
    return midi(out)[0]


def apply(folder, path, base, branch="main"):
    return run(WS, "studio", "edit", "apply", "--project", folder / "s", "--branch", branch, "--ops", path, "--base-revision", base)


def change(before, after):
    """Notes gone and notes new, as short text."""
    return "gone %s new %s" % (sorted((before - after).elements()), sorted((after - before).elements()))


def report(name, wanted, found, seen=""):
    results.append((name, wanted == found))
    print("%s  %s\n    wanted %s\n    found  %s\n    shown  %s" % ("pass" if wanted == found else "FAIL", name, wanted, found, seen.strip()[:420]))


ADDED = (1, 240, 240, 72, 88)
RAISED = "gone [(1, 960, 480, 61, 80)] new [(1, 240, 240, 72, 88), (1, 960, 480, 62, 80)]"

# A1: the same edit twice
for planted in (False, True):
    f = new_song("a1")
    before, base, path = notes(f), head(f), edits(f, "both", ADD + UP)
    first = apply(f, path, base)
    second = apply(f, path, head(f) if planted else base)
    report("A1 same edit twice" + (" PLANTED new base" if planted else ""), (0, 7, 3, RAISED),
           (first[0], second[0], versions(f), change(before, notes(f))), second[1])

# A2: two edits on one base
for planted in (False, True):
    f = new_song("a2")
    before, base = notes(f), head(f)
    first = apply(f, edits(f, "up", UP), base)
    second = apply(f, edits(f, "add", ADD), base)
    after = notes(f)
    if planted:
        after = after - collections.Counter([(1, 960, 480, 62, 80)])
    report("A2 two edits, one base" + (" PLANTED first edit lost" if planted else ""),
           (0, 7, 3, "gone [(1, 960, 480, 61, 80)] new [(1, 960, 480, 62, 80)]"),
           (first[0], second[0], versions(f), change(before, after)), second[1])

# A3: the process is stopped during the edit
many = [{"op": "add", "track": 1, "start": 240 + 30 * i, "duration": 20, "pitch": 72 + i % 12, "velocity": 88} for i in range(500)]
f = new_song("a3")
path, base, begin = edits(f, "many", many), head(f), time.perf_counter()
assert apply(f, path, base)[0] == 0
usual = time.perf_counter() - begin
print("    A3 an undisturbed edit takes %.0f ms" % (1000 * usual))
seen, messages = collections.Counter(), collections.Counter()
for step in range(0 if "short" in sys.argv else 80):  # 20 stops in the first half of the edit, 60 around its end
    f = new_song("a3")
    before, base, path = notes(f), head(f), edits(f, "many", many)
    p = start(WS, "studio", "edit", "apply", "--project", f / "s", "--ops", path, "--base-revision", base)
    time.sleep(usual * (step / 40 if step < 20 else 0.5 + (step - 20) / 75))
    finished = p.poll() is not None
    p.kill()
    p.communicate()
    stored = sum((notes(f) - before).values())
    count = versions(f)
    again = apply(f, path, base)
    end = sum((notes(f) - before).values())
    seen[("finished" if finished else "stopped", "stored %d" % stored, "versions %d" % count, "sent again: exit %d" % again[0], "at the end %d" % end, "versions %d" % versions(f))] += 1
    if again[0]:
        messages[again[1].split("head is")[0][:60]] += 1
for row, n in sorted(seen.items()):
    print("    A3", n, "times:", *row, sep="  ")
good = {(0, 2, 0, 500, 3), (500, 3, 7, 500, 3)}
rows = {(int(r[1].split()[1]), int(r[2].split()[1]), int(r[3].split()[-1]), int(r[4].split()[-1]), int(r[5].split()[1])) for r in seen}
report("A3 stopped process", [], sorted(rows - good), str(dict(messages)))
f = new_song("a3")  # planted: after the stop the edit is sent again on the new base, although it was stored
before, path = notes(f), edits(f, "many", many)
apply(f, path, head(f))
again = apply(f, path, head(f))
report("A3 stopped process PLANTED stored twice", [], sorted({(500, 3, again[0], sum((notes(f) - before).values()), versions(f))} - good))

# A4: a refused edit in a locked section, then a valid one
for planted in (False, True):
    f = new_song("a4")
    before = notes(f)
    lock = run(WS, "studio", "lock", "add", "--project", f / "s", "--kind", "section", "--section", "verse", "--base-revision", head(f))
    base = head(f)
    refused = apply(f, edits(f, "verse", ADD), base)
    valid = (0, "") if planted else apply(f, edits(f, "chorus", CHORUS), base)
    report("A4 refused, then valid" + (" PLANTED valid edit dropped" if planted else ""),
           (0, 7, 0, 4, "gone [] new [(1, 7920, 240, 74, 88)]"),
           (lock[0], refused[0], valid[0], versions(f), change(before, notes(f))), lock[1] + refused[1])

# A4b: the same as one script; what happens to the valid request after the refused one?
for mode in ([], ["--atomic"]):
    f = new_song("a4b")
    before = notes(f)
    a, b = edits(f, "verse", ADD), edits(f, "chorus", CHORUS)
    lines = [{"command": "snapshot"},
             {"command": "lock add", "params": {"kind": "section", "section": "verse"}, "base_revision": {"$ref": "1.revision"}},
             {"command": "edit apply", "params": {"ops": str(a)}, "base_revision": {"$ref": "2.revision"}},
             {"command": "edit apply", "params": {"ops": str(b)}, "base_revision": {"$ref": "2.revision"}}]
    script = f / "steps.jsonl"
    script.write_text("\n".join(map(json.dumps, lines)) + "\n")
    code, text = run(WS, "studio", "run", "--script", script, "--transcript", f / "t.jsonl", *mode, "--project", f / "s")
    print("    A4b script", mode, "exit", code, "versions", versions(f), change(before, notes(f)), "\n    shown ", text.strip()[:900])
    print("    transcript:", [(x.get("line"), x.get("ok"), x.get("exit_code")) for x in map(json.loads, (f / "t.jsonl").read_text().splitlines())]
          if (f / "t.jsonl").exists() else "none")

# A5: two branches
for case, right, wanted in (("same note", [{"op": "move", "notes": [11], "delta_pitch": 3}], (7, "ws.merge.conflicts", "gone [(1, 960, 480, 61, 80)] new [(1, 960, 480, 62, 80)]")),
                            ("same note PLANTED no second edit", None, (7, "ws.merge.conflicts", "gone [(1, 960, 480, 61, 80)] new [(1, 960, 480, 62, 80)]")),
                            ("other note", CHORUS, (0, "", "gone [(1, 960, 480, 61, 80)] new [(1, 960, 480, 62, 80), (1, 7920, 240, 74, 88)]")),
                            ("other note PLANTED alt edit missing", None, (0, "", "gone [(1, 960, 480, 61, 80)] new [(1, 960, 480, 62, 80), (1, 7920, 240, 74, 88)]"))):
    f = new_song("a5")
    before = notes(f)
    assert run(WS, "studio", "branch", "create", "--project", f / "s", "--name", "alt")[0] == 0
    assert apply(f, edits(f, "left", UP), head(f))[0] == 0
    if right:
        assert apply(f, edits(f, "right", right), head(f, "alt"), "alt")[0] == 0
    code, text = run(WS, "studio", "branch", "merge", "--project", f / "s", "--from", "alt", "--branch", "main", "--base-revision", head(f))
    report("A5 merge, " + case, wanted, (code, "".join(re.findall(r"error: (ws[.a-z_]+)", text)), change(before, notes(f))), text)
    if case == "same note":
        print("    with --json:", run(WS, "studio", "branch", "merge", "--project", f / "s", "--from", "alt", "--branch", "main",
                                      "--base-revision", head(f), "--json")[1][:1800])
    if case == "other note":
        count = versions(f)
        code, text = run(WS, "studio", "branch", "merge", "--project", f / "s", "--from", "alt", "--branch", "main", "--base-revision", head(f))
        report("A5 the same merge again", (7, count), (code, versions(f)), text)

# A6: two processes at once
seen = collections.Counter()
for step in range(2 if "short" in sys.argv else 20):
    f = new_song("a6")
    before, base = notes(f), head(f)
    a, b = edits(f, "up", UP), edits(f, "add", ADD)
    pair = [start(WS, "studio", "edit", "apply", "--project", f / "s", "--ops", x, "--base-revision", base) for x in (a, b)]
    texts = [p.communicate(timeout=60)[1].decode() for p in pair]
    after = notes(f)
    changed = sum((after - before).values())
    seen[(tuple(sorted(p.returncode for p in pair)), "versions %d" % versions(f), "new notes %d" % changed,
          tuple(sorted(t.split(":")[1].strip() for t in texts if t)))] += 1
for row, n in sorted(seen.items()):
    print("    A6", n, "times:", *row, sep="  ")
report("A6 two processes at once", {((0, 7), "versions 3", "new notes 1")}, {r[:3] for r in seen})

# A8: a file from a music program is taken in twice, and an old file after an edit by hand
f = new_song("a7")
before = notes(f)
(f / "old.mid").write_bytes((f / "read.mid").read_bytes())
first = run(WS, "reimport", f / "s", f / "old.mid")
count = versions(f)
second = run(WS, "reimport", f / "s", f / "old.mid")
print("    A8 same file twice: exits", first[0], second[0], "versions", count, versions(f), "\n    shown ", first[1].strip()[:700], "\n    then ", second[1].strip()[:700])
assert apply(f, edits(f, "up", UP), head(f))[0] == 0
edited = notes(f)
third = run(WS, "reimport", f / "s", f / "old.mid")
print("    A8 old file after an edit: exit", third[0], "versions", versions(f), change(edited, notes(f)), "\n    shown ", third[1].strip()[:900])

undone = sum((edited - notes(f)).values())
for planted in (False, True):
    text = third[1] + (" 1 later edit is undone" if planted else "")
    report("A8 the text says that an edit is undone" + (" PLANTED sentence added: must turn to pass" if planted else ""), (1, True),
           (undone, bool(re.search("undone|undo|taken back|revert", text))), text)

print("\n".join("%s %s" % ("pass" if ok else "FAIL", name) for name, ok in results))
