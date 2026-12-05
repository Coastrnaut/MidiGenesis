#!/usr/bin/env python3
"""MG-865 (R6-289) parity driver (evidence only; run with `python -I` before the replaced files are deleted).

Part A, the check: scripts/owner_scripts_check.py (old, copied into a planted tree built from `git show <base>:` so its
root is that tree) beside `mg_repo_check owner-scripts` (new, on a tree built from the working copy) on the current
tree, on the self-tests and on every planted negative case of the old check. Defect lines are the `ERROR ` lines,
sorted, with each owner script name replaced by its role (`<gpu-console>`, `<midi-device>`), because the old rules
name the PowerShell files and the new ones the CMake files that replace them; the Hyper-V lines are compared verbatim.
Part B, the runners: each PowerShell runner beside its CMake successor on dry runs and negative paths, in a scratch
folder under the slot's out/ (stand-in REAPER, scratch APPDATA, empty build folder). Exit codes, the key output line
and the files left behind are recorded; intended differences are named.

Writes parity.md beside this file and tests/repo_check/parity/r6-289.json (Part A; exit codes, defect counts and the
first 16 hex digits of the sha256 of the sorted, role-normalised defect lines).

  python -I parity_run.py <repo root> <mg_repo_check> <mg_owner_standin> <base revision>
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(sys.argv[1]).resolve()
EXE = Path(sys.argv[2]).resolve()
STANDIN = Path(sys.argv[3]).resolve()
BASE = sys.argv[4]
HERE = Path(__file__).resolve().parent
SCRATCH = ROOT / "out" / "mg865" / "parity"
PY = sys.executable
CMAKE = shutil.which("cmake")
PS = shutil.which("powershell")

ROLE = [("scripts/owner/gpu-console-check.ps1", "<gpu-console>"), ("cmake/owner/gpu_console_check.cmake", "<gpu-console>"),
        ("gpu-console-check.ps1", "<gpu-console>"), ("scripts/owner/midi-device-check.ps1", "<midi-device>"),
        ("cmake/owner/midi_device_check.cmake", "<midi-device>"), ("midi-device-check.ps1", "<midi-device>")]


def redact(s):
    for k in ("USERPROFILE", "LOCALAPPDATA", "APPDATA", "TEMP", "TMP"):
        v = os.environ.get(k)
        if v:
            s = s.replace(v, f"%{k}%").replace(v.replace("\\", "/"), f"%{k}%")
    return s.replace(str(SCRATCH), "<SCRATCH>").replace(str(SCRATCH).replace("\\", "/"), "<SCRATCH>").replace(
        str(ROOT), "<SLOT>").replace(str(ROOT).replace("\\", "/"), "<SLOT>")


def run(argv, env=None, timeout=600):
    e = dict(os.environ)
    if env:
        e.update(env)
    if argv and Path(argv[0]).stem.lower() == "powershell":
        for k in [k for k in e if k.upper() == "PSMODULEPATH"]:
            del e[k]
    r = subprocess.run(argv, capture_output=True, text=True, encoding="utf-8", errors="replace", env=e, timeout=timeout,
                       stdin=subprocess.DEVNULL)
    return r.returncode, (r.stdout + r.stderr).splitlines()


def norm(line):
    for a, b in ROLE:
        line = line.replace(a, b)
    return line


def defects(lines):
    return sorted(norm(l) for l in lines if l.startswith("ERROR "))


def verdict(rc, lines):
    d = defects(lines)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}


def git_show(rev, rel):
    r = subprocess.run(["git", "-C", str(ROOT), "show", f"{rev}:{rel}"], capture_output=True, check=True)
    return r.stdout


OLD_FILES = ["scripts/owner/owner-common.ps1", "scripts/owner/gpu-console-check.ps1", "scripts/owner/hyperv-clean-vm.ps1",
             "scripts/owner/midi-device-check.ps1", "docs/lab/owner/owner-validation.md", "scripts/owner_scripts_check.py"]
NEW_FILES = ["cmake/owner/owner_common.cmake", "cmake/owner/reaper_import.cmake", "cmake/owner/ableton_import.cmake",
             "cmake/owner/gpu_console_check.cmake", "cmake/owner/midi_device_check.cmake",
             "scripts/owner/hyperv-clean-vm.ps1", "docs/guides/daw-compatibility.md",
             "docs/lab/owner/owner-validation.md", "docs/lab/engineering/release/packaging.md"]


def old_tree(name, mutate=None):
    root = SCRATCH / "a" / f"old-{name}"
    shutil.rmtree(root, ignore_errors=True)
    for rel in OLD_FILES:
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / rel).write_bytes(git_show(BASE, rel))
    (root / "CMakePresets.json").write_text("{}\n")
    if mutate:
        mutate(root)
    return root


def new_tree(name, mutate=None):
    root = SCRATCH / "a" / f"new-{name}"
    shutil.rmtree(root, ignore_errors=True)
    for rel in NEW_FILES:
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / rel, root / rel)
    (root / "CMakePresets.json").write_text("{}\n")
    if mutate:
        mutate(root)
    return root


def edit(rel, old, new, count=1):
    def f(root):
        p = root / rel
        s = p.read_bytes().decode("utf-8-sig").replace("\r\n", "\n")
        assert old in s, (rel, old)
        p.write_text(s.replace(old, new, count if count else -1), encoding="utf-8", newline="\n")
    return f


def delete(rel):
    return lambda root: (root / rel).unlink()


def run_old(root, *args):
    return run([PY, "-I", str(root / "scripts" / "owner_scripts_check.py"), *args])


def run_new(root, *args):
    return run([str(EXE), "owner-scripts", "--root", str(root), *args])


HV = "scripts/owner/hyperv-clean-vm.ps1"
STOP = "$ErrorActionPreference = 'Stop'"
CASES = [  # name, old mutation, new mutation
    ("hyperv_invoke_expression", edit(HV, STOP, STOP + "\nInvoke-Expression $x"), edit(HV, STOP, STOP + "\nInvoke-Expression $x")),
    ("hyperv_profile_path", edit(HV, STOP, STOP + "\n# C:\\Users\\someone\\x"), edit(HV, STOP, STOP + "\n# C:\\Users\\someone\\x")),
    ("hyperv_unguarded_remove_vm", edit(HV, STOP, STOP + "\nRemove-VM -Name a"), edit(HV, STOP, STOP + "\nRemove-VM -Name a")),
    ("hyperv_download_not_gated", edit(HV, "elseif ($AcceptDownload)", "elseif ($true)"),
     edit(HV, "elseif ($AcceptDownload)", "elseif ($true)")),
    ("hyperv_no_license_precondition", edit(HV, "-AcceptEvaluationLicense given", "-AcceptEvaluationLicense"),
     edit(HV, "-AcceptEvaluationLicense given", "-AcceptEvaluationLicense")),
    ("hyperv_no_turnoff", edit(HV, "Stop-VM -Name $VmName -TurnOff", "Stop-VM -Name $VmName", 0),
     edit(HV, "Stop-VM -Name $VmName -TurnOff", "Stop-VM -Name $VmName", 0)),
    ("hyperv_no_dryrun", edit(HV, "[switch]$DryRun", "[switch]$Dry"), edit(HV, "[switch]$DryRun", "[switch]$Dry")),
    ("gpu_late_refusal",
     edit("scripts/owner/gpu-console-check.ps1", "if ($session.Remote) {\n    Write-Host \"REFUSED",
          "Invoke-OwnerRenderBenchmarks\nif ($session.Remote) {\n    Write-Host \"REFUSED"),
     edit("cmake/owner/gpu_console_check.cmake", "if(remote)\n    owner_say(\"REFUSED",
          "owner_run_benchmarks()\nif(remote)\n    owner_say(\"REFUSED")),
    ("gpu_software_gl", edit("scripts/owner/gpu-console-check.ps1", "'QT_OPENGL' = 'desktop'", "'QT_OPENGL' = 'software'"),
     edit("cmake/owner/gpu_console_check.cmake", "set(ENV{QT_OPENGL} \"desktop\")", "set(ENV{QT_OPENGL} \"software\")")),
    ("midi_kind_unlabelled", edit("scripts/owner/midi-device-check.ps1", "ValidateSet('physical', 'virtual')", "ValidateSet('any')"),
     edit("cmake/owner/midi_device_check.cmake", "^(physical|virtual)$", "^(.*)$")),
    ("doc_misses_gpu_check", edit("docs/lab/owner/owner-validation.md", "gpu-console-check.ps1", "the GPU script", 0),
     edit("docs/lab/owner/owner-validation.md", "cmake/owner/gpu_console_check.cmake", "the GPU script", 0)),
    ("gpu_script_missing", delete("scripts/owner/gpu-console-check.ps1"), delete("cmake/owner/gpu_console_check.cmake")),
]
NEW_ONLY = [
    ("stray_ps1_in_daw", lambda r: ((r / "scripts/daw").mkdir(parents=True, exist_ok=True),
                                    (r / "scripts/daw/run_reaper_import.ps1").write_text("x\n"))),
    ("cmake_calls_powershell", edit("cmake/owner/owner_common.cmake", "include_guard(GLOBAL)",
                                    "include_guard(GLOBAL)\nexecute_process(COMMAND powershell -NoProfile)")),
    ("cmake_downloads", edit("cmake/owner/ableton_import.cmake", "include(", "file(DOWNLOAD https://example.org/x x)\ninclude(")),
    ("reaper_no_dry_run", edit("cmake/owner/reaper_import.cmake", "reaper_import: DRY RUN OK", "reaper_import: ok")),
    ("daw_guide_names_deleted", edit("docs/guides/daw-compatibility.md", "cmake/owner/reaper_import.cmake",
                                     "scripts/daw/run_reaper_import.ps1", 0)),
    ("hyperv_dot_sources_deleted_helper", edit(HV, STOP, STOP + "\n. (Join-Path $PSScriptRoot 'owner-common.ps1')")),
]


def part_a():
    cases = []

    def record(case, old, new):
        (orc, ol), (nrc, nl) = old, new
        cases.append({"case": case, "old": verdict(orc, ol), "new": verdict(nrc, nl), "old_lines": defects(ol),
                      "new_lines": defects(nl), "old_last": redact(ol[-1]) if ol else "", "new_last": redact(nl[-1]) if nl else ""})

    record("current-tree", run_old(old_tree("current")), run_new(new_tree("current")))
    record("self-test", run_old(old_tree("selftest"), "--self-test"), run_new(new_tree("selftest"), "--self-test"))
    for name, om, nm in CASES:
        record(name, run_old(old_tree(name, om)), run_new(new_tree(name, nm)))
    extra = []
    for name, nm in NEW_ONLY:
        rc, lines = run_new(new_tree(name, nm))
        extra.append({"case": name, "exit": rc, "lines": defects(lines)})
    return cases, extra


# ---------------------------------------------------------------- Part B: runners
def ps(script, *args, env=None):
    return run([PS, "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File", str(ROOT / script), *args], env=env)


def cm(script, defs, env=None):
    return run([CMAKE, *[f"-D{k}={v}" for k, v in defs.items()], "-P", str(ROOT / "cmake" / "owner" / script)], env=env)


def key_line(lines, needles):
    for l in lines:
        if any(n in l for n in needles):
            return redact(l.strip())
    return redact(lines[-1].strip()) if lines else ""


def part_b():
    B = SCRATCH / "b"
    shutil.rmtree(B, ignore_errors=True)
    B.mkdir(parents=True)
    rows = []
    empty = B / "emptybuild"
    empty.mkdir()
    ev = B / "evidence"
    console = {"SESSIONNAME": "Console"}
    rdp = {"SESSIONNAME": "RDP-Tcp#0"}

    def row(case, old, new, needles, left=None, note="same"):
        (orc, ol), (nrc, nl) = old, new
        rows.append({"case": case, "old_exit": orc, "new_exit": nrc, "old": key_line(ol, needles), "new": key_line(nl, needles),
                     "left": left or "", "note": note})

    def ev_state():
        return "evidence written" if ev.exists() and any(ev.rglob("*")) else "no evidence"

    # GPU console check
    old = ps("scripts/owner/gpu-console-check.ps1", "-DryRun", "-BuildDir", str(empty), "-EvidenceRoot", str(ev), env=console)
    new = cm("gpu_console_check.cmake", {"DRY_RUN": "ON", "BUILD_DIR": empty, "EVIDENCE_ROOT": ev}, env=console)
    row("gpu dry run (console)", old, new, ["DRY RUN OK"], ev_state())
    old = ps("scripts/owner/gpu-console-check.ps1", "-BuildDir", str(empty), "-EvidenceRoot", str(ev), env=rdp)
    new = cm("gpu_console_check.cmake", {"BUILD_DIR": empty, "EVIDENCE_ROOT": ev}, env=rdp)
    row("gpu real run, Remote Desktop session", old, new, ["REFUSED"], ev_state())
    old = ps("scripts/owner/gpu-console-check.ps1", "-BuildDir", str(empty), "-EvidenceRoot", str(ev), env=console)
    new = cm("gpu_console_check.cmake", {"BUILD_DIR": empty, "EVIDENCE_ROOT": ev}, env=console)
    row("gpu real run, tools not built", old, new, ["not found", "REFUSED", "evidence"], ev_state(),
        "intended difference (accepted loss): the old script also asked Windows (SM_REMOTESESSION), which reports this "
        "host as remote even with SESSIONNAME=Console, so it refused (exit 3); the new script reads only SESSIONNAME "
        "(no Win32), finds no RDP- name and reports the missing tools (exit 2). In a real Remote Desktop session Windows "
        "sets SESSIONNAME=RDP-Tcp#N, which the new script refuses (row above)")
    # MIDI device check
    old = ps("scripts/owner/midi-device-check.ps1", "-DryRun", "-Kind", "virtual", "-RoundTrip", "-BuildDir", str(empty),
             "-EvidenceRoot", str(ev))
    new = cm("midi_device_check.cmake", {"DRY_RUN": "ON", "KIND": "virtual", "ROUND_TRIP": "ON", "BUILD_DIR": empty,
                                         "EVIDENCE_ROOT": ev})
    row("midi dry run", old, new, ["DRY RUN OK"], ev_state())
    old = ps("scripts/owner/midi-device-check.ps1", "-NoPrompt", "-BuildDir", str(empty), "-EvidenceRoot", str(ev))
    new = cm("midi_device_check.cmake", {"BUILD_DIR": empty, "EVIDENCE_ROOT": ev})
    row("midi real run, probe not built", old, new, ["not found"], ev_state())
    old = ps("scripts/owner/midi-device-check.ps1", "-Kind", "usb", "-BuildDir", str(empty), "-EvidenceRoot", str(ev))
    new = cm("midi_device_check.cmake", {"KIND": "usb", "BUILD_DIR": empty, "EVIDENCE_ROOT": ev})
    row("midi kind other than physical/virtual", old, new, ["ValidateSet", "physical or virtual", "does not belong"], ev_state())

    # REAPER runner with the stand-in
    jobs = B / "jobs.tsv"
    jobs.write_text("in.mid\tout.json\n")

    def reaper(tag, mode, timeout=None, reaper_path=None):
        marker_o, marker_n = B / f"r-{tag}-old.marker", B / f"r-{tag}-new.marker"
        rp = str(reaper_path or STANDIN)
        oargs = ["-Reaper", rp, "-Jobs", str(jobs), "-OutDir", str(B / f"r-{tag}-old")]
        ndefs = {"REAPER": rp, "JOBS": jobs, "OUT_DIR": B / f"r-{tag}-new"}
        if timeout:
            oargs += ["-TimeoutSeconds", str(timeout)]
            ndefs["TIMEOUT"] = timeout
        old = ps("scripts/daw/run_reaper_import.ps1", *oargs, env={"MG_STANDIN_MARKER": str(marker_o), "MG_STANDIN_MODE": mode})
        new = cm("reaper_import.cmake", ndefs, env={"MG_STANDIN_MARKER": str(marker_n), "MG_STANDIN_MODE": mode})
        started = f"started old {marker_o.exists()}, new {marker_n.exists()}"
        return old, new, started

    o, n, s = reaper("done", "reaper-done")
    row("reaper: stand-in writes the done marker and exits", o, n, ["outcome"], s,
        "intended: the old runner checks 'process exited' before 'done marker' (REAPER never exited by itself, the runner "
        "killed it), so a fast exit after the marker counts as failure; the new import script quits REAPER itself, so "
        "the done marker decides")
    o, n, s = reaper("exit", "exit")
    row("reaper: exits without done marker", o, n, ["outcome"], s)
    o, n, s = reaper("slow", "sleep", timeout=2)
    row("reaper: timeout (2 s) while REAPER runs", o, n, ["outcome"], s)
    o, n, s = reaper("cap", "exit", timeout=301)
    row("reaper: timeout above the 300 s cap", o, n, ["capped at 300"], s)
    o, n, s = reaper("absent", "exit", reaper_path=B / "no-such-reaper.exe")
    row("reaper: REAPER not installed", o, n, ["SKIPPED", "Exception", "cannot find", "not find"], s,
        "intended: the old runner throws (exit 1); the new one reports SKIPPED (exit 4) and starts nothing")

    # Ableton Live runner with a scratch APPDATA
    appdata = B / "appdata"
    remote = appdata / "Ableton" / "Live 12.4.16" / "Preferences" / "User Remote Scripts"
    target = remote / "MidiGenesisCheck"
    dset = B / "DefaultLiveSet.als"
    dset.write_text("fixture default set\n")
    inputs = B / "inputs"
    inputs.mkdir()
    (inputs / "a.mid").write_bytes(b"MThd fixture\n")
    sha = hashlib.sha256((inputs / "a.mid").read_bytes()).hexdigest()
    (inputs / "manifest.json").write_text(json.dumps({"files": {"a.mid": sha, "notes.txt": "x"}}))
    bad = B / "bad"
    bad.mkdir()
    (bad / "a.mid").write_bytes(b"MThd fixture\n")
    (bad / "manifest.json").write_text(json.dumps({"files": {"a.mid": "0" * 64}}))
    env = {"APPDATA": str(appdata)}

    def live(side, action, proj=None, inp=None, timeout=None, default_set=None):
        out = B / f"live-out-{side}"
        if side == "old":
            args = ["-Action", action.capitalize(), "-OutDir", str(out), "-DefaultSet", str(default_set or dset)]
            if proj:
                args += ["-ProjectDir", str(proj)]
            if inp:
                args += ["-Inputs", str(inp)]
            if timeout:
                args += ["-TimeoutSeconds", str(timeout)]
            return ps("scripts/daw/run_ableton_import.ps1", *args, env=env)
        defs = {"ACTION": action, "OUT_DIR": out, "DEFAULT_SET": default_set or dset}
        if proj:
            defs["PROJECT_DIR"] = proj
        if inp:
            defs["INPUTS"] = inp
        if timeout:
            defs["TIMEOUT"] = timeout
        return cm("ableton_import.cmake", defs, env=env)

    def state(proj):
        return f"script staged {target.exists()}, project {Path(proj).exists() if proj else '-'}"

    def reset():
        shutil.rmtree(appdata, ignore_errors=True)
        for p in B.glob("proj-*"):
            shutil.rmtree(p, ignore_errors=True)

    sides = {}
    for side in ("old", "new"):
        reset()
        proj = B / f"proj-{side}"
        r = {"stage": live(side, "stage", proj, inputs)}
        r["stage_state"] = state(proj)
        r["again"] = live(side, "stage", B / f"proj-{side}-2", inputs)
        r["wait_timeout"] = live(side, "wait", timeout=1)
        (B / f"live-out-{side}" / "ableton-done.txt").write_text("done 1\n")
        r["wait_done"] = live(side, "wait", timeout=5)
        r["cleanup"] = live(side, "cleanup", proj)
        r["cleanup_state"] = state(proj) + f", Remote Scripts parent {remote.exists()}"
        reset()
        r["sha"] = live(side, "stage", B / f"proj-{side}-3", bad)
        r["sha_state"] = state(B / f"proj-{side}-3")
        reset()
        (B / f"proj-{side}-4").mkdir()
        r["exists"] = live(side, "stage", B / f"proj-{side}-4", inputs)
        r["exists_state"] = state(None)
        reset()
        r["cap"] = live(side, "wait", timeout=1801)
        r["noset"] = live(side, "stage", B / f"proj-{side}-5", inputs, default_set=B / "no-live" / "DefaultLiveSet.als")
        r["noset_state"] = state(B / f"proj-{side}-5")
        reset()
        sides[side] = r
    o, n = sides["old"], sides["new"]
    row("live stage", o["stage"], n["stage"], ["staged script"], f"old: {o['stage_state']}; new: {n['stage_state']}")
    row("live stage when already staged", o["again"], n["again"], ["already staged"])
    row("live wait, no done marker (1 s)", o["wait_timeout"], n["wait_timeout"], ["timeout"])
    row("live wait, done marker present", o["wait_done"], n["wait_done"], ["done marker after"])
    row("live cleanup", o["cleanup"], n["cleanup"], ["staged script folder present"],
        f"old: {o['cleanup_state']}; new: {n['cleanup_state']}",
        "same exit; the new runner does not look for a running Live (no process polling) and says so")
    row("live stage, sha256 mismatch", o["sha"], n["sha"], ["sha256 mismatch"], f"old: {o['sha_state']}; new: {n['sha_state']}",
        "same exit; intended: the old runner had already created the staged folder and project; the new one checks "
        "every sha256 first and creates nothing")
    row("live stage, project folder exists", o["exists"], n["exists"], ["project folder exists"],
        f"old: {o['exists_state']}; new: {n['exists_state']}")
    row("live wait, timeout above the 1800 s cap", o["cap"], n["cap"], ["capped at 1800"])
    row("live stage, Live not installed (no default Set)", o["noset"], n["noset"], ["SKIPPED", "Copy-Item", "Cannot find", "not find"],
        f"old: {o['noset_state']}; new: {n['noset_state']}",
        "intended: the old runner fails after creating the staged folder (exit 1); the new one reports SKIPPED (exit 4) "
        "and stages nothing")
    return rows


def main():
    SCRATCH.mkdir(parents=True, exist_ok=True)
    cases, extra = part_a()
    rows = part_b()
    rec = {"batch": "R6-289", "mg": "MG-865",
           "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted ERROR lines with owner "
                   "script names replaced by their role; full lines in .autonomy/evidence/MG-865/parity.md",
           "checks": [{"check": "owner-scripts", "tests": ["governance.owner_scripts", "governance.owner_scripts_selftest"],
                       "replaces": ["scripts/owner_scripts_check.py"],
                       "cases": [{"case": c["case"], "old": c["old"], "new": c["new"]} for c in cases]}]}
    (ROOT / "tests" / "repo_check" / "parity" / "r6-289.json").write_text(json.dumps(rec, indent=2) + "\n", encoding="utf-8",
                                                                          newline="\n")
    same = sum(1 for c in cases if c["old"] == c["new"])
    md = ["# MG-865 (R6-289) parity record", "",
          f"Base revision of the old files: `{BASE}`. Run by `.autonomy/evidence/MG-865/parity_run.py` before the replaced "
          "files were deleted. Scratch paths are shown as `<SCRATCH>` (out/mg865/parity in the slot), the slot as `<SLOT>`.",
          "", "## Part A: the check (scripts/owner_scripts_check.py -> mg_repo_check owner-scripts)", "",
          "Old: the Python check copied into a tree built from the base revision (its root is that tree; the current-tree "
          "case includes its PowerShell parse and dry runs). New: `mg_repo_check owner-scripts --root <tree built from the "
          "working copy without the replaced files>`. Defect lines: `ERROR ` lines, sorted; owner script names replaced "
          "by their role (`<gpu-console>`, `<midi-device>`), because the old rule names the PowerShell file and the new "
          "rule the CMake file that replaces it. Hyper-V lines are compared verbatim.", "",
          f"Result: {same}/{len(cases)} cases with equal verdicts (exit, defect count, defect digest).", "",
          "| Case | Old exit | New exit | Old defects | New defects | Same defect lines |", "|---|---|---|---|---|---|"]
    for c in cases:
        md.append(f"| {c['case']} | {c['old']['exit']} | {c['new']['exit']} | {c['old']['defects']} | {c['new']['defects']} | "
                  f"{'yes' if c['old'] == c['new'] else 'NO'} |")
    for c in cases:
        md += ["", f"### owner-scripts / {c['case']}", "", "Old defect lines:", "```text", *(c["old_lines"] or ["(none)"]),
               "```", "New defect lines:", "```text", *(c["new_lines"] or ["(none)"]), "```",
               f"Old last line: `{c['old_last']}`  ", f"New last line: `{c['new_last']}`"]
    md += ["", "### New rules without an old counterpart (new check only)", "",
           "| Case | Exit | Defect lines |", "|---|---|---|"]
    for e in extra:
        md.append(f"| {e['case']} | {e['exit']} | {'<br>'.join(redact(l) for l in e['lines'])} |")
    md += ["", "Not carried over: the old check's PowerShell parse of every script and the dry runs of "
           "`hyperv-clean-vm.ps1` (new test code starts no PowerShell; the Hyper-V script is owner-only). The dry runs of "
           "the CMake scripts run in CTest `governance.r6_owner_tools_cmake`.", "",
           "## Part B: the runners (PowerShell -> cmake -P)", "",
           "Same scratch inputs for both sides; `mg_owner_standin` plays REAPER (it records each start and, in mode "
           "`reaper-done`, writes the done marker like the import script); APPDATA points at a scratch folder.", "",
           "| Case | Old exit | New exit | Old key line | New key line | Left behind | Difference |",
           "|---|---|---|---|---|---|---|"]
    for r in rows:
        md.append(f"| {r['case']} | {r['old_exit']} | {r['new_exit']} | {r['old'].replace('|', '/')} | "
                  f"{r['new'].replace('|', '/')} | {r['left']} | {r['note']} |")
    md += ["", "Dry runs of the REAPER and Live runners exist only in the new scripts (the PowerShell runners had none); "
           "they are covered by `governance.r6_owner_tools_cmake` (stand-in start record absent)."]
    (HERE / "parity.md").write_text(redact("\n".join(md)) + "\n", encoding="utf-8", newline="\n")
    print(f"part A: {same}/{len(cases)} equal; part B: {len(rows)} runner cases; new-only: {len(extra)}")
    return 0 if same == len(cases) else 1


if __name__ == "__main__":
    sys.exit(main())
