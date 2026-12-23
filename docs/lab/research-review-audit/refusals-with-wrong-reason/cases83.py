# R83: the inputs of refusals-with-wrong-reason.md. Every case: the refused call, a call that does what the message says, and a
# call that removes the true reason. python -I cases83.py WORKDIR BINDIR   writes WORKDIR/result83.json and result83.txt
import base64, json, os, shutil, struct, subprocess, sys
from pathlib import Path

here = Path(__file__).resolve().parent
work, bin_ = Path(sys.argv[1]), Path(sys.argv[2])
inp = work / "t"
shutil.rmtree(inp, ignore_errors=True)
inp.mkdir(parents=True)
MG, WS = str(bin_ / "midigenesis.exe"), str(bin_ / "midigenesis_ws.exe")
env = dict(os.environ, MIDIGENESIS_CONSENT_STORE=str(work / "consent.json"), QT_QPA_PLATFORM="offscreen")


def put(name, text):
    data = text if isinstance(text, bytes) else (text if isinstance(text, str) else json.dumps(text, indent=1)).encode()
    (inp / name).write_bytes(data)
    return name


# ---- note list
def notes(**change):
    n = {"schema": "mg.theory.notes/1", "ppq": 480, "meter": [4, 4], "key": {"tonic_pc": 0, "mode": "major"},
         "voices": [{"name": "S", "rank": 0, "range": [60, 81], "notes": [{"tick": 0, "dur": 480, "pitch": 72}, {"tick": 480, "dur": 480, "pitch": 74}]},
                    {"name": "B", "rank": 1, "range": [40, 60], "notes": [{"tick": 0, "dur": 480, "pitch": 48}, {"tick": 480, "dur": 480, "pitch": 50}]}]}
    n.update(change)
    return n


CH = {"tick": 0, "dur": 960, "root_pc": 0, "pcs": [0, 4, 7], "roman": "I"}
put("n-ok.json", notes())
put("n-meter.json", notes(meter=[3, 4]))
put("n-ppq.json", notes(ppq=960))
put("n-dorian.json", notes(key={"tonic_pc": 2, "mode": "dorian"}))
r = notes()
r["voices"][0]["rank"], r["voices"][1]["rank"] = 1, 2
put("n-rank.json", r)
put("n-chorddur.json", notes(chords=[dict(CH, dur=0)]))
put("n-chordtick.json", notes(chords=[dict(CH, tick=10, dur=0)]))
put("n-chordok.json", notes(chords=[CH]))
put("n-phrase.json", notes(chords=[CH], phrase_ends=[960]))
o = notes()
o["voices"][0]["notes"][1]["tick"] = 240
put("n-chordtone.json", o)
theory = lambda f: [WS, "studio", "theory", "check", "--notes", f, "--json"]

