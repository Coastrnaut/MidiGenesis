"""MG-637: SHA-256 of the compiled MIDI of every MGL plan in the repo fixtures, samples and model examples.

Usage: python -I score_hashes.py <midigenesis.exe> <repo root> <out.txt>
Corpus plans use their manifest seed; other plans the CLI default seed. Plans that do not compile are listed as
"compile-failed" (some fixtures are negative cases on purpose).
"""
import hashlib, json, os, re, subprocess, sys, tempfile

exe, root, out = sys.argv[1], sys.argv[2], sys.argv[3]
corpus = json.load(open(os.path.join(root, "tests/fixtures/mgl/corpus/corpus.json"), encoding="utf-8"))
seeds = {"tests/fixtures/mgl/corpus/" + e["file"]: e["seed"] for e in corpus["entries"]}
plans = []
for base in ("tests/fixtures", "docs/samples"):
    for d, _, fs in os.walk(os.path.join(root, base)):
        for f in fs:
            if f.endswith(".mgl"):
                plans.append(os.path.relpath(os.path.join(d, f), root).replace("\\", "/"))
plans.sort()
tmp = tempfile.mkdtemp(prefix="mg637-")
ex = subprocess.run([exe, "mgl", "examples"], capture_output=True, text=True, encoding="utf-8").stdout
for i, (name, body) in enumerate(re.findall(r"### (\S+)\n.*?```mgl\n(.*?)```", ex, re.S)):
    p = os.path.join(tmp, "example_" + name + ".mgl")
    open(p, "w", encoding="utf-8", newline="\n").write(body)
    plans.append(p)
lines = []
for rel in plans:
    path = rel if os.path.isabs(rel) else os.path.join(root, rel)
    label = "examples/" + os.path.basename(rel) if os.path.isabs(rel) else rel
    mid = os.path.join(tmp, "o.mid")
    if os.path.exists(mid): os.remove(mid)
    cmd = [exe, "mgl", "compile", path, "--out", mid]
    if rel in seeds: cmd += ["--seed", str(seeds[rel])]
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8")
    if r.returncode != 0 or not os.path.exists(mid):
        lines.append(f"{label} compile-failed")
        continue
    lines.append(f"{label} {hashlib.sha256(open(mid, 'rb').read()).hexdigest()}")
open(out, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
print(len(lines), "plans")
