"""RP-400: a MIDI file and a score from another program go in. What is lost, and is it named?"""
import struct
from common import fresh, midi, read_project, run

WS, MG = "midigenesis_ws.exe", "midigenesis.exe"


def number(n):
    out = [n & 127]
    while n := n >> 7:
        out.insert(0, n & 127 | 128)
    return bytes(out)


def track(events):
    """events: (tick, bytes), written in time order."""
    data, now = b"", 0
    for tick, raw in sorted(events, key=lambda e: e[0]):
        data, now = data + number(tick - now) + raw, tick
    data += b"\x00\xff\x2f\x00"
    return b"MTrk" + struct.pack(">I", len(data)) + data


def meta(kind, data):
    return b"\xff" + bytes([kind]) + number(len(data)) + data


BAR = 1920
FIRST = {"copyright": (0, meta(2, b"FIX-COPYRIGHT")), "text": (0, meta(1, b"FIX-TEXT")), "smpte start": (0, meta(0x54, b"\x60\x00\x00\x00\x00")),
         "key at a bar line": (2 * BAR, meta(0x59, b"\x01\x00")), "key inside a bar": (4 * BAR + 960, meta(0x59, b"\xfe\x01")),
         "tempo inside a bar": (3 * BAR + 700, meta(0x51, b"\x09\x27\xc0")), "metre at bar 33": (32 * BAR, meta(0x58, b"\x03\x02\x18\x08")),
         "marker": (0, meta(6, b"FIX-MARKER")), "cue point": (5 * BAR, meta(7, b"FIX-CUE")), "own data of a program": (0, meta(0x7F, b"\x7d\x01")),
         "system message": (0, b"\xf0\x04\x7d\x01\x02\xf7")}
SECOND = {"track name": (0, meta(3, b"Voice")), "instrument name": (0, meta(4, b"FIX-INSTRUMENT")), "lyric": (0, meta(5, b"FIX-LYRIC")),
          "bank": (0, b"\xb0\x00\x08"), "programme": (0, b"\xc0\x35"), "bend range": (0, b"\xb0\x65\x00"), "bend": (500, b"\xe0\x10\x50"),
          "second channel on one track": (BAR, b"\x92\x30\x50"), "end of that note": (BAR + 400, b"\x82\x30\x40"),
          "note without an end": (35 * BAR, b"\x90\x3e\x50")}


def write_midi(path, leave_out=()):
    notes = [(b * BAR, b"\x90\x3c\x50") for b in range(34)] + [(b * BAR + 480, b"\x80\x3c\x40") for b in range(34)]
    first = [e for k, e in FIRST.items() if k not in leave_out] + [(0, meta(0x51, b"\x07\xa1\x20")), (0, meta(0x58, b"\x04\x02\x18\x08")), (0, meta(0x59, b"\x00\x00"))]
    second = [e for k, e in SECOND.items() if k not in leave_out] + notes
    path.write_bytes(b"MThd" + struct.pack(">IHHH", 6, 1, 2, 480) + track(first) + track(second))


def through(folder, name, path):
    """Import, export, and list the events that the second file has no longer, or has at another place."""
    code, text = run(WS, "import", path, "--into", folder / name, "--format", "midi")
    assert code == 0, text
    code, text2 = run(WS, "export", folder / name, "--out", folder / (name + "-out.mid"))
    a, b = midi(path), midi(folder / (name + "-out.mid"))
    show = lambda events: sorted((t, k, str(v)) for _, t, k, v in events if k != "meta2f")
    gone = [e for e in show(a[1]) if e not in show(b[1])]
    new = [e for e in show(b[1]) if e not in show(a[1])]
    return text + text2, gone, new, sum(a[0].values()), sum(b[0].values())


SCORE = """<?xml version="1.0" encoding="UTF-8"?>
<score-partwise version="4.0"><work><work-title>Score</work-title></work><identification><creator type="composer">FIX-AUTHOR</creator></identification>
<part-list><score-part id="P1"><part-name>Flute</part-name></score-part></part-list><part id="P1">
<measure number="1"><attributes><divisions>4</divisions><key><fifths>0</fifths></key><time><beats>4</beats><beat-type>4</beat-type></time></attributes>
<direction><direction-type><words>FIX-WORDS dolce</words></direction-type></direction>
<note><grace/><pitch><step>D</step><octave>5</octave></pitch><type>eighth</type></note>
<note><pitch><step>C</step><octave>5</octave></pitch><duration>12</duration><type>half</type><dot/></note>
<note><pitch><step>E</step><octave>5</octave></pitch><duration>4</duration><tie type="start"/><type>quarter</type><lyric><text>FIX-LYRIC</text></lyric></note></measure>
<measure number="2"><attributes><key><fifths>2</fifths></key></attributes>
<note><pitch><step>E</step><octave>5</octave></pitch><duration>4</duration><tie type="stop"/><type>quarter</type></note>
<note><rest/><duration>12</duration></note></measure>
<measure number="3"><attributes><time><beats>3</beats><beat-type>4</beat-type></time></attributes>
<note><pitch><step>F</step><alter>1</alter><octave>5</octave></pitch><duration>12</duration><type>half</type><dot/></note></measure>
</part></score-partwise>
"""

if __name__ == "__main__":
    f = fresh("foreign")
    write_midi(f / "all.mid")
    text, gone, new, before, after = through(f, "all", f / "all.mid")
    print("notes", before, "->", after, "\nGONE\n ", "\n  ".join(map(str, gone)), "\nNEW\n ", "\n  ".join(map(str, new)), "\nSHOWN\n" + text)
    run(WS, "export", f / "all", "--out", f / "all.mgproj")
    print("stored with the song:", read_project(f / "all.mgproj")["metadata"])
    for name, extra in (("studio export", []), ("PLANTED, line given by hand", ["--licence", "FIX-COPYRIGHT"])):
        out = f / name.replace(" ", "-").replace(",", "")
        out.mkdir()
        code, text = run(WS, "studio", "export", "--project", f / "all", "--format", "mid", "--export-report", *extra, "--out", out)
        print(name, code, "| copyright in the file:", b"FIX-COPYRIGHT" in (out / "song.mid").read_bytes(), "| named in text or report:",
              any(w in text + (out / "song.mid.export_report.json").read_text() for w in ("FIX-COPYRIGHT", "copyright", "licence")))
    # Planted fault: the lyric is left out of the source; the check must list one lost event less.
    write_midi(f / "less.mid", ["lyric"])
    _, fewer, _, _, _ = through(f, "less", f / "less.mid")
    print("PLANTED (no lyric in the source): lost events", len(gone), "->", len(fewer), sorted(set(gone) - set(fewer)))

    for name, body in (("score", SCORE), ("score PLANTED without the grace note", "\n".join(l for l in SCORE.split("\n") if "<grace/>" not in l))):
        (f / "s.musicxml").write_text(body, encoding="utf-8")
        print("=====", name)
        for command in (("validate", f / "s.musicxml"), ("score-check", f / "s.musicxml")):
            print(command[0], *run(MG, *command))
    print("ws import of a score", *run(WS, "import", f / "s.musicxml", "--into", f / "score"))
