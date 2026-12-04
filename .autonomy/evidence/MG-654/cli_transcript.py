"""MG-654 (R6-025) CLI transcript: drives the real midigenesis_ws on a fresh fixture workspace (offline, no provider).

Usage: python -I cli_transcript.py <midigenesis_ws.exe> <mgl source> <work dir> <transcript out>
Imports a small MGL song, creates a draft branch `idea`, edits one note on `idea` and another on `main` through the
mg.workspace.command/1 contract, then records: merge preview, apply with the previewed token, a stale apply after main
moved, and a both-changed conflict refusal. Exit 0 when every step had the contract's exit code.
"""
import json
import pathlib
import shutil
import subprocess
import sys

exe, mgl, work, out = sys.argv[1:5]
work = pathlib.Path(work)
shutil.rmtree(work, ignore_errors=True)
work.mkdir(parents=True)
lines = []
ok = True


def run(args, expect, stdin=None, summary=None):
    global ok
    p = subprocess.run([exe] + args, input=stdin, capture_output=True, text=True)
    shown = " ".join(a if " " not in a else '"%s"' % a for a in ["midigenesis_ws"] + args)
    lines.append("$ " + shown)
    lines.append(summary(p.stdout) if summary and p.returncode == 0 else p.stdout.rstrip())
    if p.stderr.strip():
        lines.append("[stderr] " + p.stderr.strip())
    lines.append("[exit %d, expected %d]" % (p.returncode, expect))
    lines.append("")
    if p.returncode != expect:
        ok = False
    return p


def command(ws, req):
    def brief(out):  # full snapshots are large: keep the command, the outcome and the token only
        r = json.loads(out).get("result", {})
        tok = r.get("token") if isinstance(r.get("token"), str) else "-"
        return "[%s] ok, token %s" % (req["command"], tok)
    p = run(["command", str(ws), "--request", "-"], 0, json.dumps(req), brief)
    return json.loads(p.stdout)["result"]


def edit(ws, branch, bar_index, delta, reason):
    snap = command(ws, {"schema": "mg.workspace.command/1", "command": "snapshot.read", "params": {"branch": branch}})
    score = snap["score"]
    note = score["tracks"][0]["notes"][bar_index]  # [id, start, duration, pitch, velocity, ...]
    note[3] = note[3] + delta
    return command(ws, {"schema": "mg.workspace.command/1", "command": "change.commit",
                        "params": {"branch": branch, "base": snap["token"], "kind": "manual_edit", "reason": reason, "score": score}})


ws = work / "song"
run(["import", mgl, "--into", str(ws), "--format", "mgl", "--title", "MG-654 transcript"], 0)
command(ws, {"schema": "mg.workspace.command/1", "command": "branch.create", "params": {"name": "idea", "kind": "draft", "from": "main"}})
edit(ws, "idea", 0, 2, "idea: first note up")
edit(ws, "main", 1, -1, "main: second note down")
pv = run(["merge", str(ws), "--from", "idea", "--into", "main", "--json"], 0)
token = json.loads(pv.stdout)["target"]["token"]
run(["merge", str(ws), "--from", "idea", "--into", "main", "--base", token, "--apply", "--json"], 0)
# Stale: a second draft, main moves after the preview, the old token is refused.
command(ws, {"schema": "mg.workspace.command/1", "command": "branch.create", "params": {"name": "idea2", "kind": "draft", "from": "main"}})
edit(ws, "idea2", 2, 3, "idea2: third note up")
pv2 = run(["merge", str(ws), "--from", "idea2", "--into", "main", "--json"], 0)
old = json.loads(pv2.stdout)["target"]["token"]
edit(ws, "main", 3, 1, "main: fourth note up")
run(["merge", str(ws), "--from", "idea2", "--into", "main", "--base", old, "--apply", "--json"], 7)
# Conflict: idea3 and main change the same note differently.
command(ws, {"schema": "mg.workspace.command/1", "command": "branch.create", "params": {"name": "idea3", "kind": "draft", "from": "main"}})
edit(ws, "idea3", 0, 5, "idea3: first note up 5")
edit(ws, "main", 0, -5, "main: first note down 5")
pv3 = run(["merge", str(ws), "--from", "idea3", "--into", "main", "--json"], 0)
run(["merge", str(ws), "--from", "idea3", "--into", "main", "--base", json.loads(pv3.stdout)["target"]["token"], "--apply", "--json"], 7)
run(["history", str(ws), "--limit", "6"], 0)

fixtures = pathlib.Path(mgl).parent
text = "\n".join(lines).replace(str(work), "<work>").replace(fixtures.as_posix(), "<fixtures>").replace(str(fixtures), "<fixtures>") + "\n"
pathlib.Path(out).write_text(text, encoding="utf-8")
print("cli_transcript: %s" % ("OK" if ok else "FAILED"))
sys.exit(0 if ok else 1)
