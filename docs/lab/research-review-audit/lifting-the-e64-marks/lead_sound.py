"""Generator songs whose lead gets a sound that a plain import does not read as a lead: how many of the 39 are then at risk?
With LEADS = 2 one more part (the last one that is no bass and no drums) becomes a lead as well. (group R98)
python -I lead_sound.py WS_PROGRAM CORE_PROGRAM E64_ROWS_JSON WORK_FOLDER LEADS PROJECT..."""
import importlib.util, os, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
program, core, rows, work = (os.path.abspath(a) for a in sys.argv[1:5]); leads, projects = int(sys.argv[5]), sys.argv[6:]
sys.argv = ["causes.py", program, work, rows, work]
spec = importlib.util.spec_from_file_location("causes", os.path.join(here, "causes.py"))
c = importlib.util.module_from_spec(spec); spec.loader.exec_module(c)
risk = set()
for number, project in enumerate(projects):
    folder = os.path.join(work, f"sound-{number}")
    song = c.load(project); c.trim(song)
    if leads == 2:
        [t for t in song["tracks"] if t["role"] not in ("lead", "bass", "drums")][-1]["role"] = "lead"
    for t in song["tracks"]:
        t["notes"].sort(key=lambda n: (n[1], n[3], n[0]))  # the program's own order
        if t["role"] == "lead": t["program"] = 40  # violin
    base = c.save(song, folder + "/song.mgproj"); values = c.analyse(base)[0]
    plain = c.export(base, folder + "/plain", "mid")[0]
    subprocess.run([core, "midi-export", base, "--dir", folder + "/marks", "--name", "song", "--song-marks", "--plan-marks"],
                   capture_output=True, stdin=subprocess.DEVNULL, timeout=300, check=True)
    marks = next(os.path.join(f, n) for f, _, names in os.walk(folder + "/marks") for n in names if n == "song.mid")
    at_risk = {m for m in c.moved(values, c.analyse(plain)[0]) if m in c.MARKED}; risk |= at_risk
    source = lambda v: v["melody.range_usage"]["explanation"].split("[")[-1]
    print("  ", source(values), "->", source(c.analyse(plain)[0]))
    print(f"{number}: at risk {len(at_risk)}, moved with all marks (all metrics): {c.moved(values, c.analyse(marks)[0])}")
print("at risk in one song or more:", len(risk), "| never:", sorted(set(c.MARKED) - risk))
