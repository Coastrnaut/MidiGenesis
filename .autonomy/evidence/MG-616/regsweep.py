"""MG-616 helper: for one corpus song and one accompaniment track, try candidate REGISTERs; for each, report the lint
finding count, the track's compiled pitch range and whether the track's notes equal those of a reference compile.
Usage: python -I regsweep.py CLI SONG.mgl REF.mgproj TRACK REG [REG ...]
REG is LOW..HIGH; the track line must contain no REGISTER yet (it is inserted after ROLE x)."""
import json, os, re, subprocess, sys, tempfile


def notes(proj, name):
    p = json.loads(open(proj, encoding="utf-8").read().split("\n", 1)[1])
    for t in p["tracks"]:
        if t["name"] == name:
            return [n[1:5] for n in t["notes"]]
    return None


cli, song, ref, track = sys.argv[1:5]
text = open(song, encoding="utf-8").read()
want = notes(ref, track)
d = tempfile.mkdtemp(prefix="mg616-")
for reg in sys.argv[5:]:
    t2 = re.sub(r"(TRACK " + track + r" \{[^}\n]*?ROLE \w+)", r"\1; REGISTER " + reg, text, count=1)
    path = os.path.join(d, "s.mgl")
    open(path, "w", encoding="utf-8", newline="\n").write(t2)
    lint = subprocess.run([cli, "mgl", "validate", path, "--lint"], capture_output=True, text=True).stdout
    finds = [l.split(": ", 2)[-1][:90] for l in lint.splitlines() if (" warning lint." in l or " error lint.") and "lint.theme" not in l]
    c = subprocess.run([cli, "mgl", "compile", path, "--seed", "1", "--out", os.path.join(d, "s.mid"), "--project", os.path.join(d, "s.mgproj")],
                       capture_output=True, text=True)
    if c.returncode:
        print(reg, "COMPILE FAIL", (c.stdout + c.stderr).strip()[-120:]); continue
    got = notes(os.path.join(d, "s.mgproj"), track)
    ps = [n[2] for n in got]
    print(reg, "nontheme_findings", len(finds), finds[:2], "range", (min(ps), max(ps)), "distinct", len(set(ps)), "same_as_ref", got == want)
