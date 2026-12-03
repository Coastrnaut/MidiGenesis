"""MG-616 helper: apply sets of REGISTER substitutions to a corpus song, then report lint findings, gate, collisions
(docs/lab/songs2/collide.py) and lead spans. Usage: python -I collsweep.py CLI SONG.mgl 'OLD=>NEW|OLD=>NEW' [...]"""
import json, os, subprocess, sys, tempfile
cli, song = sys.argv[1:3]
here = os.path.dirname(os.path.abspath(__file__))
collide = os.path.join(here, "..", "..", "..", "docs", "lab", "songs2", "collide.py")
base = open(song, encoding="utf-8").read()
d = tempfile.mkdtemp(prefix="mg616c-")
for spec in sys.argv[3:]:
    t = base
    for sub in spec.split("|"):
        old, new = sub.split("=>")
        assert old in t, old
        t = t.replace(old, new)
    path = os.path.join(d, "s.mgl"); open(path, "w", encoding="utf-8", newline="\n").write(t)
    lint = subprocess.run([cli, "mgl", "validate", path, "--lint"], capture_output=True, text=True).stdout.strip().splitlines()[-1]
    pj = os.path.join(d, "s.mgproj")
    c = subprocess.run([cli, "mgl", "compile", path, "--seed", "1", "--out", os.path.join(d, "s.mid"), "--project", pj], capture_output=True, text=True)
    if c.returncode: print(spec, "COMPILE FAIL", c.stdout[-150:]); continue
    gate = json.loads(subprocess.run([cli, "analyze", pj], capture_output=True, text=True).stdout)["hardGatePassed"]
    col = subprocess.run([sys.executable, "-I", collide, pj], capture_output=True, text=True).stdout.splitlines()[0]
    print(spec, "|", lint.split(" ", 2)[-1], "| gate", gate, "|", col)
