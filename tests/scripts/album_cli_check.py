"""MG-629 process test: the album layer through the real midigenesis_ws executable and the SQLite workspace store.

Usage: album_cli_check.py WS_EXE FIXTURE_DIR WORK_DIR
Checks: create a workspace, save the 4-track fixture album (shuffled order, planned tracks), add the 4 P0 plans as
tracks (each stores its song branch and the album revision together), sequence (preview changes nothing; apply needs
the current token and is refused as stale with an old one, exit 7), check the arc (pass, three readings and the margin
per track), history, round trip after reopening (canonical album bytes unchanged), export the folder (4 .mid, 4 .mgl,
manifest.json with matching SHA-256; existing folder refused without --overwrite; a folder inside the workspace
refused). Prints "album_cli_check: OK" on success; exits 1 with "FAIL ..." lines otherwise. Standard library only;
offline.
"""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

FAILS = []


def check(cond, what):
    if not cond:
        FAILS.append(what)
        print("FAIL " + what)


def run(exe, *args):
    p = subprocess.run([exe] + [str(a) for a in args], capture_output=True, timeout=300)
    return p.returncode, p.stdout.decode("utf-8", "replace"), p.stderr.decode("utf-8", "replace")


def run_json(exe, *args):
    rc, out, err = run(exe, *args, "--json")
    try:
        return rc, json.loads(out), err
    except ValueError:
        return rc, None, out + err