# ---- charts
funk, ind = (here / "inputs/funk-small.mgchart").read_text(), (here / "inputs/industrial-small.mgchart").read_text()
put("funk.mgchart", funk), put("ind.mgchart", ind)
put("i-swing.mgchart", ind.replace("KEY E", "SWING 60\nKEY E"))
put("i-swing-msg.mgchart", ind.replace('SECTION "Verse" bars=4\n', 'SECTION "Verse" bars=4\nSWING 60\n', 1))
put("i-swing-true.mgchart", "CHART 3\n" + ind.replace("KEY E", "SWING 60\nKEY E"))
put("f-lane.mgchart", funk.replace("SWING 56", "SWING 56\nLANE BASS channel=2 program=33"))
put("f-lane-msg.mgchart", funk.replace('SECTION "Verse" bars=4\n', 'SECTION "Verse" bars=4\nLANE BASS channel=2 program=33\n'))
put("f-lane-true.mgchart", "CHART 3\n" + funk.replace("SWING 56", "SWING 56\nLANE BASS channel=2 program=33"))
put("f-tab.mgchart", funk.replace("TEMPO 100", "TEMPO\t100"))
put("f-tab-msg.mgchart", funk.replace("TEMPO 100\n", "").replace('SECTION "Verse" bars=4\n', 'SECTION "Verse" bars=4\nTEMPO\t100\n'))
put("f-lower.mgchart", funk.replace("TEMPO 100", "tempo 100"))
put("f-lower-msg.mgchart", funk.replace("TEMPO 100\n", "").replace('SECTION "Verse" bars=4\n', 'SECTION "Verse" bars=4\ntempo 100\n'))
put("f-tempo.mgchart", funk.replace("TEMPO 100", "TEMPO 450"))
put("f-tempo-true.mgchart", funk.replace("TEMPO 100", "TEMPO 400"))
put("f-bars.mgchart", funk.replace('SECTION "Verse" bars=4', 'SECTION "Verse"'))
put("f-end.mgchart", funk.replace("1-4 bassV", "1-6 bassV", 1))
put("f-pat.mgchart", funk.replace("PAT bassV BASS", "PAT bassV BASSS"))
put("f-pat-msg.mgchart", funk.replace("PAT bassV BASS", "PAT bassV2 BASSS"))
many = " ".join(f"{i} 1 {40 + i % 24} 90" for i in range(4097))
take = lambda t: "CHART 3\n" + funk.replace("END OF SONG", f"TAKE BASS {t}\nEND OF SONG")
put("f-take.mgchart", take(many))
put("f-take-msg.mgchart", take(" ".join(many.split() + "4097 1 40 90".split())))
put("f-take-true.mgchart", take(" ".join(many.split()[:4096 * 4])))
put("f-chords.mgchart", funk.replace('SECTION "Verse" bars=4\n', 'SECTION "Verse" bars=4\nCHORDS 1-4 A7\n'))
put("f-chords-true.mgchart", "CHART 2\n" + funk.replace('SECTION "Verse" bars=4\n', 'SECTION "Verse" bars=4\nCHORDS 1-4 A7\n'))
export = lambda f, d="funk": [MG, "midi-export", f, "--dialect", d, "--out", "x.mid"]
extract = lambda f, s, l, *more: [MG, "chart-extract", f, "--dialect", "funk", "--section", s, "--lane", l, "--boundary-policy", "preserve", *more]

# ---- MIDI files
v = lambda n: bytes([n]) if n < 128 else bytes([(n >> 7) | 128, n & 127])
def smf(div=480, body=None, fmt=0, tracks=1, name=b""):
    ev = (b"\0\xff\x03" + bytes([len(name)]) + name if name else b"") + (body if body is not None else
         b"".join(b"\0\x90" + bytes([p, 90]) + v(480) + b"\x80" + bytes([p, 0]) for p in (60, 62, 64, 65))) + b"\0\xff\x2f\0"
    return b"MThd" + struct.pack(">IHHH", 6, fmt, tracks, div) + (b"MTrk" + struct.pack(">I", len(ev)) + ev) * tracks
put("m-ok.mid", smf()), put("m-960.mid", smf(960)), put("m-smpte.mid", smf(0xE728)), put("m-fmt2.mid", smf(fmt=2, tracks=2))
put("m-two.mid", smf(fmt=0, tracks=2)), put("m-riff.mid", b"RIFF" + struct.pack("<I", len(smf()) + 12) + b"RMIDdata" + struct.pack("<I", len(smf())) + smf())
put("m-hang.mid", smf(body=b"\0\x90\x3c\x5a\x83\x60\x90\x3e\x5a\x83\x60\x80\x3e\0"))

# ---- songs and plans
PLAN = 'MGL 1\nTITLE "T"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nTRACK BASS { ROLE bass ENGINE bass_walking }\n'
put("p.mgl", PLAN)


def run(argv):
    try:
        p = subprocess.run(argv, cwd=inp, env=env, capture_output=True, timeout=90)
    except subprocess.TimeoutExpired:
        return {"exit": "timeout", "text": ""}
    text = (p.stdout + b"\n" + p.stderr).decode("utf8", "replace").replace("\r", "")
    return {"exit": p.returncode, "text": text}


