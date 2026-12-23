"""RP-400: which parts of a song survive each export and import, and which losses are named?"""
import json, sys
from common import WORK, fresh, midi, read_project, run, song, write_project

WS, MG = "midigenesis_ws.exe", "midigenesis.exe"
LOCK = [{"id": "rl1", "start": 0, "end": 1920, "tracks": [], "kinds": ["chords", "controls", "notes"], "reason": "keep the opening",
         "scope": "range"}]


def full_song():
    """One of everything that the song model can hold (include/midigenesis/core/score.h on main)."""
    s = song(title="Losses", keyChanges=[{"bar": 2, "key": {"tonic": 9, "scale": "minor"}}, {"bar": 4, "key": {"tonic": 2, "scale": "phrygian"}}])
    s["time"]["meters"].append({"bar": 5, "numerator": 3, "denominator": 4})
    s["time"]["tempos"] += [{"tick": 3840, "microsPerQuarter": 600000}, {"tick": 5000, "microsPerQuarter": 461538}]
    s["seed"] = 7
    s["metadata"] = {"comment": "FIXTURE-COMMENT", "locks.regions": json.dumps(LOCK, separators=(",", ":"))}
    s["chords"] = [{"start": 0, "duration": 1920, "symbol": "C", "roman": "I", "root": 0, "pitchClasses": [0, 4, 7], "bass": -1, "locked": True}]
    s["motifs"] = [{"id": "motif-a", "degrees": [0, 2, 4], "durations": [480, 480, 960], "provenance": "by hand"}]
    s["sections"][0]["locked"], s["sections"][0]["energy"], s["sections"][0]["tension"] = True, 0.9, 0.1
    piano, bass = s["tracks"]
    piano["program"], piano["engine"], piano["group"], piano["solo"] = 4, "by-hand", "keys", True
    piano["controls"] = [[0, 1, 64, 127], [900, 1, 64, 0], [1000, 2, 0, 4000], [1200, 2, 0, 0], [2000, 0, 11, 0], [2100, 3, 0, 70], [2200, 4, 62, 50],
                         [2300, 1, 1, 33]]
    piano["notes"] = [[10, 0, 480, 60, 80, 1, False, "motif-a"], [11, 960, 1440, 61, 80, 0, True, ""], [12, 2880, 1, 63, 80, 3, False, ""],
                      [13, 3840, 960, 64, 80, 0, False, "", 90], [14, 4320, 960, 64, 70, 0, False, ""], [15, 5760, 480, 65, 1, 0, False, ""],
                      [16, 5793, 157, 69, 80, 0, False, ""]]
    bass["muted"], bass["locked"] = True, True
    return s


def parts(s):
    """The song cut into named parts, so that a loss has a name. Notes are compared without their ids."""
    out = {"title": s["title"], "seed": s["seed"], "first key": s["key"], "key changes": s["keyChanges"],
           "tempo changes": s["time"]["tempos"], "metre changes": s["time"]["meters"],
           "chords": [(c["start"], c["duration"], c["symbol"]) for c in s["chords"]], "chord lock": [c["locked"] for c in s["chords"]],
           "section names and places": [(x["label"], x["startBar"], x["bars"]) for x in s["sections"]],
           "section kind": [x["type"] for x in s["sections"]],
           "section energy and tension": [(x["energy"], x["tension"]) for x in s["sections"]],
           "section lock": [x["locked"] for x in s["sections"]], "motifs": s["motifs"], "comment": s["metadata"].get("comment"),
           "region lock": s["metadata"].get("locks.regions")}
    fields = {"track names": "name", "track roles": "role", "track programs": "program", "track channels": "channel", "track engine": "engine",
              "track lock": "locked", "mute": "muted", "solo": "solo", "track group": "group"}
    tracks = s["tracks"]
    for label, key in fields.items():
        out[label] = [t.get(key) for t in tracks]
    n = [x for t in tracks for x in t["notes"]]
    out.update({"note count": len(n), "note start and pitch": sorted((x[1], x[3]) for x in n), "note length": sorted((x[1], x[3], x[2]) for x in n),
                "note loudness": sorted((x[1], x[3], x[4]) for x in n), "articulation": sorted((x[1], x[3], x[5]) for x in n),
                "note lock": sorted((x[1], x[3], x[6]) for x in n), "note motif": sorted((x[1], x[3], x[7]) for x in n),
                "release loudness": sorted((x[1], x[3], x[8] if len(x) > 8 else 0) for x in n)})
    for kind, label in enumerate(("programme change", "controller", "pitch bend", "channel pressure", "key pressure")):
        out[label] = sorted(c for t in tracks for c in t["controls"] if c[1] == kind)
    return out


