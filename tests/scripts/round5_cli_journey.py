"""MG-641 process journey: album sequencing and export through the real midigenesis_ws executable (SQLite store).

Usage: round5_cli_journey.py WS_EXE FIXTURES WORK [--write-oracles DIR]

FIXTURES is tests/fixtures/round5_journeys (the MG-629 album fixtures are read from its sibling folder "album").
Steps: create, album set (the person's bible and planned tracks), add-track x4 in a shuffled order, sequence preview
(nothing stored), stale apply refused (exit 7, nothing stored), apply, arc check, album metrics, export (file names and
hashes; manifest hashes match the files). The record (schema mg.round5.journey/1, evidence_class scripted-mock: the
"person" is this script; no model is involved) is compared with oracles/cli_album_process.json; --write-oracles writes
it instead. Identifiers, tokens, times and paths are never recorded. Prints "round5_cli_journey: OK steps=N" on
success; "FAIL ..." / "ORACLE ..." lines and exit 1 otherwise. Standard library only; offline.
"""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

JOURNEY = "cli_album_process"
REGENERATE = ("python -I tests/scripts/round5_cli_journey.py <midigenesis_ws> tests/fixtures/round5_journeys <work folder> "
              "--write-oracles tests/fixtures/round5_journeys/oracles")


class Fail(Exception):
    pass


def run(exe, *args):
    p = subprocess.run([exe] + [str(a) for a in args] + ["--json"], capture_output=True, timeout=300)
    out = p.stdout.decode("utf-8", "replace")
    try:
        return p.returncode, json.loads(out)
    except ValueError:
        return p.returncode, {"_text": out + p.stderr.decode("utf-8", "replace")}


def r4(v):
    return None if v is None else round(float(v), 4) + 0.0


def canonical(obj):
    return json.dumps(obj, indent=2, sort_keys=True, ensure_ascii=False) + "\n"


class Record:
    def __init__(self):
        self.steps = []
        self.stages = []

    def step(self, stage, name, status, obs=None, actor="system"):
        self.steps.append({"n": len(self.steps) + 1, "stage": stage, "name": name, "surface": "cli", "actor": actor,
                           "status": status, "obs": obs or {}})
        if stage not in ("approval", "guard") and stage not in self.stages:
            self.stages.append(stage)

    def to_json(self):
        return {"schema": "mg.round5.journey/1", "journey": JOURNEY, "story": "US2",
                "title": "Album sequencing and export through the midigenesis_ws executable (scripted person, no model)",
                "evidence_class": "scripted-mock", "mock": True, "counts_as_real": False, "stages": self.stages,
                "steps": self.steps, "regenerate": REGENERATE}


def need(cond, what):
    if not cond:
        raise Fail(what)


def first_diff(want, got, path="$"):
    if isinstance(want, (int, float)) and isinstance(got, (int, float)) and not isinstance(want, bool) and not isinstance(got, bool):
        return None if want == got else "%s: expected %r actual %r" % (path, want, got)
    if type(want) is not type(got):
        return "%s: expected %r actual %r" % (path, want, got)
    if isinstance(want, list):
        for i, (a, b) in enumerate(zip(want, got)):
            d = first_diff(a, b, "%s[%d]" % (path, i))
            if d:
                return d
        return None if len(want) == len(got) else "%s: expected %d items actual %d" % (path, len(want), len(got))
    if isinstance(want, dict):
        for k in want:
            if k not in got:
                return "%s.%s: missing in actual" % (path, k)
            d = first_diff(want[k], got[k], "%s.%s" % (path, k))
            if d:
                return d
        for k in got:
            if k not in want:
                return "%s.%s: not in oracle" % (path, k)
        return None
    return None if want == got else "%s: expected %r actual %r" % (path, want, got)


