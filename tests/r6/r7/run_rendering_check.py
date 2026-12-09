"""MG-952 evidence.r7_run_rendering: the `mg_evidence run` finish (result.md, the wording guard, deviations.md,
manifest.json, the --evidence-dir copy, the outcome line) against run_experiment.py (the oracle).

A stand-in analysis on a planted root returns planted result documents through every render_md branch (support with
interval, TOST and units, null with the quoted consequence, contrary with float edge values, not_estimable with a
table and with a list, a census without primary, a missing outcome), planted banned sentences for the wording guard
(CRLF inside), and one run with --evidence-dir. Both runners run on the same root (run_entry_check.Case); every byte
under out/ must match. New-only: a non-finite number (declared: exit 5) and an unwritable evidence dir (exit 3).
Row O5: the wording guard of `mg_evidence result wording` against run_experiment.wording_problems over the committed
result.md files as text (git ls-files; out/ never walked). Prints `r7_run_rendering: OK` only when all held."""
import argparse
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import run_entry_check as E  # noqa: E402

P = E.P
REPO = E.REPO
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import run_experiment as R  # noqa: E402

STANDIN = '''import json


def analyze(ctx):
    for note in json.loads((ctx.root / "planted_notes.json").read_text(encoding="utf-8")):
        ctx.log(note)
    if (ctx.root / "planted_raw.json").is_file():  # FR-004: the raw table this run writes (manifest raw_tables)
        (ctx.out_dir / "raw.json").write_bytes((ctx.root / "planted_raw.json").read_bytes())
    return json.loads((ctx.root / "planted_result.json").read_text(encoding="utf-8"))
'''
# FR-004: an analysis declaring its raw table not representable (manifest raw_tables {"not_representable": reason})
NOT_REPRESENTABLE = 'RAW_TABLE_NOT_REPRESENTABLE = "planted: per-song rows are not a table"\n'

PRIMARY = {"metric": "planted metric", "estimate": 0.123456789, "interval": [-0.1, 0.35], "interval_method": "bca",
           "p_raw": 0.01, "test": "wilcoxon_signed_rank_exact", "sided": "two-sided", "mde": 0.5, "mde_unit": "points",
           "n": 12}
CASES = [
    ("support", {"outcome": "support", "primary": PRIMARY, "margin": 0.2,
                 "equivalence": {"outcome": "not_equivalent", "interval90": [-0.05, 0.3], "method": "tost"}}),
    ("null-quoted", {"outcome": "null", "primary": dict(PRIMARY, p_raw=0.4, interval_method=None),
                     "paper_consequence": "no effect at the stated MDE; same as the baseline"}),
    ("contrary-edges", {"outcome": "contrary", "primary": dict(PRIMARY, estimate=-1e-05, interval=[-0.0, 123456789.0],
                                                               p_raw=1e-05, mde=0.1)}),
    ("not-estimable-table", {"outcome": "not_estimable", "reason": "data gate not met",
                             "coverage": [{"arm": "A", "recorded": 5, "required": 1},
                                          {"arm": "B", "recorded": 0.5, "note": None}]}),
    ("not-estimable-list", {"outcome": "not_estimable", "reason": "line one\r\nline two",
                            "coverage": ["arm A: 5", 3, 0.1, None, True]}),
    ("census", {"outcome": "support"}),
    ("missing-outcome", {"primary": PRIMARY}),
    ("wording", {"outcome": "not_estimable", "reason": "planted wording",
                 "coverage": ["there was no effect here", "no difference between the arms", "the tempo did not change",
                              "it sounds the same as before", "a significant shift", "a non-significant shift",
                              "significantly louder"]}),
    ("null-no-margin", {"outcome": "null", "primary": dict(PRIMARY, p_raw=0.6, interval=[-0.2, 0.2], mde=None)}),
]


def plant(pl, result, notes=()):
    (pl.root / "scripts/experiments/e90/analysis.py").write_text(STANDIN, encoding="utf-8")
    (pl.root / "planted_result.json").write_text(json.dumps(result), encoding="utf-8")
    (pl.root / "planted_notes.json").write_text(json.dumps(list(notes)), encoding="utf-8")


def declared_command(key, data):
    """The declared 5.3 field: runner-run.json `command` names the runner that ran."""
    if not key.endswith("runner-run.json"):
        return data
    doc = json.loads(data.decode("utf-8"))
    doc["command"] = "declared"
    # MG-769 amendment 001: the new runner's manifest.json holds the run_environment block the oracle's has not (its
    # bytes are compared without it, run_entry_check.new_only_manifest), so its sha256 here is declared too
    if isinstance(doc.get("files_sha256"), dict) and "manifest.json" in doc["files_sha256"]:
        doc["files_sha256"]["manifest.json"] = "declared"
    return json.dumps(doc, sort_keys=True).encode("utf-8")


