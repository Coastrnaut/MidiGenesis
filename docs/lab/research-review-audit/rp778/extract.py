"""RP-778: write the old Python and the current step lists, file by file, from Git into the work folder."""
import subprocess
from pathlib import Path

W = Path("C:/GIT/MidiGenesis-tmp/research-r/chk-r75")
COMMON = ["stats.py", "corpus.py", "corpus_sources.json", "smf.py", "validity.py", "run_experiment.py", "freeze.py"]
OLD = {"e04": "99dda71f1ebf17ad19cbc2432b65c1cd21e594d8", "e17": "d95a6d4e2ac5d345d15d1d5f59b1ad2ebd55faf7",
       "e44": "dfef02cdba6669f8ec4c95bb63091f7e72e209f5", "e50": "19d282eb1d8c339f3a994fb4cb1cc9d2f7f16ffa",
       "e51": "ec7de4f1dcdef26eecbf330fe19ccde4c4d9be7a"}
NEW = "1996e5c352"


def put(rev, name, folder):
    r = subprocess.run(["git", "show", f"{rev}:scripts/experiments/{name}"], capture_output=True)
    if r.returncode == 0:
        p = W / folder / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(r.stdout)
    else:
        print("absent:", rev[:10], name)


for e, rev in OLD.items():
    for n in [f"{e}/analysis.py", "theory_reference/theory_reference.py"] + COMMON:
        put(rev, n, f"old-{e}")
for n in [f"{e}/analysis.py" for e in OLD] + ["theory_reference/theory_reference.py"] + COMMON:
    put(NEW, n, "new")
