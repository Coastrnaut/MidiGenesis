"""F11 (MG-3618) entry-point fault pack for the 17 review modules.

Copies the package's *.py files into an empty folder (as mg_offline_experiment installs them beside the CLI), runs
every command-line module through its entry point with help, no arguments and planted faults (missing file,
duplicate JSON key, bad hash), speaks three lines to the stdio server and imports the five library modules. Exit
status, JSON output, the last error line and the public names are compared with entry_points.expected.json.

    python -I -B entry_points_test.py [PACKAGE_DIR] [--write]

No binary, model, network or private file is used: --bin-dir points at an empty folder.
"""
import json
import re
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
EXPECTED = HERE / "entry_points.expected.json"
LIBRARIES = ["queue_evidence", "queue_render", "queue_store", "review_audio", "review_summary"]
SHA = "0" * 64


def cases(t):
    """(module, argv, stdin) per case; t is the scratch folder (missing.json does not exist, dup.json repeats a key)."""
    m, d, b = str(t / "missing.json"), str(t / "dup.json"), str(t / "bin")
    src = str(t / "missing.mgchart")
    out = []
    for mod in ["calibrate_queue", "calibration_status", "catalog_review", "chart_review", "deliver_review",
                "experiment", "morph", "recover_calibration", "register_queue", "review_evidence", "review_queue"]:
        out += [(mod, ["--help"], None), (mod, [], None)]
    out += [
        ("calibrate_queue", ["--workspace", str(t / "ws"), "--references", d, "--references-sha256", SHA], None),
        ("calibration_status", ["--sha256", SHA, "--setup-sha256", SHA, m], None),
        ("catalog_review", ["--sha256", SHA, "--dialect", "funk", "--lead", "EP", "--scopes", d, "--bin-dir", b, src], None),
        ("chart_review", ["--sha256", SHA, "--dialect", "funk", "--weights", "funk", "--lane", "EP", "--section", "1",
                          "--lead", "EP", "--edits", d, "--bin-dir", b, src], None),
        ("chart_review", ["--progress", d], None),
        ("deliver_review", ["--reference-midi", m, "--edits", d, "--deliver", str(t / "out"), "--sha256", SHA,
                            "--midi-sha256", SHA, "--lane", "EP", "--lead", "EP", "--weights", "funk", "--dialect",
                            "funk", "--section", "1", "--bin-dir", b, src], None),
        ("experiment", ["--workspace", str(t / "ws"), d], None),
        ("experiment", ["--workspace", str(t / "ws"), m], None),
        ("experiment", ["--workspace", str(t / "empty"), "--status"], None),
        ("morph", ["--sha256", SHA, "--dialect", "funk", "--weights", "funk", "--lane", "EP", "--lead", "EP",
                   "--section", "1", "--bin-dir", b, src], None),
        ("recover_calibration", ["--renderer", m, "--renderer-sha256", SHA, "--sha256", SHA, "--first-marker-sha256",
                                 SHA, "--count", "1", d], None),
        ("register_queue", ["--baselines", d, "--assignments", m, "--reaper", m, "--workspace", str(t / "ws"),
                            "--inventory", m, "--inventory-sha256", SHA, "--baselines-sha256", SHA,
                            "--ranges-sha256", SHA], None),
        ("review_evidence", [m], None),
        ("review_evidence", [d], None),
        ("review_queue", ["--workspace", str(t / "ws"), d], None),
        ("review_queue", ["--workspace", str(t / "ws"), m], None),
        ("morph_stdio", ["--bin-dir", b], '{"jsonrpc":"2.0","id":1,"a":1,"a":2}\n[1]\n'
                                          '{"jsonrpc":"2.0","id":2,"method":"no/such"}\n'),
        ("morph_stdio", ["--bin-dir", b, "--handoff-root", m], ""),
    ]
    return out


def clean(text, t):
    """The scratch folder in any spelling (resolved, escaped once or twice inside JSON) becomes <TMP>."""
    return re.sub(r"[^\s'\"]*" + re.escape(t.name), "<TMP>", text)


def run(pkg, t, mod, argv, stdin):
    p = subprocess.run([sys.executable, "-I", "-B", str(pkg / (mod + ".py")), *argv], input=stdin if stdin else "",
                       capture_output=True, text=True, encoding="utf-8", timeout=120, cwd=str(t))
    out = clean(p.stdout, t).strip()
    try:
        parsed = [json.loads(line) for line in out.splitlines()] if out.startswith(("{", "[")) else out.splitlines()[:1]
    except ValueError:
        parsed = out.splitlines()[:1]
    err = [line for line in clean(p.stderr, t).strip().splitlines() if line.strip()]
    return dict(module=mod, argv=[clean(a, t) for a in argv], exit=p.returncode, stdout=parsed,
                error=err[-1] if err else "")


def main():
    args = [a for a in sys.argv[1:] if a != "--write"]
    src = Path(args[0]).resolve() if args else HERE.parent
    with tempfile.TemporaryDirectory(prefix="mg-f11-") as tmp:
        t = Path(tmp)
        pkg = t / "package"
        pkg.mkdir()
        for f in src.glob("*.py"):
            shutil.copy2(f, pkg / f.name)
        # The cases run beside other tests: the machine's real QUIET, disk and memory state must not decide them (a
        # loaded machine stopped register_queue with "memory pressure" before its missing-binary check). The copy's
        # capacity check is replaced by a no-op; the public names compared below stay the same.
        queue = pkg / "queue_render.py"
        queue.write_text(queue.read_text(encoding="utf-8") + "\n\ndef capacity(path):  # entry_points_test stub\n    return None\n",
                         encoding="utf-8")
        (t / "bin").mkdir()
        (t / "empty").mkdir()
        (t / "dup.json").write_text('{"schema":"x","schema":"y"}', encoding="utf-8")
        rows = [run(pkg, t, *c) for c in cases(t)]
        sys.path.insert(0, str(pkg))
        for mod in LIBRARIES:
            module = __import__(mod)
            rows.append(dict(module=mod, names=sorted(n for n in vars(module) if not n.startswith("_")
                                                         and callable(getattr(module, n)))))
    if "--write" in sys.argv:
        sys.path.insert(0, str(src))
        from review_evidence import canonical  # MG-3618: sorted JSON comes from mg_evidence review-serve
        text = canonical(rows, "indent1") + "\n"
        EXPECTED.write_text(text, encoding="utf-8", newline="\n")
        print(f"entry points: wrote {len(rows)} rows")
        return 0
    want = json.loads(EXPECTED.read_text(encoding="utf-8"))
    bad = [(w, g) for w, g in zip(want, rows) if w != g]
    for w, g in bad:
        print("DIFF", json.dumps(w), "\n  got", json.dumps(g))
    if len(want) != len(rows):
        print(f"DIFF row count {len(want)} expected, {len(rows)} found")
    ok = not bad and len(want) == len(rows)
    print(f"entry points: {'OK' if ok else 'FAILED'} ({len(rows)} rows)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