subprocess.run([MG, "generate", "--seed", "3", "--bars", "8", "--out", "song.mid", "--project", "song.mgproj"], cwd=inp, env=env, capture_output=True, timeout=90)
shutil.copy(inp / "song.mgproj", inp / "SONG2.MGPROJ")
subprocess.run([MG, "score-check", "song.mid"], cwd=inp, env=env, capture_output=True, timeout=90)
run(export("funk.mgchart")), os.replace(inp / "x.mid", inp / "funk.mid")

# ---- chart-write and chart-replace requests, suggest protection plans
SHA = __import__("hashlib").sha256(funk.encode()).hexdigest()
note = {"start": 0, "duration": 240, "pitch": 45, "velocity": 90}
req = lambda **k: dict({"dialect": "funk", "section": 1, "lane": "SYNB", "source_sha256": SHA, "notes": [note]}, **k)
put("w-ok.json", req()), put("w-sec.json", req(section=3)), put("w-late.json", req(notes=[dict(note, start=7680)]))
put("w-late-true.json", req(notes=[dict(note, start=7200)])), put("w-chan.json", req(notes=[dict(note, channel=2)]))
put("r-bad.json", '{"schema": "mg.chart.replace/1",\n "dialect": "funk",,}')
put("r-ok.json", {"schema": "mg.chart.replace/1", "dialect": "funk", "source_sha256": SHA, "scopes": [{"lane": "BASS", "section": 1, "notes": [note]}]})
put("l-lane.json", {"locks": [{"section": 1, "lane": "CLAV"}]}), put("l-index.json", {"locks": [{"section": 1, "lane": "CLAV", "index": 1}]})
put("b-bad.json", '{"schema": "midigenesis.batch", "jobs": [,]}'), put("b-schema.json", '{"schema": "midigenesis.batch", "jobs": []}')
put("s.musicxml", '<score-partwise version="4.0"/>')
write = lambda f, *more: [MG, "chart-write", f, "--base", "funk.mgchart", *more]
SUG = ["--reference-midi", "funk.mid", "--weights", "funk", "--lead"]
suggest = lambda d, l, *more, ref="funk.mid": [MG, "suggest", "funk.mgchart", "--reference-midi", ref, "--dialect", d, "--weights", "funk", "--lead", l, "--json", *more]
ws = lambda *a: [WS, *a]

# ---- more files: a byte order mark, archives and a backup folder
BOM = b"\xef\xbb\xbf"
put("b-chart.mgchart", BOM + funk.encode().split(b"\n", 1)[1]), put("b-chart-msg.mgchart", funk.split("\n", 1)[1]), put("b-notes.json", BOM + json.dumps(notes()).encode())
PLAN = 'MGL 1\nCOMPOSITION "T"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n'
put("p.mgl", PLAN), put("b-plan.mgl", BOM + PLAN.encode()), put("p-key.mgl", PLAN.replace("C_MAJOR", "C_MAJ")), put("p-lower.mgl", PLAN.replace("TEMPO", "tempo"))
put("camp.json", '{"schema": "midigenesis.campaign", "version": 1, "jobs": [,]}')
run([WS, "import", "song.mid", "--into", "w0"]), run([WS, "export", "w0", "--out", "a.mgarchive"]), run([WS, "backup", "w0", "--into", "bk"])
run([MG, "generate", "--seed", "2", "--bars", "8", "--meter", "3/4", "--out", "own34.mid"])
run([WS, "studio", "theory", "export-notes", "--input", "own34.mid", "--out", "own34.json", "--passage-id", "own"])
import zipfile  # noqa: E402
def rezip(name, method, folder=False):
    with zipfile.ZipFile(inp / "a.mgarchive") as a, zipfile.ZipFile(inp / name, "w", method) as b:
        for i in a.infolist():
            b.writestr(i.filename, a.read(i), method)
        if folder:
            b.writestr("assets/", b"")