def home_paths(folder: Path, *paths) -> list:
    """Files under folder holding the home folder or any of paths (native, '/' and JSON-escaped forms)."""
    needles = set()
    for p in (str(Path.home()), *map(str, paths)):
        needles |= {p.encode("utf-8"), p.replace("\\", "/").encode("utf-8"), p.replace("\\", "\\\\").encode("utf-8")}
    return [f.name for f in folder.rglob("*") if f.is_file() and any(n in f.read_bytes() for n in needles)]


# An absolute path in any written text: a drive letter (C:\ or C:/), or a rooted or UNC path (/x, \\host) at the
# start of a token. MAC-TEST-036: a home-text check alone passes wherever the repo lies outside the home folder.
ABSOLUTE = re.compile(rb'(?<![A-Za-z0-9])[A-Za-z]:[\\/]|(?:^|[\s"\'=(\[,])(?:/|\\\\)[A-Za-z0-9._~$-]', re.M)


def absolute_paths(folder: Path) -> list:
    """(file, match) for every absolute path in a written file under folder."""
    out = []
    for f in sorted(folder.rglob("*")):
        if f.is_file():
            out += [(f.name, m.group(0).decode("utf-8", "replace")) for m in ABSOLUTE.finditer(f.read_bytes())]
    return out


class FakeHome:
    """HOME and USERPROFILE pointed at the dev-bin's parent for both runners, so the --dev-bin path lies under the
    home folder wherever the repo lives (MAC-TEST-036: on macOS the repo is under the home folder, on Windows not)."""
    KEYS = ("HOME", "USERPROFILE")

    def __init__(self, folder: Path):
        self.folder, self.saved = folder, {}

    def __enter__(self):
        self.saved = {k: os.environ.get(k) for k in self.KEYS}
        for k in self.KEYS:
            os.environ[k] = str(self.folder)
        return self

    def __exit__(self, *exc):
        for k, v in self.saved.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--mg-evidence", required=True)
    ap.add_argument("--dev-bin", required=True)
    a = ap.parse_args(argv)
    c = E.Case(a)
    dev = ["--dev-bin", a.dev_bin, "--dry-run", "--clock", E.CLOCK]
    with P.Planted() as pl:
        for name, result in CASES:
            plant(pl, result, notes=[f"planted note of {name}"])
            t0 = time.monotonic()
            t_old, t_new, _, _ = c.pair(name, pl, ["E90", *dev])
            res = json.loads(t_new.get("r6-dry/E-90/result.json", b"{}") or b"{}")
            print(f"{name}: both runs {time.monotonic() - t0:.2f} s; outcome {res.get('outcome')} {res.get('reason', '')}")
            if name == "wording":
                dev_md = t_new.get("r6-dry/E-90/deviations.md", b"").decode("utf-8")
                E.expect(dev_md.count("wording guard: result.md line") >= 5, f"wording: guard lines {dev_md!r}")
        # FR-004 raw_tables: a raw.json the run wrote, then a declared not-representable reason
        plant(pl, CASES[0][1])
        (pl.root / "planted_raw.json").write_text(json.dumps({"rows": [[1, 2.5, "a"], [2, None, "b"]]}), encoding="utf-8")
        _, t_new, _, _ = c.pair("raw-json", pl, ["E90", *dev])
        man = json.loads(t_new.get("r6-dry/E-90/manifest.json", b"{}") or b"{}")
        E.expect(set((man.get("raw_tables") or {})) == {"raw.json"}, f"raw-json: raw_tables {man.get('raw_tables')}")
        (pl.root / "planted_raw.json").unlink()
        analysis = pl.root / "scripts/experiments/e90/analysis.py"
        analysis.write_text(NOT_REPRESENTABLE + STANDIN, encoding="utf-8")
        _, t_new, _, _ = c.pair("raw-not-representable", pl, ["E90", *dev])
        man = json.loads(t_new.get("r6-dry/E-90/manifest.json", b"{}") or b"{}")
        E.expect((man.get("raw_tables") or {}).get("not_representable") == "planted: per-song rows are not a table",
                 f"raw-not-representable: raw_tables {man.get('raw_tables')}")
        plant(pl, CASES[0][1])
        ev = ["--evidence-dir", str(pl.root / "out" / "evidence")]
        t_old, t_new, _, _ = c.pair("evidence-dir", pl, ["E90", *dev, *ev], declared=declared_command)
        E.expect(any(k.endswith("runner-run.json") for k in t_new), "evidence-dir: runner-run.json not written")
        rr = pl.tmp / "new-evidence-dir" / "evidence" / "runner-run.json"
        cmd = json.loads(rr.read_text(encoding="utf-8")) if rr.is_file() else {}
        E.expect(cmd.get("command", "").startswith("mg_evidence run --entry E90"), f"runner-run.json command {cmd}")
        E.expect(not home_paths(pl.tmp / "new-evidence-dir"), "a written file holds the home-directory path")
        E.expect(" --dev-bin <dev-bin> " in cmd.get("command", "") + " ", f"runner-run.json --dev-bin not a placeholder {cmd}")
        held = absolute_paths(pl.tmp / "new-evidence-dir")
        E.expect(not held, f"written files hold absolute paths: {held[:6]}")
        # MAC-TEST-036: the same with the dev-bin under the home folder, whatever the repo location: no written file
        # holds the home folder, the dev-bin path or any absolute path. mg_evidence writes the declared runner-run
        # command with the <dev-bin> placeholder; the oracle writes ~/<rest> there (run_experiment.py Context.rel).
        dev_bin = Path(a.dev_bin).resolve()
        with FakeHome(dev_bin.parent):
            plant(pl, CASES[0][1])
            t_old, t_new, _, _ = c.pair("evidence-dir-home", pl, ["E90", *dev, *ev], declared=declared_command)
            rr = pl.tmp / "new-evidence-dir-home" / "evidence" / "runner-run.json"
            cmd = json.loads(rr.read_text(encoding="utf-8")) if rr.is_file() else {}
            E.expect(" --dev-bin <dev-bin> " in cmd.get("command", "") + " ", f"home: runner-run.json command {cmd}")
            for side in ("old", "new"):
                held = home_paths(pl.tmp / f"{side}-evidence-dir-home", dev_bin)
                E.expect(not held, f"home ({side}): written files hold the home or dev-bin path: {held}")
            held = absolute_paths(pl.tmp / "new-evidence-dir-home")
            E.expect(not held, f"home: written files hold absolute paths: {held[:6]}")
        # new only: non-finite number (declared allow_nan difference) and an unwritable evidence dir
        (pl.root / "planted_result.json").write_text('{"outcome": "support", "primary": {"estimate": Infinity}}',
                                                     encoding="utf-8")
        r = c.new(pl.root, ["E90", *dev], pl.tmp)
        E.expect(r.returncode == 5, f"non-finite: exit {r.returncode} {r.stderr[-300:]!r}")
        if (pl.root / "out").exists():
            import shutil
            shutil.rmtree(pl.root / "out")
        plant(pl, CASES[0][1])
        blocker = pl.tmp / "a-file"
        blocker.write_text("x", encoding="utf-8")
        r = c.new(pl.root, ["E90", *dev, "--evidence-dir", str(blocker / "sub")], pl.tmp)
        E.expect(r.returncode == 3, f"unwritable evidence dir: exit {r.returncode} {r.stderr[-300:]!r}")

    # row O5: the committed result.md files as text only
    files = subprocess.run(["git", "-C", str(REPO), "ls-files", "*result.md"], capture_output=True, text=True,
                           timeout=60).stdout.split()
    E.expect(len(files) > 0, "O5: no committed result.md files")
    for rel in files:
        if rel.startswith("out/"):
            continue
        text = (REPO / rel).read_text(encoding="utf-8")
        old = [(p["line"], p["rule"], p["text"]) for p in R.wording_problems(text)]
        r = subprocess.run([a.mg_evidence, "result", "wording", str(REPO / rel), "--root", str(REPO), "--json"],
                           capture_output=True, timeout=120)
        try:
            doc = json.loads(r.stdout.decode("utf-8"))
            res = doc.get("result") or {}
            found = [f for x in (res.get("files") or [res]) for f in (x.get("problems") or x.get("findings") or [])]
            new = [(p["line"], p["rule"], p["text"]) for p in found]
        except (ValueError, KeyError, AttributeError, TypeError):
            new = None
        E.expect(old == new, f"O5 {rel}: old {old[:3]} new {new if new is None else new[:3]}")

    if E.FAIL:
        print(f"r7_run_rendering: FAIL ({len(E.FAIL)} of {E.COUNT[0]} checks)")
        return 1
    print(f"r7_run_rendering: OK ({E.COUNT[0]} checks)")
    return 0


if __name__ == "__main__":
    os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
    sys.exit(main(sys.argv[1:]))
