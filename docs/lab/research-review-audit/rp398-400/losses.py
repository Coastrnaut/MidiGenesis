"""RP-400: which parts of a song survive each export and import, and which losses are named?"""
import json, re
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
    bass["muted"], bass["locked"], bass["notes"] = True, True, bass["notes"][:7]  # nothing after the last section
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


# What a text must contain so that the loss counts as named. Several parts share one sentence.
NAMED = {"key changes": "key change|key_change|key signature", "chords": "chord", "chord lock": r"lock\(s\)|locks? (is|are) not", "seed": "seed",
         "section energy and tension": "energy|tension", "section lock": r"lock\(s\)|locks? (is|are) not", "region lock": r"region lock|lock\(s\)|locks? (is|are) not",
         "track lock": r"lock\(s\)|locks? (is|are) not", "note lock": r"lock\(s\)|locks? (is|are) not", "motifs": "motif", "note motif": "motif",
         "comment": "metadata entr|comment", "track engine": "engine\\(s\\)|recorded engine", "mute": "mute", "solo": "solo", "track group": "group",
         "note length": "instead of|shortened|overlap", "articulation": "articulation", "release loudness": "release",
         "programme change": "program change", "channel pressure": "pressure", "key pressure": "pressure", "controller": "controller", "pitch bend": "bend|controller events",
         "track programs": "program", "track channels": "channel", "track roles": "role", "section names and places": "section"}


def verdicts(source, returned, shown):
    """For each part: kept, named (lost and named in the text) or SILENT."""
    want, got, out = parts(source), parts(returned), {}
    for key in want:
        same = json.dumps(want[key], sort_keys=True) == json.dumps(got[key], sort_keys=True)
        out[key] = "kept" if same else "named" if key in NAMED and re.search(NAMED[key], shown, re.I) else "SILENT"
    return out


def back(folder, name, file, kind):
    """Import a file into a new song folder and read the song that is stored. Returns the song and the text shown."""
    code, text = run(WS, "import", file, "--into", folder / name, "--format", kind)
    assert code == 0, text
    return stored(folder, name), text


def stored(folder, name):
    out = folder / (name + ".mgproj")
    code, text = run(WS, "export", folder / name, "--out", out, "--overwrite")
    assert code == 0, text
    return read_project(out)


def exported(folder, name, form, *extra):
    """Export with the studio command. Returns the file, the text shown and the text of the report file."""
    out = folder / ("out-" + name)
    out.mkdir()
    code, text = run(WS, "studio", "export", "--project", folder / "s", "--format", form, *extra, "--out", out)
    assert code == 0, text
    report = "".join(p.read_text(encoding="utf-8") for p in out.iterdir() if p.name.endswith("export_report.json"))
    return next(p for p in out.iterdir() if ".json" not in p.name), text, report


def main():
    f = fresh("loss")
    source = full_song()
    write_project(f / "a.mgproj", source)
    assert run(WS, "import", f / "a.mgproj", "--into", f / "s", "--format", "mgproj")[0] == 0
    table = {}
    file, text, _ = exported(f, "mgproj", "mgproj")
    song_back, seen = back(f, "b-mgproj", file, "mgproj")
    table["project"] = verdicts(source, song_back, text + seen)
    file, text, _ = exported(f, "archive", "archive")
    seen = run(WS, "restore", file, "--into", f / "b-archive")[1]
    table["archive"] = verdicts(source, stored(f, "b-archive"), text + seen)
    code, text = run(MG, "mgl", "decompile", f / "a.mgproj", "--notes", "--out", f / "plan.mgl")
    song_back, seen = back(f, "b-mgl", f / "plan.mgl", "mgl")
    table["MGL"] = verdicts(source, song_back, text + seen)
    less = "\n".join(line for line in text.splitlines() if "key_change" not in line)
    table["PLANT: MGL, key line hidden"] = verdicts(source, song_back, less + seen)
    plain, text, _ = exported(f, "mid", "mid")
    song_back, seen = back(f, "b-mid", plain, "midi")
    table["MIDI, no report asked"] = verdicts(source, song_back, text + seen)
    file, text, report = exported(f, "mid-report", "mid", "--export-report")
    table["MIDI, with report"] = verdicts(source, song_back, text + report + seen)
    marked, text, report = exported(f, "mid-marks", "mid", "--export-report", "--song-marks")
    song_back, seen = back(f, "b-marks", marked, "midi")
    table["MIDI, song marks, report"] = verdicts(source, song_back, text + report + seen)
    code, text = run(WS, "export", f / "s", "--out", f / "ws.mid")
    song_back, seen = back(f, "b-ws", f / "ws.mid", "midi")
    table["MIDI, midigenesis_ws export"] = verdicts(source, song_back, text + seen)
    print("midigenesis_ws export shows:\n" + text)
    code, text = run(MG, "export", f / "a.mgproj", "--dir", f / "bundle", "--no-audio")
    print("midigenesis export shows:\n" + text)

    # The way back from a music program into the same song. A song with locks is refused, so this one has none.
    free = json.loads(json.dumps(source))
    free["metadata"].pop("locks.regions")
    for item in free["sections"] + free["chords"] + free["tracks"]:
        item["locked"] = False
    for t in free["tracks"]:
        for n in t["notes"]:
            n[6] = False
    write_project(f / "free.mgproj", free)
    assert run(WS, "import", f / "free.mgproj", "--into", f / "free", "--format", "mgproj")[0] == 0
    run(WS, "export", f / "free", "--out", f / "daw.mid")
    data = (f / "daw.mid").read_bytes()
    print("reimport into a locked song:", run(WS, "reimport", f / "s", f / "daw.mid"))
    assert data.count(b"\x3d\x50") == 1
    (f / "daw.mid").write_bytes(data.replace(b"\x3d\x50", b"\x3d\x51"))  # one note a little louder, as after an edit
    code, text = run(WS, "reimport", f / "free", f / "daw.mid")
    print("reimport shows", code, text)
    table["MIDI back into the same song"] = verdicts(free, stored(f, "free"), text)

    # Planted fault: one key change, one bend and one note are taken out of the exported file.
    data = plain.read_bytes()
    for old, new in ((b"\xff\x59\x02\x00\x01", b"\xff\x7f\x02\x00\x01"), (b"\xe0\x20\x5f", b"\xb0\x5f\x20"), (b"\x90\x3d\x50", b"\x90\x3d\x00")):
        print("planted", old.hex(), "found", data.count(old), "times")
        data = data.replace(old, new, 1)
    bad = f / "planted.mid"
    bad.write_bytes(data)
    song_back, seen = back(f, "b-planted", bad, "midi")
    table["PLANT: MIDI changed by hand"] = verdicts(source, song_back, seen)
    print("import of the planted file shows:\n" + seen)
    checked, _, _ = exported(f, "verify", "mid", "--export-report")
    print("export verify, untouched:", run(WS, "studio", "export", "verify", "--file", checked)[0])
    checked.write_bytes(data)
    print("export verify, PLANTED:", run(WS, "studio", "export", "verify", "--file", checked))

    names = list(table)
    print("\n".join("%d = %s" % (i + 1, n) for i, n in enumerate(names)))
    print("%-28s" % "part", *("%-7d" % (i + 1) for i in range(len(names))))
    for key in parts(source):
        print("%-28s" % key, *("%-7s" % table[n][key] for n in names))


if __name__ == "__main__":
    main()