def load(path):
    if str(path).endswith((".mgproj", ".json")) and not str(path).endswith(".mgproj"):
        return json.loads(path.read_text(encoding="utf-8"))
    return read_project(path)


if __name__ == "__main__":
    f = fresh("loss")
    source = full_song()
    write_project(f / "a.mgproj", source)
    code, text = run(WS, "import", f / "a.mgproj", "--into", f / "s", "--format", "mgproj")
    print("import exit", code, text)

    def back(name, file, kind):
        """Import a file into a new song folder and write it as a project file."""
        code, text = run(WS, "import", file, "--into", f / name, "--format", kind) if kind else (0, "")
        code2, text2 = run(WS, "export", f / name, "--out", f / (name + ".mgproj"), "--overwrite")
        return text + text2 + " exits %d %d" % (code, code2)

    routes = {}
    for name, extra in (("mid", []), ("mid-marks", ["--song-marks"]), ("musicxml", ["--chord-symbols"]), ("mgproj", []), ("archive", [])):
        out = f / ("out-" + name)
        out.mkdir()
        code, text = run(WS, "studio", "export", "--project", f / "s", "--format", name.split("-")[0], *extra,
                         *(["--export-report"] if name[:3] in ("mid", "mus") else []), "--out", out)
        files = sorted(p.name for p in out.iterdir())
        made = [p for p in out.iterdir() if ".json" not in p.name]
        report = "".join(p.read_text(encoding="utf-8") for p in out.iterdir() if p.name.endswith(".json"))
        print("=====", name, "exit", code, files, "\nSHOWN AT EXPORT", text, "\nREPORT", report[:6000])
        if name == "archive":
            text2 = run(WS, "restore", made[0], "--into", f / "b-archive")[1] + back("b-archive", None, None)
        elif name == "musicxml":
            c, t = run(MG, "mgl", "decompile", made[0], "--notes", "--out", f / "x.mgl")
            text2 = "(no import of a score by midigenesis_ws; see --format list) " + t
        else:
            text2 = back("b-" + name, made[0], {"mid": "midi", "mgproj": "mgproj"}[name.split("-")[0]])
        print("SHOWN AT IMPORT", text2)
        routes[name] = (text + report, text2)
    code, text = run(MG, "mgl", "decompile", f / "a.mgproj", "--notes", "--out", f / "plan.mgl")
    print("===== mgl exit", code, "\nSHOWN AT EXPORT", text)
    text2 = back("b-mgl", f / "plan.mgl", "mgl")
    print("SHOWN AT IMPORT", text2)
    routes["mgl"] = (text, text2)
    (f / "shown.json").write_text(json.dumps(routes))
    want = parts(source)
    for name in routes:
        path = f / ("b-%s.mgproj" % name)
        if not path.exists():
            print("-----", name, "no song came back")
            continue
        got = parts(read_project(path))
        print("-----", name, "changed parts")
        for key in want:
            if json.dumps(want[key]) != json.dumps(got[key]):
                print("   %-28s was %s\n%31s now %s" % (key, json.dumps(want[key])[:260], "", json.dumps(got[key])[:260]))