rezip("a-lzma.mgarchive", zipfile.ZIP_LZMA), rezip("a-deflate.mgarchive", zipfile.ZIP_DEFLATED), rezip("a-stored.mgarchive", zipfile.ZIP_STORED), rezip("a-folder.mgarchive", zipfile.ZIP_STORED, True)
backup = next((p for p in (inp / "bk").iterdir() if p.is_dir()), inp / "bk")
shutil.copytree(backup, inp / "bk2")
(inp / "bk2/desktop.ini").write_text("[.ShellClassInfo]\n")
morph = lambda *a: [MG, "chart-morph", "funk.mgchart", "--dialect", "funk", "--section", "1", "--lane", "BASS", *a]

# id: (true reason, refused call, what the message says, what removes the reason); None = the message gives nothing to do
cases = {
    "T1 metre 3/4": ("only 4/4 is read", theory("n-meter.json"), None, theory("n-ok.json")),
    "T2 ppq 960": ("only 480 is read", theory("n-ppq.json"), None, theory("n-ok.json")),
    "T3 key mode dorian": ("only major and minor", theory("n-dorian.json"), None, theory("n-ok.json")),
    "T4 ranks 1 and 2": ("ranks count from 0 in list order", theory("n-rank.json"), None, theory("n-ok.json")),
    "T5 chord with dur 0": ("the length is 0", theory("n-chorddur.json"), theory("n-chordtick.json"), theory("n-chordok.json")),
    "T6 phrase end not on a chord": ("must be the start of a chord", theory("n-phrase.json"), None, theory("n-chordok.json")),
    "T7 notes overlap in a voice": ("notes of a voice may not overlap", theory("n-chordtone.json"), theory("n-ok.json"), theory("n-ok.json")),
    "C1 SWING, industrial": ("SWING needs CHART 3 here", export("i-swing.mgchart", "industrial"), export("i-swing-msg.mgchart", "industrial"), export("i-swing-true.mgchart", "industrial")),
    "C2 LANE without CHART 3": ("LANE needs CHART 3", export("f-lane.mgchart"), export("f-lane-msg.mgchart"), export("f-lane-true.mgchart")),
    "C3 TEMPO and a tab": ("a space must follow the word", export("f-tab.mgchart"), export("f-tab-msg.mgchart"), export("funk.mgchart")),
    "C4 tempo in small letters": ("words are in capitals", export("f-lower.mgchart"), export("f-lower-msg.mgchart"), export("funk.mgchart")),
    "C5 TEMPO 450": ("20 to 400", export("f-tempo.mgchart"), None, export("f-tempo-true.mgchart")),
    "C6 SECTION without bars": ("bars= is missing", export("f-bars.mgchart"), None, export("funk.mgchart")),
    "C7 bars 1-6 of 4": ("the section has 4 bars", export("f-end.mgchart"), export("funk.mgchart"), export("funk.mgchart")),
    "C8 PAT with lane BASSS": ("no such lane", export("f-pat.mgchart"), None, export("funk.mgchart")),
    "C9 TAKE of 4097 notes": ("a TAKE holds 4096 notes", export("f-take.mgchart"), export("f-take-msg.mgchart"), export("f-take-true.mgchart")),
    "C10 CHORDS without CHART 2": ("CHORDS needs CHART 2", export("f-chords.mgchart"), None, export("f-chords-true.mgchart")),
    "X1 extract a silent lane": ("the lane has no notes there", extract("funk.mgchart", "1", "SYNB"), None, extract("funk.mgchart", "1", "BASS")),
    "X2 extract section 3 of 2": ("the chart has 2 sections", extract("funk.mgchart", "3", "BASS"), None, extract("funk.mgchart", "2", "BASS")),
    "X3 extract, one bad line": ("line 3: TEMPO is above 400", extract("f-tempo.mgchart", "1", "BASS"), None, extract("f-tempo-true.mgchart", "1", "BASS")),
    "X4 write section 3 of 2": ("the chart has 2 sections", write("w-sec.json"), None, write("w-ok.json")),
    "X5 write a note after the section": ("start is past the section", write("w-late.json"), None, write("w-late-true.json")),
    "X6 write with field channel": ("no such field", write("w-chan.json"), write("w-ok.json"), write("w-ok.json")),
    "X7 notes from a 960 MIDI file": ("960 ticks", write("w-none.json", "--notes-from-midi", "m-960.mid"), None, write("w-none.json", "--notes-from-midi", "m-ok.mid")),
    "X8 replace, JSON mistake": ("line 2: a second comma", [MG, "chart-replace", "r-bad.json", "--base", "funk.mgchart"], None, [MG, "chart-replace", "r-ok.json", "--base", "funk.mgchart"]),
    "S1 suggest --dialect fonk": ("no such dialect", suggest("fonk", "BASS"), None, suggest("funk", "BASS")),
    "S2 suggest, MIDI file not there": ("the file is not there", suggest("funk", "BASS", ref="none.mid"), None, suggest("funk", "BASS")),
    "S3 suggest, lead BAS": ("no such lane", suggest("funk", "BAS"), None, suggest("funk", "BASS")),
    "S4 suggest, whole lane locked": ("index or id is missing", suggest("funk", "BASS", "--plan", "l-lane.json"), None, suggest("funk", "BASS", "--plan", "l-index.json")),
    "S5 suggest, chart with a bad line": ("line 3: TEMPO is above 400", [MG, "suggest", "f-tempo.mgchart", *SUG, "BASS", "--dialect", "funk"], None, suggest("funk", "BASS")),
    "M1 MGL plan to analyze": ("analyze does not read plans", [MG, "analyze", "p.mgl"], None, ws("studio", "analyze", "--input", "p.mgl", "--json")),
    "M2 chart to analyze": ("analyze does not read charts", [MG, "analyze", "funk.mgchart"], None, [MG, "analyze", "funk.mid"]),
    "M3 project named .MGPROJ": ("the ending must be in small letters", [MG, "analyze", "SONG2.MGPROJ"], None, [MG, "analyze", "song.mgproj"]),
    "M4 RIFF MIDI file": ("a MIDI file inside a RIFF file", [MG, "validate", "m-riff.mid"], None, [MG, "validate", "m-ok.mid"]),
    "M5 SMPTE time": ("SMPTE time is not read", [MG, "validate", "m-smpte.mid"], None, [MG, "validate", "m-ok.mid"]),
    "M6 MIDI format 2": ("format 2 is not read", [MG, "validate", "m-fmt2.mid"], None, [MG, "validate", "m-ok.mid"]),
    "M7 format 0 with 2 tracks": ("two tracks", [MG, "validate", "m-two.mid"], None, [MG, "validate", "m-ok.mid"]),
    "M8 batch file, JSON mistake": ("a comma too many", [MG, "batch", "b-bad.json", "--dir", "bd"], None, [MG, "batch", "b-schema.json", "--dir", "bd"]),
    "M9 analyze a part that is not there": ("no part of this name", [MG, "analyze", "song.mid", "--melody-track", "Lead"], None, [MG, "analyze", "song.mid", "--melody-track", "lead"]),
    "W1 import a MusicXML score": ("import does not read scores", ws("import", "s.musicxml", "--into", "w1"), ws("import", "s.musicxml", "--into", "w1b", "--format", "midi"), None),
    "W2 import --format xml": ("no such format", ws("import", "song.mid", "--into", "w2", "--format", "xml"), ws("import", "song.mid", "--into", "w2b", "--format", "midi"), ws("import", "song.mid", "--into", "w2c")),
    "C11 chart with a byte order mark": ("three unseen bytes before line 1", export("b-chart.mgchart"), None, export("b-chart-msg.mgchart")),
    "T8 note list with a byte order mark": ("three unseen bytes at the start", theory("b-notes.json"), None, theory("n-ok.json")),
    "G1 MGL plan with a byte order mark (control: is read)": ("three unseen bytes at the start", [MG, "mgl", "validate", "b-plan.mgl"], None, [MG, "mgl", "validate", "p.mgl"]),
    "G2 MGL KEY C_MAJ": ("no such scale", [MG, "mgl", "validate", "p-key.mgl"], None, [MG, "mgl", "validate", "p.mgl"]),
    "G3 MGL tempo in small letters": ("words are in capitals", [MG, "mgl", "validate", "p-lower.mgl"], [MG, "mgl", "validate", "p.mgl"], [MG, "mgl", "validate", "p.mgl"]),
    "X9 morph without a seed": ("the seed is missing", morph("--strategy", "motif_repetition"), None, morph("--strategy", "motif_repetition", "--seed", "1")),
    "K1 generate --key C:foo": ("no such scale", [MG, "generate", "--key", "C:foo", "--out", "x.mid"], None, [MG, "generate", "--key", "C:minor", "--out", "x.mid"]),
    "K2 analyze a folder": ("it is a folder", [MG, "analyze", "bk"], None, [MG, "analyze", "song.mid"]),
    "K3 campaign, JSON mistake": ("a comma too many", [MG, "campaign", "camp.json", "--dir", "cd"], None, None),
    "A1 archive packed with LZMA": ("only stored and DEFLATE are read", ws("restore", "a-lzma.mgarchive", "--into", "r1"), ws("restore", "a-stored.mgarchive", "--into", "r1"), ws("restore", "a-deflate.mgarchive", "--into", "r1")),
    "A2 archive with a folder entry": ("made again by another ZIP program", ws("restore", "a-folder.mgarchive", "--into", "r1"), None, ws("restore", "a-stored.mgarchive", "--into", "r1")),
    "A3 backup folder with desktop.ini": ("one more file, desktop.ini", ws("restore", "bk2", "--into", "r1"), None, ws("restore", str(backup.relative_to(inp)), "--into", "r1")),
    "T9 the program's own 3/4 list": ("only 4/4 is read", theory("own34.json"), None, None),
    "L1 chart analyze, lead BAS": ("no such lane", ws("studio", "chart", "analyze", "funk.mgchart", "--dialect", "funk", "--weights", "funk", "--lead-lane", "BAS", "--json"), None,
                                   ws("studio", "chart", "analyze", "funk.mgchart", "--dialect", "funk", "--weights", "funk", "--lead-lane", "BASS", "--json")),
    "K4 render to s.mp3 (not a refusal)": ("writes WAV bytes under the name .mp3", [MG, "render", "m-ok.mid", "--out", "s.mp3"], None, None),
    "W3 studio theory chek": ("theory chek is not a command", ws("studio", "theory", "chek", "--input", "song.mid"), None, ws("studio", "theory", "check", "--input", "song.mid", "--json")),
}
put("w-none.json", {k: x for k, x in req().items() if k != "notes"})