def main():
    if len(sys.argv) != 4:
        print(__doc__)
        return 2
    exe, fixtures, work = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    ws = work / "Lantern älbum"
    out = work / "export"

    rc, j, err = run_json(exe, "create", ws, "--title", "Lantern Hours")
    check(rc == 0, "create: rc=%d %s" % (rc, err))

    rc, j, err = run_json(exe, "album", "show", ws)
    check(rc == 0 and j and j.get("album") is None, "show on an empty workspace: rc=%d %s" % (rc, j or err))

    # MG-630: album metrics need an album, like album check.
    rc, j, err = run_json(exe, "album", "metrics", ws)
    check(rc != 0 and j and j["error"]["code"] == "ws.album.none", "metrics without an album refused: rc=%d %s" % (rc, j or err))

    rc, j, err = run_json(exe, "album", "set", ws, "--file", fixtures / "album.json", "--reason", "bible and planned tracks")
    check(rc == 0 and j and j["revision"]["number"] == 1, "set: rc=%d %s" % (rc, j or err))
    if FAILS:
        return 1
    first_token = token = j["revision"]["token"]

    # A second set without the base token is refused as stale and stores nothing.
    rc, j, err = run_json(exe, "album", "set", ws, "--file", fixtures / "album.json")
    check(rc == 7 and j and j["error"]["code"] == "ws.album.stale", "set without base: rc=%d %s" % (rc, j or err))

    for tid, f in (("first-light", "04_first_light.mgl"), ("ignition", "01_ignition.mgl"), ("squall-line", "03_squall_line.mgl"),
                   ("long-watch", "02_long_watch.mgl")):
        rc, j, err = run_json(exe, "album", "add-track", ws, "--mgl", fixtures / f, "--id", tid, "--base", token)
        check(rc == 0 and j and j["branch"] == "album-" + tid, "add-track %s: rc=%d %s" % (tid, rc, j or err))
        if rc != 0:
            return 1
        token = j["revision"]["token"]

    # Preview: no change.
    rc, j, err = run_json(exe, "album", "sequence", ws)
    order = j and j["sequence"]["order"]
    check(rc == 0 and order == ["ignition", "long-watch", "squall-line", "first-light"], "sequence preview: %s" % (j or err))
    check(j and j["sequence"]["method"] == "exhaustive", "sequence method")
    rc, j, err = run_json(exe, "album", "show", ws)
    check(j and j["revision"]["token"] == token, "preview stored nothing")

    rc, j, err = run_json(exe, "album", "sequence", ws, "--apply", "--base", first_token)
    check(rc == 7 and j and j["error"]["code"] == "ws.album.stale", "stale apply refused: rc=%d %s" % (rc, j or err))
    rc, j, err = run_json(exe, "album", "sequence", ws, "--apply", "--base", token)
    check(rc == 0 and j and j["revision"]["number"] == 6, "apply: rc=%d %s" % (rc, j or err))
    token = j["revision"]["token"]

    rc, j, err = run_json(exe, "album", "check", ws)
    check(rc == 0 and j and j["arc"]["pass"] is True, "check passes: %s" % (j or err))
    if j:
        arc = j["arc"]
        check(arc["template"] == "classic-v1" and abs(arc["margin"] - 0.05) < 1e-9, "template and margin reported")
        check([t["track"] for t in arc["tracks"]] == ["ignition", "long-watch", "squall-line", "first-light"], "check order")
        for t in arc["tracks"]:
            check(t["source"] == "measured" and all(k in t for k in ("plan_energy", "notes_per_second", "mean_velocity", "energy")),
                  "readings of %s" % t["track"])
        check(len(arc["rules"]) == 8, "8 rules")

    rc, j, err = run_json(exe, "album", "history", ws)
    check(rc == 0 and j and len(j["revisions"]) == 6 and j["revisions"][-1]["token"] == token, "history: %s" % (j or err))

    # Round trip: canonical bytes of the stored album equal those computed again after reopening.
    rc, j1, _ = run_json(exe, "album", "show", ws)
    rc2, j2, _ = run_json(exe, "album", "show", ws)
    check(j1 and j2 and j1["album"] == j2["album"] and j1["revision"]["hash"] == j2["revision"]["hash"], "stable after reopen")
    if j1:
        canon = json.dumps(j1["album"], sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
        check(hashlib.sha256(canon).hexdigest() == j1["revision"]["hash"], "hash = SHA-256 of canonical album bytes")
        check([t["slot"] for t in j1["album"]["tracks"]] == ["opener", "down", "up", "closer"], "slots by position")

    # Export.
    rc, j, err = run_json(exe, "album", "export", ws, "--out", ws / "inside")
    check(rc == 7 and j and j["error"]["code"] == "ws.cli.inside_workspace", "export inside workspace refused: %s" % (j or err))
    rc, j, err = run_json(exe, "album", "export", ws, "--out", out)
    check(rc == 0 and j and j["files"] == 9, "export: rc=%d %s" % (rc, j or err))
    names = sorted(p.name for p in out.iterdir()) if out.exists() else []
    expected = sorted(["01-ignition.mid", "01-ignition.mgl", "02-long-watch.mid", "02-long-watch.mgl", "03-squall-line.mid",
                       "03-squall-line.mgl", "04-first-light.mid", "04-first-light.mgl", "manifest.json"])
    check(names == expected, "export folder content: %s" % names)
    if (out / "manifest.json").exists():
        m = json.loads((out / "manifest.json").read_text(encoding="utf-8"))
        check(m["schema"] == "mg.album.export/1" and m["revision"] == token and len(m["tracks"]) == 4, "manifest header")
        for t in m["tracks"]:
            for kind in ("mid", "mgl"):
                data = (out / t[kind]).read_bytes()
                check(hashlib.sha256(data).hexdigest() == t[kind + "_sha256"], "hash of " + t[kind])
            check((out / t["mid"]).read_bytes()[:4] == b"MThd", "SMF header " + t["mid"])
    rc, j, err = run_json(exe, "album", "export", ws, "--out", out)
    check(rc == 7 and j and j["error"]["code"] == "ws.cli.exists", "existing folder refused: %s" % (j or err))
    rc, j, err = run_json(exe, "album", "export", ws, "--out", out, "--overwrite")
    check(rc == 0, "overwrite allowed: %s" % (j or err))
    check(sorted(p.name for p in out.iterdir()) == expected, "overwrite leaves exactly the album files")
    leftovers = [p.name for p in work.iterdir() if p.name not in (ws.name, out.name)]
    check(not leftovers, "no temporary folders left: %s" % leftovers)

    rc, out_text, err = run(exe, "album", "check", ws)
    check(rc == 0 and "classic-v1" in out_text and "pass" in out_text, "text check output")

    # MG-630: cross-track album metrics, read-only.
    rc, j, err = run_json(exe, "album", "metrics", ws)
    check(rc == 0 and j and j["ok"] is True, "metrics: rc=%d %s" % (rc, j or err))
    if j and j.get("ok"):
        m = j["metrics"]
        check(m["schema"] == "mg.album.metrics/1", "metrics schema")
        check(m["order"] == ["ignition", "long-watch", "squall-line", "first-light"], "metrics order")
        motifs = {x["name"]: x for x in m["motifs"]}
        check(motifs["BEACON"]["recurring"] is True and motifs["BEACON"]["tracks_with"] == 3, "BEACON recurs in 3 tracks")
        check(motifs["TIDE"]["recurring"] is True and motifs["TIDE"]["tracks_with"] == 4, "TIDE recurs in 4 tracks")
        curves = {c["id"]: c for c in m["curves"]}
        check([round(v) for v in curves["tempo"]["values"]] == [116, 92, 124, 84], "tempo curve")
        check(curves["tempo"]["directions"] == "dud", "tempo directions")
        check(j["revision"]["token"] == token, "metrics stored nothing")
    rc, j2, err = run_json(exe, "album", "show", ws)
    check(j2 and j2["revision"]["token"] == token, "album unchanged after metrics")
    rc, out_text, err = run(exe, "album", "metrics", ws)
    check(rc == 0 and "BEACON" in out_text and "recurring" in out_text and "tempo" in out_text, "text metrics output")

    if FAILS:
        return 1
    print("album_cli_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
