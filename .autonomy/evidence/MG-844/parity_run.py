"""MG-844 (R6-268) parity run: each C++ check beside its Python original, on the current tree and on every planted
fixture (written by `mg_repo_check <subcommand> --plant DIR`). Run with `python -I` while the Python files exist:
    python -I .autonomy/evidence/MG-844/parity_run.py <mg_repo_check.exe> <live dir with live0..2.json>
Writes .autonomy/evidence/MG-844/parity.md and tests/repo_check/parity/r6-268.json. Evidence script only (not a
product check); the Python originals are deleted afterwards.
ux_inventory.py starts the studio tool itself; here its run_tool is replaced by a copy of the recorded live JSON files
(the same files the C++ run reads), so both sides judge identical input.
"""
import contextlib
import hashlib
import importlib.util
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
EXE = Path(sys.argv[1]).resolve()
LIVE = Path(sys.argv[2]).resolve()
PREFIXES = ("ERROR", "DEFECT", "ORPHAN", "DRIFT", "UNRESOLVED", "ORACLE")


def defects(out):
    return sorted(l for l in out.splitlines() if l.startswith(PREFIXES))


def verdict(rc, out):
    d = defects(out)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}, d


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=600)
    return r.returncode, r.stdout + r.stderr


def new(sub, root, *args):
    return run([str(EXE), sub, "--root", str(root), *args])


def old_script(script, root, *args):
    return run([sys.executable, "-I", str(ROOT / "scripts" / script), "--root", str(root), *args])