out = {}
for name, (true, bad, msg, fix) in cases.items():
    row = {"true": true}
    for key, argv in (("refused", bad), ("as_message", msg), ("true_fix", fix)):
        if argv is None:
            continue
        runs = []
        for _ in range(2):
            for d in ("w1", "w1b", "w2", "w2b", "w2c", "bd", "cd", "r1", "x.mid"):
                p = inp / d
                shutil.rmtree(p, ignore_errors=True) if p.is_dir() else p.unlink(missing_ok=True)
            runs.append(run(argv))
        lines = [x for x in runs[0]["text"].split("\n") if x.strip()]
        said = [x for x in lines if '"outcome"' in x or '"message"' in x or '"error"' in x or "error" in x.lower() or "refus" in x.lower()] or lines
        row[key] = {"argv": " ".join([Path(argv[0]).name] + argv[1:]), "exit": runs[0]["exit"], "same": runs[0] == runs[1], "says": [x.strip()[:330] for x in said[:4]]}
    out[name] = row
(work / "result83.json").write_text(json.dumps(out, indent=1), encoding="utf8")
with open(work / "result83.txt", "w", encoding="utf8", newline="\n") as f:
    for name, row in out.items():
        f.write(f"{name}   (true reason: {row['true']})\n")
        for key in ("refused", "as_message", "true_fix"):
            if key in row:
                r = row[key]
                f.write(f"  {key}: {r['argv']}\n    exit {r['exit']}{'' if r['same'] else '  NOT THE SAME TWICE'}\n")
                f.writelines(f"    {x}\n" for x in r["says"])
print("cases", len(out), "not same", [n for n, r in out.items() for k in r if k != "true" and not r[k]["same"]])
