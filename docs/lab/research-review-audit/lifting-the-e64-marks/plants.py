"""Planted faults that the draft entry's comparison has to catch, tried on one song (group R98).
python -I plants.py WS_PROGRAM E64_ROWS_JSON WORK_FOLDER PROJECT (a song whose overlaps are already trimmed)"""
import importlib.util, json, os, sys

here = os.path.dirname(os.path.abspath(__file__))
program, rows, work, project = (os.path.abspath(a) for a in sys.argv[1:5])
sys.argv = ["causes.py", program, work, rows, work]
spec = importlib.util.spec_from_file_location("causes", os.path.join(here, "causes.py"))
c = importlib.util.module_from_spec(spec); spec.loader.exec_module(c)
base = c.analyse(project)[0]


def longest(song, role):
    return max((n for t in song["tracks"] if t["role"] == role for n in t["notes"]), key=lambda n: n[2])


def tick(song): longest(song, "pad")[2] -= 1
def tick_later(song): n = longest(song, "pad"); n[1] += 1; n[2] -= 1
def short(song): longest(song, "pad")[2] -= 480
def lead_pitch(song): longest(song, "lead")[3] += 1
def lead_role(song): next(t for t in song["tracks"] if t["role"] == "lead")["role"] = "chords"
def pad_role(song): next(t for t in song["tracks"] if t["role"] == "pad")["role"] = "strings"
def nothing(song): pass


for plant in (nothing, tick, tick_later, short, lead_pitch, lead_role, pad_role):
    song = c.load(project); plant(song)
    got = c.analyse(c.save(song, os.path.join(work, plant.__name__, "song.mgproj")))[0]
    names = [m for m in c.moved(base, got) if m in c.MARKED]
    above = [m for m in names if base[m]["unknown"] or got[m]["unknown"] or abs(base[m]["value"] - got[m]["value"]) > 1e-9]
    print(f"{plant.__name__}: {len(names)} of the 39 moved, {len(above)} by more than 1e-9", names if len(names) < 9 else "")
