"""E51: does today's `theory check` read the note lists that `theory export-notes` writes? (offline, reads only)

    python -I e51_songs.py BIN

BIN holds midigenesis_ws.exe. The 72 stored note lists of the recorded run are copied and checked, and each of the 24
songs is exported again and checked, and also checked directly as a song.
"""
import collections, json, os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
RUN = "C:/GIT/MidiGenesis-out/rc1/offline/E51-r2/E-51/songs/"
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../.."))
WORK = "C:/GIT/MidiGenesis-tmp/research-r/chk-e51n/"
WS = sys.argv[1] + "/midigenesis_ws.exe"
ENV = dict(os.environ, QT_QPA_PLATFORM="offscreen", MIDIGENESIS_CONSENT_STORE=WORK + "consent.json")


def call(*a):
    p = subprocess.run([WS, "studio", "theory", *a, "--json"], capture_output=True, text=True, encoding="utf-8", timeout=60, env=ENV)
    try:
        return json.loads(p.stdout)
    except ValueError:
        return {"error": {"code": f"exit {p.returncode}", "message": (p.stderr or p.stdout)[:120]}}


def verdict(o):
    v = ((o.get("result") or {}).get("families") or {}).get("voice")
    e = o.get("error") if v is None else v.get("error")
    return "read" if not e else f"{e.get('code')}: {e.get('message')}"[:110]


def one(job):
    kind, name = job
    f = WORK + f"{kind}-{name}"
    if kind == "stored":
        shutil.copyfile(RUN + name, f)
    else:
        song = f"{ROOT}/tests/fixtures/r6/main/songs/{name}.mgl"
        if kind == "direct":
            return kind, name, verdict(call("check", "--input", song))
        f = WORK + f"new-{name}.json"
        r = call("export-notes", "--input", song, "--out", f)
        if not os.path.exists(f):
            return kind, name, "export failed: " + str(r.get("error"))[:90]
    return kind, name, verdict(call("check", "--notes", f))


jobs = [("stored", n) for n in sorted(os.listdir(RUN)) if n.endswith(".notes.json")]
jobs += [(kind, f"main-{i:02d}") for kind in ("new", "direct") for i in range(1, 25)]
for d in os.listdir(WORK):
    if d.startswith("new-"):
        os.remove(WORK + d)
with ThreadPoolExecutor(3) as pool:
    rows = list(pool.map(one, jobs))
for (kind, v), n in sorted(collections.Counter((k, v) for k, _, v in rows).items()):
    print(f"{kind}: {n:3d}  {v}")
json.dump(rows, open(WORK + "rows.json", "w"), indent=0)
