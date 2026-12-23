"""Do the role marks carry a melody that is known only by its theme tags? (group R98)
python -I themes.py WS_PROGRAM CORE_PROGRAM E64_ROWS_JSON WORK_FOLDER PROJECT...
Each PROJECT is a song without a lead role but with theme tags (causes.py writes them as guessed/song.mgproj)."""
import importlib.util, os, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
program, core, rows, work = (os.path.abspath(a) for a in sys.argv[1:5]); projects = sys.argv[5:]
sys.argv = ["causes.py", program, work, rows, work]
spec = importlib.util.spec_from_file_location("causes", os.path.join(here, "causes.py"))
c = importlib.util.module_from_spec(spec); spec.loader.exec_module(c)
for number, project in enumerate(projects):
    project, folder = os.path.abspath(project), os.path.join(work, f"themes-{number}")
    song = c.load(project)
    print(project.split(os.sep)[-3], "roles", [t["role"] for t in song["tracks"]], "theme tags", sum(bool(n[7]) for t in song["tracks"] for n in t["notes"]))
    base = c.analyse(project)[0]
    role_marks = c.export(project, folder + "/role-marks", "mid", "--song-marks")[0]
    subprocess.run([core, "midi-export", project, "--dir", folder + "/both-marks", "--name", "song", "--song-marks", "--plan-marks"],
                   capture_output=True, stdin=subprocess.DEVNULL, timeout=300, check=True)
    both_marks = next(os.path.join(f, n) for f, _, names in os.walk(folder + "/both-marks") for n in names if n == "song.mid")
    for label, path in (("role marks", role_marks), ("role and plan marks", both_marks)):
        values, said = c.analyse(path)
        names = c.moved(base, values)
        print(f"  {label}: {sum(m in c.MARKED for m in names)} of the 39 moved, others {[m for m in names if m not in c.MARKED]}, said {said}")
