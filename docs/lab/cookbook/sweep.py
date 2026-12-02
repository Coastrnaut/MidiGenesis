"""Engine cookbook sweep: per preset, per role present, every engine serving that role x 3 seeds.
Generates with the Release CLI, analyzes the .mgproj, records metrics. Offline only."""
import json, os, subprocess, sys, tempfile, csv
from concurrent.futures import ThreadPoolExecutor

B = r"C:/GIT/MidiGenesis/build/windows-msvc/Release/midigenesis.exe"
OUT = sys.argv[1]
PRESETS = ["progressive_trance", "techno", "ambient", "synthwave", "classical", "cinematic", "jazz",
           "progressive_rock", "piano_solo", "house", "downtempo", "boom_bap", "singer_songwriter", "funk", "bossa_nova"]
SEEDS = [1, 2, 3]
ROLE_QUERY = {"drums": "drums", "percussion": "drums", "bass": "bass", "chords": "chords", "piano": "piano",
              "pad": "pad", "strings": "strings", "lead": "lead", "arpeggio": "arpeggio", "guitar": "guitar"}


def run(args):
    return subprocess.run([B] + args, capture_output=True, text=True, timeout=120)


def load_proj(path):
    txt = open(path, encoding="utf-8").read().split("\n", 1)[1]
    return json.loads(txt)


def engines_for(role):
    r = run(["strategies", "--role", role])
    return [l.split("\t")[0] for l in r.stdout.splitlines() if "\t" in l]


def one(job):
    preset, role, engine, seed = job
    d = tempfile.mkdtemp(dir=OUT)
    mid, proj = os.path.join(d, "s.mid"), os.path.join(d, "s.mgproj")
    args = ["generate", "--preset", preset, "--seed", str(seed), "--out", mid, "--project", proj]
    if engine:
        args += ["--strategy", f"{role}={engine}"]
    g = run(args)
    rec = {"preset": preset, "role": role, "engine": engine or "(default)", "seed": seed, "ok": g.returncode == 0}
    if g.returncode == 0:
        a = run(["analyze", proj])
        try:
            j = json.loads(a.stdout)
            rec["gate"] = j.get("hardGatePassed")
            for k, m in j["metrics"].items():
                if not m.get("unknown"):
                    rec[k] = m["value"]
            p = load_proj(proj)
            rec["tracks"] = len(p["tracks"])
        except Exception as e:  # record, don't hide
            rec["ok"] = False
            rec["err"] = str(e)[:200]
    else:
        rec["err"] = (g.stderr or g.stdout)[-200:]
    for f in (mid, proj):
        if os.path.exists(f):
            os.remove(f)
    os.rmdir(d)
    return rec


def main():
    os.makedirs(OUT, exist_ok=True)
    cache = {}
    jobs = []
    for preset in PRESETS:
        tmp = os.path.join(OUT, "base.mgproj")
        run(["generate", "--preset", preset, "--seed", "1", "--out", os.path.join(OUT, "base.mid"), "--project", tmp])
        roles = sorted({t.get("role") for t in load_proj(tmp)["tracks"]})
        for seed in SEEDS:
            jobs.append((preset, roles[0], None, seed))
        for role in roles:
            q = ROLE_QUERY.get(role)
            if not q:
                continue
            if q not in cache:
                cache[q] = engines_for(q)
            for e in cache[q]:
                for seed in SEEDS:
                    jobs.append((preset, role, e, seed))
    print(len(jobs), "jobs", flush=True)
    recs = []
    with ThreadPoolExecutor(max_workers=4) as ex:
        for i, r in enumerate(ex.map(one, jobs)):
            recs.append(r)
            if i % 500 == 0:
                print(i, flush=True)
    with open(os.path.join(OUT, "sweep.jsonl"), "w") as f:
        for r in recs:
            f.write(json.dumps(r) + "\n")
    print("done", len(recs), sum(1 for r in recs if not r["ok"]), "failed")


if __name__ == "__main__":
    main()
