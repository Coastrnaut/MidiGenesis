"""E64 cause check (RP-315, new entry; E64 itself does not change). Rules are in e64-cause-check.md, fixed before the run.
python -I e64-cause-check.py STUDIO_BINARY SONG_FOLDER WORK_FOLDER"""
import collections, concurrent.futures, json, os, subprocess, sys

BINARY, SONGS, WORK = (os.path.abspath(a) for a in sys.argv[1:4])
SEED = "20261203"


def studio(*args):
    done = subprocess.run([BINARY, "studio", *args, "--seed", SEED, "--json"], capture_output=True, encoding="utf-8",
                          stdin=subprocess.DEVNULL, timeout=300, env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
    answer = json.loads(done.stdout)
    if done.returncode or not answer["ok"]:
        raise RuntimeError(f"{args}: exit {done.returncode} {answer.get('error')}")
    return answer["result"]


def metrics(path):
    return {m["id"]: m for m in studio("analyze", "--all", "--input", path)["report"]["metrics"]}


def one_song(name):
    plan = os.path.join(SONGS, name + ".mgl")
    result = {"song": name, "plan": metrics(plan)}
    for arm, extra in (("plain", []), ("marks", ["--song-marks"])):
        folder = os.path.join(WORK, name, arm)
        os.makedirs(folder, exist_ok=True)
        written = studio("export", "--input", plan, "--format", "mid", "--out", folder, *extra)["files"][0]["name"]
        result[arm] = metrics(os.path.join(folder, written))
    return result


def compare(plan, other):
    """Names of metrics whose value moved, and of those known on one side only."""
    moved, lost, gained = [], [], []
    for name in sorted(set(plan) & set(other)):
        a, b = plan[name], other[name]
        if a["unknown"] and b["unknown"]:
            continue
        if b["unknown"]:
            lost.append(name)
        elif a["unknown"]:
            gained.append(name)
        elif abs(a["value"] - b["value"]) > 1e-9:
            moved.append(name)
    return {"moved": moved, "lost": lost, "gained": gained}


names = [f"main-{n:02d}" for n in range(1, 25)]
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    songs = list(pool.map(one_song, names))
rows = [{"song": s["song"], **{arm: compare(s["plan"], s[arm]) for arm in ("plain", "marks")}} for s in songs]
json.dump(songs, open(os.path.join(WORK, "values.json"), "w", encoding="utf-8"))
json.dump(rows, open(os.path.join(WORK, "rows.json"), "w", encoding="utf-8"), indent=1)
for arm in ("plain", "marks"):
    count = collections.Counter(m for r in rows for m in r[arm]["moved"])
    print(arm, "metrics moved", len(count), "moves", sum(count.values()),
          "songs", [(r["song"], len(r[arm]["moved"])) for r in rows if r[arm]["moved"]],
          "lost", len({m for r in rows for m in r[arm]["lost"]}), "gained", len({m for r in rows for m in r[arm]["gained"]}))
