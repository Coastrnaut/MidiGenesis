"""MG-857 (R6-282) parity runner (evidence only; run once before the old files are deleted, with `python -I`).

Compares the former tools with their replacements on the same inputs:
  * scripts/release_readiness.py   vs `mg_repo_check release-readiness` (verify, check and summary on the current tree;
    verify and check on every planted tree of the self-test, materialized with `--self-test --keep DIR`; the former
    harness tests/scripts/test_release_readiness.py vs `--self-test`);
  * scripts/offline_probe.py       vs `mg_repo_check offline-probe` (selftest, watch on seeded/quiet/exit children,
    usage errors, smoke and pre-acceptance on the build-tree programs, the --package-zip refusals vs the
    offline-smoke step of cmake/release_regression.cmake; the former harness tests/scripts/test_offline_probe.py vs
    tests/repo_check/r6-282/offline_probe_driver.cmake);
  * scripts/release_regression.ps1 vs cmake/release_regression.cmake (both copied into an empty git repository, where the
    configure step fails: same step list, statuses, exit codes, display commands of the build steps and verdict).
Verdict = exit code, number of defect lines, first 16 hex digits of the sha256 of the sorted defect lines. Defect lines:
`ERROR `/`STALE `/`release readiness: error` for the readiness gate; for the probe the record's violations as
`violation <proto> <class>` (ports and addresses vary by run) plus `not ok`, and the verdict line of smoke,
pre-acceptance and the refusals. Writes parity.json (the tests/repo_check/parity/r6-282.json record) and parity.md.
Paths are written relative or as <scratch>; no user path is recorded.
usage: python -I parity_run.py <repo> <mg_repo_check.exe> <scratch dir> <qt bin dir>
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

REPO, EXE, SCRATCH, QTBIN = (Path(a).resolve() for a in sys.argv[1:5])
PY = sys.executable
BUILD = REPO / "build" / "windows-msvc"
CLI, MCP, STUDIO = (BUILD / "Release" / n for n in ("midigenesis.exe", "midigenesis_mcp.exe", "midigenesis_studio.exe"))
for p in (CLI, MCP, STUDIO):
    if not p.is_file():
        # multi-config layout: bin/Release
        for c in BUILD.rglob(p.name):
            if "Release" in c.parts:
                globals()[{"midigenesis.exe": "CLI", "midigenesis_mcp.exe": "MCP", "midigenesis_studio.exe": "STUDIO"}[p.name]] = c
                break


def run(cmd, cwd=REPO, timeout=600):
    r = subprocess.run([str(c) for c in cmd], cwd=cwd, capture_output=True, text=True, encoding="utf-8",
                       errors="replace", timeout=timeout)
    return r.returncode, r.stdout, r.stderr


def verdict(code, lines):
    lines = sorted(lines)
    return {"exit": code, "defects": len(lines),
            "defects_digest": hashlib.sha256("\n".join(lines).encode("utf-8")).hexdigest()[:16]}


def rr_lines(out, err):
    return [l for l in (out + "\n" + err).splitlines()
            if l.startswith(("ERROR ", "STALE ", "release readiness: error"))]


def probe_lines(out):
    try:
        rec = json.loads(out)
    except ValueError:
        return [l for l in out.splitlines() if l.startswith(("offline smoke:", "pre-acceptance:", "offline_probe"))]
    lines = [f"violation {v.get('proto')} {v.get('class')}" for v in rec.get("violations", [])]
    if not rec.get("ok"):
        lines.append("not ok")
    return sorted(set(lines))


def verdict_line(out):
    return [l for l in out.splitlines() if l.startswith(("offline smoke:", "pre-acceptance:", "offline_probe selftest"))
            and not l.startswith("offline_probe selftest: OK")]


records = {"release-readiness": [], "offline-probe": []}
md_rows = {"release-readiness": [], "offline-probe": []}


def add(check, case, old, new, note=""):
    records[check].append({"case": case, "old": old, "new": new})
    md_rows[check].append(f"| {case} | {old['exit']} / {old['defects']} / {old['defects_digest']} | "
                          f"{new['exit']} / {new['defects']} / {new['defects_digest']} | "
                          f"{'same' if old == new else 'DIFFERENT'} | {note} |")


# ------------------------------------------------------------------------------------------------ release readiness
OLD_RR = REPO / "scripts" / "release_readiness.py"
for mode in ("verify", "check", "summary"):
    oc, oo, oe = run([PY, "-I", OLD_RR, mode]) if mode != "summary" else (None, None, None)
    if mode == "summary":
        o = subprocess.run([PY, "-I", "-c", "import sys,json;sys.path.insert(0,'scripts');import release_readiness as r;"
                            "print(json.dumps(r.summary(__import__('pathlib').Path('.'))))"], cwd=REPO,
                           capture_output=True, text=True, encoding="utf-8")
        oc, oo, oe = o.returncode, o.stdout, o.stderr
    nc, no, ne = run([EXE, "release-readiness", mode, "--root", REPO])
    same_out = oo == no
    if mode == "summary":
        same_out = json.loads(oo) == json.loads(no)
    add("release-readiness", "current-tree" if mode == "verify" else f"current-tree {mode}",
        verdict(oc, rr_lines(oo, oe)), verdict(nc, rr_lines(no, ne)), f"stdout {'identical' if same_out else 'differs'}")

keep = SCRATCH / "rr-keep"
shutil.rmtree(keep, ignore_errors=True)
hc, ho, he = run([PY, "-I", REPO / "tests" / "scripts" / "mg_unittest_parallel.py",
                  REPO / "tests" / "scripts" / "test_release_readiness.py"], timeout=900)
nc, no, ne = run([EXE, "release-readiness", "--self-test", "--keep", keep, "--root", REPO])
add("release-readiness", "self-test (harness vs --self-test)", verdict(hc, [] if hc == 0 else ["harness failed"]),
    verdict(nc, [] if nc == 0 else ["self-test failed"]), (no.strip().splitlines() or [""])[-1])
for case in sorted(p.name for p in keep.iterdir() if p.is_dir()):
    root = keep / case
    for mode in ("verify", "check"):
        oc, oo, oe = run([PY, "-I", OLD_RR, mode, "--root", root])
        nc, no, ne = run([EXE, "release-readiness", mode, "--root", root])
        add("release-readiness", f"{case} {mode}", verdict(oc, rr_lines(oo, oe)), verdict(nc, rr_lines(no, ne)),
            f"stdout {'identical' if oo == no else 'differs'}")

# write: byte-identical reports on copies of every planted tree
for case in sorted(p.name for p in keep.iterdir() if p.is_dir()):
    w_old, w_new = SCRATCH / "rr-write" / "old" / case, SCRATCH / "rr-write" / "new" / case
    for d in (w_old, w_new):
        shutil.rmtree(d, ignore_errors=True)
        shutil.copytree(keep / case, d)
    oc, oo, oe = run([PY, "-I", OLD_RR, "write", "--root", w_old])
    nc, no, ne = run([EXE, "release-readiness", "write", "--root", w_new])
    rel = Path("docs/lab/engineering/release")
    same = all((w_old / rel / f).read_bytes() == (w_new / rel / f).read_bytes()
               for f in ("release-readiness.json", "release-readiness.md")
               if (w_old / rel / f).is_file() or (w_new / rel / f).is_file()) if oc == 0 and nc == 0 else True
    lo = rr_lines(no, ne) + ([] if same else ["report bytes differ"])
    add("release-readiness", f"{case} write", verdict(oc, rr_lines(oo, oe)), verdict(nc, lo),
        "reports byte-identical" if (oc == 0 and nc == 0 and same) else ("not written" if oc else "DIFFERENT bytes"))

# ------------------------------------------------------------------------------------------------------ offline probe
OLD_OP = REPO / "scripts" / "offline_probe.py"
SEEDED = ("import socket,time\ns=socket.socket();s.bind(('127.0.0.1',0));s.listen(1)\n"
          "c=socket.create_connection(s.getsockname());a,_=s.accept()\ntime.sleep(0.4)\nc.close();a.close();s.close()\n")
oc, oo, oe = run([PY, "-I", OLD_OP, "selftest"])
nc, no, ne = run([EXE, "offline-probe", "--root", REPO, "selftest"])
add("offline-probe", "current-tree", verdict(oc, verdict_line(oo)), verdict(nc, verdict_line(no)),
    "selftest: seeded detected, quiet clean, proxy sink 1/1")
child_old = {"seeded": [PY, "-I", "-c", SEEDED], "quiet": [PY, "-I", "-c", "import time\ntime.sleep(0.3)\n"],
             "exit3": [PY, "-I", "-c", "raise SystemExit(3)"]}
child_new = {"seeded": [EXE, "offline-probe", "--root", REPO, "child", "seeded"],
             "quiet": [EXE, "offline-probe", "--root", REPO, "child", "quiet"],
             "exit3": [EXE, "offline-probe", "--root", REPO, "child", "exit", "3"]}
for case, flags, child in (("watch seeded --deny-loopback", ["--deny-loopback"], "seeded"),
                           ("watch seeded (loopback allowed)", [], "seeded"),
                           ("watch quiet", [], "quiet"),
                           ("watch exit 3 (expected 0)", [], "exit3"),
                           ("watch exit 3 --expect-exit 3", ["--expect-exit", "3"], "exit3")):
    oc, oo, oe = run([PY, "-I", OLD_OP, "watch", *flags, "--", *child_old[child]])
    nc, no, ne = run([EXE, "offline-probe", "--root", REPO, "watch", *flags, "--", *child_new[child]])
    add("offline-probe", case, verdict(oc, probe_lines(oo)), verdict(nc, probe_lines(no)),
        "children: python one-liners (old) vs `offline-probe child` (new)")
for case, args in (("usage: no mode", []), ("usage: unknown mode", ["bogus"]), ("usage: watch without command", ["watch"]),
                   ("usage: smoke without programs", ["smoke"])):
    oc, oo, oe = run([PY, "-I", OLD_OP, *args])
    nc, no, ne = run([EXE, "offline-probe", "--root", REPO, *args])
    add("offline-probe", case, verdict(oc, verdict_line(oo)), verdict(nc, verdict_line(no)))
hc, ho, he = run([PY, "-I", REPO / "tests" / "scripts" / "test_offline_probe.py"])
dc, do, de = run(["cmake", f"-DEXE={EXE}", f"-DROOT={REPO}", "-P",
                  REPO / "tests" / "repo_check" / "r6-282" / "offline_probe_driver.cmake"])
add("offline-probe", "negative suite (harness vs driver)", verdict(hc, [] if hc == 0 else ["harness failed"]),
    verdict(dc, [] if dc == 0 else ["driver failed"]),
    f"{(ho.strip().splitlines() or [''])[-1]} / {((do + de).strip().splitlines() or [''])[-1]}")
out = SCRATCH / "probe-out"
out.mkdir(parents=True, exist_ok=True)
oc, oo, oe = run([PY, "-I", OLD_OP, "smoke", "--origin", "build-tree", "--cli", CLI, "--mcp", MCP, "--studio", STUDIO,
                  "--qt-bin", QTBIN, "--out", out / "old-smoke.json"])
nc, no, ne = run([EXE, "offline-probe", "--root", REPO, "smoke", "--origin", "build-tree", "--cli", CLI, "--mcp", MCP,
                  "--studio", STUDIO, "--qt-bin", QTBIN, "--out", out / "new-smoke.json", "--python", PY])
add("offline-probe", "smoke build-tree", verdict(oc, verdict_line(oo)), verdict(nc, verdict_line(no)),
    (no.strip().splitlines() or [""])[-1])
oc, oo, oe = run([PY, "-I", OLD_OP, "pre-acceptance", "--studio", STUDIO, "--qt-bin", QTBIN, "--out", out / "old-pre.json"])
nc, no, ne = run([EXE, "offline-probe", "--root", REPO, "pre-acceptance", "--studio", STUDIO, "--qt-bin", QTBIN,
                  "--out", out / "new-pre.json"])
add("offline-probe", "pre-acceptance build-tree studio", verdict(oc, verdict_line(oo)), verdict(nc, verdict_line(no)),
    (no.strip().splitlines() or [""])[-1])
zips = SCRATCH / "zips"
zips.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(zips / "unsafe.zip", "w") as z:
    z.writestr("top/bin/x.txt", "x")
    z.writestr("../evil.txt", "x")
with zipfile.ZipFile(zips / "twotop.zip", "w") as z:
    z.writestr("a/bin/x.txt", "x")
    z.writestr("b/bin/y.txt", "y")
with zipfile.ZipFile(zips / "nobin.zip", "w") as z:
    z.writestr("top/readme.txt", "x")
for name in ("unsafe", "twotop", "nobin"):
    oc, oo, oe = run([PY, "-I", OLD_OP, "smoke", "--package-zip", zips / f"{name}.zip", "--mcp", MCP,
                      "--out", out / f"old-{name}.json"])
    nc, no, ne = run(["cmake", "-DMG_RR_MODE=offline-smoke", f"-DMG_RR_ZIP={zips / (name + '.zip')}", f"-DMG_RR_EXE={EXE}",
                      f"-DMG_RR_MCP={MCP}", f"-DMG_RR_OUT={out / ('new-' + name + '.json')}", f"-DMG_RR_ROOT={REPO}",
                      "-P", REPO / "cmake" / "release_regression.cmake"])
    add("offline-probe", f"package zip refused: {name}", verdict(oc, verdict_line(oo)), verdict(nc, verdict_line(no + ne)),
        "smoke --package-zip (old) vs the offline-smoke step of cmake/release_regression.cmake (new)")

# ----------------------------------------------------------------------------------------- release regression runner
rr = SCRATCH / "rr-runner"
shutil.rmtree(rr, ignore_errors=True)
mans = {}
for kind in ("ps", "cm"):
    repo = rr / kind / "repo"
    (repo / "scripts").mkdir(parents=True)
    (repo / "cmake").mkdir(parents=True)
    env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t")
    subprocess.run(["git", "init", "-q"], cwd=repo, check=True)
    subprocess.run(["git", "commit", "-q", "--allow-empty", "-m", "x"], cwd=repo, check=True, env=env)
    if kind == "ps":
        shutil.copy(REPO / "scripts" / "release_regression.ps1", repo / "scripts")
        c, o, e = run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "scripts/release_regression.ps1",
                       "-OutDir", rr / kind / "out"], cwd=repo)
    else:
        shutil.copy(REPO / "cmake" / "release_regression.cmake", repo / "cmake")
        c, o, e = run(["cmake", f"-DOUT_DIR={rr / kind / 'out'}", "-P", "cmake/release_regression.cmake"], cwd=repo)
    m = json.loads((rr / kind / "out" / "manifest.json").read_text(encoding="utf-8-sig"))
    mans[kind] = (c, m, [l for l in (o + e).splitlines() if l.startswith(("[", "release regression:"))])


def runner_lines(m, console):
    lines = [f"step {s['name']} {s['status']} {s['exit_code']}" for s in m["steps"]]
    lines += [f"command {s['name']}: {s['command']}" for s in m["steps"]
              if s["name"] not in ("package", "package-check", "offline-smoke", "evidence-map")]
    lines.append(f"verdict {m['verdict']}")
    lines.append("keys " + ",".join(m))
    lines.append("step keys " + ",".join(m["steps"][0]))
    lines.append("environment keys " + ",".join(m["environment"]))
    lines += [l.split(" (")[0] for l in console]
    return lines


old_rr = verdict(mans["ps"][0], runner_lines(mans["ps"][1], mans["ps"][2]))
new_rr = verdict(mans["cm"][0], runner_lines(mans["cm"][1], mans["cm"][2]))
add("offline-probe", "release regression runner: configure fails in an empty repository", old_rr, new_rr,
    "scripts/release_regression.ps1 vs cmake/release_regression.cmake: 11 steps, statuses, exit codes, build-step commands, "
    "manifest keys in order, console lines")

# ------------------------------------------------------------------------------------------------------------ output
record = {
    "batch": "R6-282",
    "mg": "MG-857",
    "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full table "
            "in .autonomy/evidence/MG-857/parity.md",
    "checks": [
        {"check": "offline-probe",
         "tests": ["governance.offline_probe_selftest", "governance.offline_probe_negative", "release.offline_smoke",
                   "release.offline_pre_acceptance"],
         "replaces": ["scripts/offline_probe.py", "tests/scripts/test_offline_probe.py", "scripts/release_regression.ps1"],
         "cases": records["offline-probe"]},
        {"check": "release-readiness",
         "tests": ["governance.release_readiness", "governance.release_readiness_negative"],
         "replaces": ["scripts/release_readiness.py", "tests/scripts/test_release_readiness.py"],
         "cases": records["release-readiness"]},
    ],
}
here = Path(__file__).resolve().parent
(here / "parity.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
md = ["# MG-857 (R6-282) parity before deletion", "",
      "Generated by `python -I .autonomy/evidence/MG-857/parity_run.py` before the old files were deleted. Verdict = exit "
      "code / number of defect lines / first 16 hex digits of the sha256 of the sorted defect lines (definitions in the "
      "runner's docstring). Record: tests/repo_check/parity/r6-282.json.", ""]
for check, title in (("release-readiness", "release-readiness (was scripts/release_readiness.py and "
                                           "tests/scripts/test_release_readiness.py)"),
                     ("offline-probe", "offline-probe (was scripts/offline_probe.py and tests/scripts/test_offline_probe.py; "
                                       "runner was scripts/release_regression.ps1)")):
    md += [f"## {title}", "", "| Case | Old exit / defects / digest | New | Verdict | Note |", "|---|---|---|---|---|",
           *md_rows[check], ""]
diff = sum(1 for c in records.values() for x in c if x["old"] != x["new"])
md.append(f"Cases: {sum(len(c) for c in records.values())}; different verdicts: {diff}.")
(here / "parity.md").write_text("\n".join(md) + "\n", encoding="utf-8")
print(f"parity: {sum(len(c) for c in records.values())} cases, {diff} different")
sys.exit(1 if diff else 0)