def journey(exe, album_dir, work):
    rec = Record()
    ws = work / "album workspace"
    out = work / "export"
    rc, j = run(exe, "create", ws, "--title", "Lantern Hours")
    need(rc == 0, "create: rc=%d %s" % (rc, j))
    rec.step("compile", "create_workspace", "ok", actor="person-simulated")

    rc, j = run(exe, "album", "set", ws, "--file", album_dir / "album.json", "--reason", "bible and planned tracks")
    need(rc == 0, "album set: rc=%d %s" % (rc, j))
    first = token = j["revision"]["token"]
    rec.step("album_sequencing", "album_set", "ok", {"number": j["revision"]["number"]}, actor="person-simulated")

    for tid, f in (("first-light", "04_first_light.mgl"), ("ignition", "01_ignition.mgl"), ("squall-line", "03_squall_line.mgl"),
                   ("long-watch", "02_long_watch.mgl")):
        rc, j = run(exe, "album", "add-track", ws, "--mgl", album_dir / f, "--id", tid, "--base", token)
        need(rc == 0, "add-track %s: rc=%d %s" % (tid, rc, j))
        token = j["revision"]["token"]
        rec.step("compile", "add_track_" + tid, "ok", {"branch_name": j["branch"], "album_revision": j["revision"]["number"]},
                 actor="person-simulated")

    rc, j = run(exe, "album", "sequence", ws)
    need(rc == 0, "sequence preview: rc=%d %s" % (rc, j))
    order = j["sequence"]["order"]
    rc2, shown = run(exe, "album", "show", ws)
    unchanged = rc2 == 0 and shown["revision"]["token"] == token
    rec.step("album_sequencing", "sequence_preview", "ok", {"order": order, "method": j["sequence"]["method"], "unchanged": unchanged})
    need(unchanged, "preview stored nothing")

    rc, j = run(exe, "album", "sequence", ws, "--apply", "--base", first)
    rc2, shown = run(exe, "album", "show", ws)
    unchanged = rc2 == 0 and shown["revision"]["token"] == token
    code = (j.get("error") or {}).get("code", "")
    rec.step("album_sequencing", "stale_apply_refused", "refused" if rc != 0 else "ok",
             {"exit": rc, "code": code, "unchanged": unchanged}, actor="person-simulated")
    need(rc == 7 and code == "ws.album.stale" and unchanged, "stale apply refused with nothing stored")

    rc, j = run(exe, "album", "sequence", ws, "--apply", "--base", token)
    need(rc == 0, "apply: rc=%d %s" % (rc, j))
    rec.step("album_sequencing", "sequence_applied", "ok", {"album_revision": j["revision"]["number"]}, actor="person-simulated")

    rc, j = run(exe, "album", "check", ws)
    need(rc == 0, "check: rc=%d %s" % (rc, j))
    arc = j["arc"]
    rec.step("album_sequencing", "arc_check", "pass" if arc["pass"] else "fail",
             {"template": arc["template"], "order": [t["track"] for t in arc["tracks"]],
              "energy": [r4(t["energy"]) for t in arc["tracks"]], "rules": len(arc["rules"])})

    rc, j = run(exe, "album", "metrics", ws)
    need(rc == 0 and j.get("ok"), "metrics: rc=%d %s" % (rc, j))
    m = j["metrics"]
    rec.step("metrics", "album_metrics", "ok",
             {"order": m["order"],
              "motifs": {x["name"]: {"recurring": x["recurring"], "tracks_with": x["tracks_with"]} for x in m["motifs"]},
              "curves": {c["id"]: [r4(v) for v in c["values"]] for c in m["curves"]}})

    rc, j = run(exe, "album", "export", ws, "--out", out)
    need(rc == 0, "export: rc=%d %s" % (rc, j))
    files = {}
    for p in sorted(out.iterdir()):
        if p.name == "manifest.json":
            files[p.name] = "(contains workspace ids; checked, not recorded)"
        else:
            files[p.name] = hashlib.sha256(p.read_bytes()).hexdigest()
    manifest = json.loads((out / "manifest.json").read_text(encoding="utf-8"))
    match = all(hashlib.sha256((out / t[k]).read_bytes()).hexdigest() == t[k + "_sha256"] for t in manifest["tracks"] for k in ("mid", "mgl"))
    rec.step("export", "album_export", "ok", {"files": files, "manifest_schema": manifest["schema"], "manifest_hashes_match": match})
    need(match and len(manifest["tracks"]) == 4, "manifest hashes match the files")
    return rec.to_json()


def main():
    args = sys.argv[1:]
    write_dir = None
    if "--write-oracles" in args:
        i = args.index("--write-oracles")
        write_dir = Path(args[i + 1])
        del args[i:i + 2]
    if len(args) != 3:
        print(__doc__)
        return 2
    exe, fixtures, work = str(Path(args[0]).resolve()), Path(args[1]), Path(args[2])
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    try:
        rec = journey(exe, fixtures.parent / "album", work)
    except Fail as e:
        print("FAIL %s %s" % (JOURNEY, e))
        return 1
    finally:
        shutil.rmtree(work, ignore_errors=True)
    text = canonical(rec)
    if write_dir:
        write_dir.mkdir(parents=True, exist_ok=True)
        (write_dir / (JOURNEY + ".json")).write_bytes(text.encode("utf-8"))
    else:
        oracle = fixtures / "oracles" / (JOURNEY + ".json")
        if not oracle.exists():
            print("ORACLE %s: missing oracles/%s.json\nregenerate: %s" % (JOURNEY, JOURNEY, REGENERATE))
            return 1
        d = first_diff(json.loads(oracle.read_text(encoding="utf-8")), json.loads(text))
        if d:
            print("ORACLE %s: %s\nregenerate: %s" % (JOURNEY, d, REGENERATE))
            return 1
    print("journey %s: OK steps=%d stages=%s (scripted person, no model)" % (JOURNEY, len(rec["steps"]), ",".join(rec["stages"])))
    print("round5_cli_journey: OK steps=%d" % len(rec["steps"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