def load_ux_inventory():
    spec = importlib.util.spec_from_file_location("ux_inventory_old", ROOT / "scripts" / "ux_inventory.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


UXI = load_ux_inventory()


def old_ux_inventory(root, args):
    """Runs the old ux_inventory main() on a planted root with run_tool fed from the --live/--stage arguments."""
    root = Path(os.path.abspath(root))
    UXI.ROOT = root
    UXI.UX_DIR = root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
    UXI.SHOT_DIR = UXI.UX_DIR / "screenshots"
    UXI.EVIDENCE_SHOTS = root / ".autonomy" / "evidence" / "MG-302" / "screenshots"
    mode, lives, stages = args[0], [], []
    for i, a in enumerate(args):
        if a == "--live":
            lives.append(Path(args[i + 1]))
        if a == "--stage":
            stages.append(Path(args[i + 1]))
    queue = list(lives)

    def fake_run_tool(tool, platform, json_out=None, shots=None, triggers=True, program=None):
        if json_out:
            shutil.copyfile(queue.pop(0), json_out)
        if shots:
            src = stages.pop(0)
            for f in src.iterdir():
                shutil.copyfile(f, Path(shots) / f.name)
        return ""

    UXI.run_tool = fake_run_tool
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = UXI.main([mode, "--tool", "unused", "--platforms", ",".join(f"p{i}" for i in range(max(1, len(stages))))])
    return rc, buf.getvalue()


def scrub(out, root):
    """Replaces the planted root (native, posix and repr-escaped spellings) with <root>."""
    for form in (str(root).replace("\\", "\\\\"), str(root), Path(root).as_posix()):
        out = out.replace(form, "<root>")
    return out


def copy(src, dst):
    shutil.rmtree(dst, ignore_errors=True)
    shutil.copytree(src, dst)
    return dst


def remap(args, old_root, new_root):
    return [a.replace(str(old_root), str(new_root)) for a in args]


def main():
    tmp = Path(tempfile.mkdtemp(prefix="mg844_parity_"))
    md = ["# MG-844 (R6-268) parity record", "",
          "Old: the Python check (`python -I scripts/<file> --root DIR [args]`; ux_inventory.py through its main() with"
          " run_tool fed from the recorded live JSON files). New: `mg_repo_check <subcommand> --root DIR [args]`."
          f" Executable: `{EXE.name}`. Defect lines (prefixes {', '.join(PREFIXES)}) are compared sorted;"
          " summary and hint lines are not defects. Planted fixtures: `mg_repo_check <subcommand> --plant DIR`.", ""]
    record = {"batch": "R6-268", "mg": "MG-844",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full lines in .autonomy/evidence/MG-844/parity.md",
              "checks": []}
    all_equal = True

    def section(sub, title, tests, replaces, cases):
        nonlocal all_equal
        entry = {"check": sub, "tests": tests, "replaces": replaces, "cases": []}
        md.extend([f"## {sub} ({title})", "", "| Case | Old exit | New exit | Old defects | New defects | Equal |",
                   "|---|---|---|---|---|---|"])
        detail = []
        for name, (orc, oout), (nrc, nout) in cases:
            ov, od = verdict(orc, oout)
            nv, nd = verdict(nrc, nout)
            eq = ov == nv
            all_equal = all_equal and eq
            entry["cases"].append({"case": name, "old": ov, "new": nv})
            md.append(f"| {name} | {orc} | {nrc} | {len(od)} | {len(nd)} | {'yes' if eq else 'NO'} |")
            if od or nd or not eq:
                detail += [f"### {sub} / {name}", "", "```text", *(od or ["(no defect lines)"]), "```", ""]
                if not eq:
                    detail += ["New:", "", "```text", *(nd or ["(no defect lines)"]), "```", ""]
        md.append("")
        md.extend(detail)
        if tests:
            record["checks"].append(entry)

    # ---- ux-gui-inventory (library; its own cases run in governance.r6_repo_check_helpers via `mg_repo_check self-test`)
    section("ux-gui-inventory", "replaces scripts/ux_gui_inventory.py, library of ux-capability and ia-catalogue", [], [], [
        ("current-tree", old_script("ux_gui_inventory.py", ROOT), new("ux-gui-inventory", ROOT)),
        ("current-tree --json", old_script("ux_gui_inventory.py", ROOT, "--json"), new("ux-gui-inventory", ROOT, "--json")),
    ])
    for flag in ("", "--json"):
        a = old_script("ux_gui_inventory.py", ROOT, *([flag] if flag else []))[1]
        b = new("ux-gui-inventory", ROOT, *([flag] if flag else []))[1]
        md.append(f"ux-gui-inventory {flag or 'text'} output byte-identical: {'yes' if a == b else 'NO'}")
        all_equal = all_equal and a == b
    md.append("")

    # ---- ux-capability
    plants = tmp / "cap"
    run([str(EXE), "ux-capability", "--root", str(ROOT), "--plant", str(plants)])
    cases = [("current-tree", old_script("ux_capability_check.py", ROOT), new("ux-capability", ROOT))]
    for d in sorted(p for p in plants.iterdir() if p.is_dir()):
        cases.append((d.name, old_script("ux_capability_check.py", d), new("ux-capability", d)))
    section("ux-capability", "replaces scripts/ux_capability_check.py", ["ux.capability_map", "ux.capability_map_negative"],
            ["scripts/ux_capability_check.py", "scripts/ux_gui_inventory.py", "tests/scripts/test_ux_capability_check.py"], cases)

    # ---- ia-catalogue (--write-md writes the rendered file, so each side runs on its own copy)
    plants = tmp / "ia"
    run([str(EXE), "ia-catalogue", "--root", str(ROOT), "--plant", str(plants)])
    cases = []
    cases.append(("current-tree", old_script("ia_catalogue_check.py", ROOT), new("ia-catalogue", ROOT)))
    for d in sorted(p for p in plants.iterdir() if p.is_dir()):
        args = [a for a in (d / "args.txt").read_text(encoding="utf-8").splitlines() if a]
        o, n = copy(d, tmp / "ia-old" / d.name), copy(d, tmp / "ia-new" / d.name)
        oa, na = remap(args, d, o), remap(args, d, n)
        orun, nrun = old_script("ia_catalogue_check.py", o, *oa), new("ia-catalogue", n, *na)
        cases.append((d.name, (orun[0], scrub(orun[1], o)), (nrun[0], scrub(nrun[1], n))))
    section("ia-catalogue", "replaces scripts/ia_catalogue_check.py",
            ["governance.ia_catalogue", "governance.ia_catalogue_negative"],
            ["scripts/ia_catalogue_check.py", "tests/scripts/test_ia_catalogue_check.py"], cases)
    # --write-md bytes on the planted valid cases
    same_md = True
    for d in sorted((tmp / "ia-old").iterdir()):
        for f in d.rglob("*.md"):
            g = tmp / "ia-new" / d.name / f.relative_to(d)
            same_md = same_md and g.exists() and f.read_bytes() == g.read_bytes()
    md.extend([f"ia-catalogue rendered markdown byte-identical on every planted case: {'yes' if same_md else 'NO'}", ""])
    all_equal = all_equal and same_md

    # ---- ux-inventory
    plants = tmp / "uxi"
    run([str(EXE), "ux-inventory", "--root", str(ROOT), "--plant", str(plants)])
    lives = [LIVE / f"live{i}.json" for i in range(3)]
    live_args = ["check"] + [x for f in lives for x in ("--live", str(f))]
    cases = [("current-tree", old_ux_inventory(ROOT, live_args), new("ux-inventory", ROOT, *live_args))]
    for d in sorted(p for p in plants.iterdir() if p.is_dir() and (p / "args.txt").exists()):
        args = [a for a in (d / "args.txt").read_text(encoding="utf-8").splitlines() if a]
        o, n = copy(d, tmp / "uxi-old" / d.name), copy(d, tmp / "uxi-new" / d.name)
        orun = old_ux_inventory(o, remap(args, d, o))
        nrun = new("ux-inventory", n, *remap(args, d, n))
        cases.append((d.name, (orun[0], scrub(orun[1], o)), (nrun[0], scrub(nrun[1], n))))
    section("ux-inventory", "replaces scripts/ux_inventory.py", ["ux.inventory_drift", "ux.inventory_negative"],
            ["scripts/ux_inventory.py", "tests/scripts/test_ux_inventory.py"], cases)
    # generate/screenshots outputs written by both sides
    same_out = True
    for d in sorted((tmp / "uxi-old").iterdir()):
        for f in d.rglob("*"):
            if f.is_file() and "live" not in f.parts and "stage" not in f.parts and f.name not in ("args.txt", "expect.txt"):
                g = tmp / "uxi-new" / d.name / f.relative_to(d)
                if not (g.exists() and f.read_bytes() == g.read_bytes()):
                    same_out = False
                    md.append(f"output differs: {d.name}/{f.relative_to(d).as_posix()}")
    md.extend([f"ux-inventory files written by generate/screenshots byte-identical on every planted case: {'yes' if same_out else 'NO'}", ""])
    all_equal = all_equal and same_out
    # build fixtures: inventory.json and inventory.md bytes from the synthetic live enumerations of the former harness
    units = plants / "build"
    md.extend(["### ux-inventory build fixtures (generator bytes)", "", "| Fixture | JSON identical | Markdown identical |",
               "|---|---|---|"])
    UXI.ROOT = units
    for live in sorted((units / "live").glob("*.json")):
        inv = UXI.build(json.loads(live.read_text(encoding="utf-8")), units)
        oj, om = UXI.dumps(inv), UXI.render_md(inv)
        nj, nm = tmp / f"{live.stem}.json", tmp / f"{live.stem}.md"
        run([str(EXE), "ux-inventory", "--root", str(units), "build", "--live", str(live), "--out-json", str(nj), "--out-md", str(nm)])
        jeq = nj.exists() and nj.read_bytes() == oj.encode("utf-8")
        meq = nm.exists() and nm.read_bytes() == om.encode("utf-8")
        all_equal = all_equal and jeq and meq
        md.append(f"| {live.stem} | {'yes' if jeq else 'NO'} | {'yes' if meq else 'NO'} |")
    md.append("")
    # real live enumeration: generator bytes against the committed files
    rc, out = new("ux-inventory", ROOT, "build", "--live", str(lives[0]), "--out-json", str(tmp / "real.json"), "--out-md", str(tmp / "real.md"))
    UXI.ROOT = ROOT
    oinv = UXI.build(json.loads(lives[0].read_text(encoding="utf-8")), ROOT)
    jeq = (tmp / "real.json").read_bytes() == UXI.dumps(oinv).encode("utf-8")
    meq = (tmp / "real.md").read_bytes() == UXI.render_md(oinv).encode("utf-8")
    md.extend([f"Real live enumeration (live0.json of the current studio): build JSON identical {'yes' if jeq else 'NO'}, "
               f"markdown identical {'yes' if meq else 'NO'}.", ""])
    all_equal = all_equal and jeq and meq

    md.append(f"Overall: {'every case agrees' if all_equal else 'DIFFERENCES FOUND'}.")
    (ROOT / ".autonomy/evidence/MG-844/parity.md").write_text("\n".join(md) + "\n", encoding="utf-8", newline="\n")
    (ROOT / "tests/repo_check/parity/r6-268.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8", newline="\n")
    shutil.rmtree(tmp, ignore_errors=True)
    print("parity:", "OK" if all_equal else "DIFFERENCES")
    return 0 if all_equal else 1


if __name__ == "__main__":
    sys.exit(main())
