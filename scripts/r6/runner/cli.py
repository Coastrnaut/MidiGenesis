"""Command line of the experiment runner (contracts/runner-cli.md). Pipeline (first failing step ends the run with
outcome `not_run: <code>`, exit 7, run files still written):

 1 entry lookup (unknown id: exit 2, nothing written)       6 registered: fixture manifest vs record (fixture_mismatch)
 2 entry hash = Index hash = frozen hash (freeze_mismatch)   7 registered: driving tree clean (dirty_tree)
 3 analysis module present (analysis_missing)                8 contrast entries: method gate (method_not_validated)
 4 registered: claim-table rules frozen (rules_not_frozen)   9 analysis
 5 registered: evidence build (wrong_build)                 10 result validation (exit 5: not_run: invalid_result)
"""
import argparse
import datetime as _dt
import hashlib
import importlib.util
import json
import shutil
import subprocess
import sys
import traceback
from pathlib import Path

from . import (CONFIGURATIONS, DRY_RESULTS, EVIDENCE_BUILD, EXIT_IO, EXIT_OK, EXIT_REFUSED, EXIT_USAGE,
               EXIT_VALIDATION, EXPERIMENTS, FIXTURE_MANIFEST, FROZEN, RESULTS, RULES, RUNNER_VERSION,
               VALIDATED_METHODS)
from . import build_check, freeze
from . import entry as E
from . import result as R
from .context import Context, qt_path_env

RUN_FILES = ("manifest.json", "attempts.jsonl", "deviations.md", "result.json", "result.md")
STUDIO_CLIS = ("midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core")


class Refusal(Exception):
    def __init__(self, code: str, detail: str = ""):
        super().__init__(code)
        self.code = code
        self.detail = detail

    @property
    def reason(self):
        return f"{self.code}: {self.detail}" if self.detail else self.code


def _utc(clock):
    return clock or _dt.datetime.now(_dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def _write_json(path: Path, doc):
    path.write_bytes((json.dumps(doc, indent=2, sort_keys=True, allow_nan=False) + "\n").encode("utf-8"))


def _read_json(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return None


def _sha256_bytes(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def scripts_r6_sha256(root: Path):
    """sha256 over `<sha256>  <path>` lines of every file under scripts/r6 (sorted, __pycache__ excluded, CRLF
    normalised so checkouts agree)."""
    base = root / "scripts" / "r6"
    if not base.is_dir():
        return None
    lines = []
    for f in sorted(base.rglob("*")):
        if f.is_file() and "__pycache__" not in f.parts and not f.name.endswith(".pyc"):
            data = f.read_bytes().replace(b"\r\n", b"\n")
            lines.append(f"{_sha256_bytes(data)}  {f.relative_to(root).as_posix()}")
    return _sha256_bytes("\n".join(lines).encode("utf-8"))


def git(root: Path, *args):
    try:
        p = subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return p.stdout if p.returncode == 0 else None


def validated_methods(root: Path) -> dict:
    doc = _read_json(root / VALIDATED_METHODS)
    methods = (doc or {}).get("methods") if isinstance(doc, dict) else None
    return methods if isinstance(methods, dict) else {}


def _is_validated(methods: dict, mid: str) -> bool:
    rec = methods.get(mid)
    return isinstance(rec, dict) and rec.get("status") == "validated"


def parse_args(argv):
    ap = argparse.ArgumentParser(prog="run_experiment.py", add_help=True)
    ap.add_argument("entry")
    ap.add_argument("--bin-root")
    ap.add_argument("--dev-bin")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--mock", action="store_true")
    ap.add_argument("--use-fallback", action="store_true")
    ap.add_argument("--seeds")
    ap.add_argument("--out")
    ap.add_argument("--evidence-dir")
    ap.add_argument("--root")
    ap.add_argument("--clock")
    return ap.parse_args(argv)


def main(argv) -> int:
    try:
        a = parse_args(argv)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[3]
    eid = a.entry.upper()
    if not E.ENTRY_ID.match(eid):
        print(f"error: entry id {a.entry!r} is not of the form Exx", file=sys.stderr)
        return EXIT_USAGE
    if a.bin_root and a.dev_bin:
        print("error: --bin-root and --dev-bin exclude each other", file=sys.stderr)
        return EXIT_USAGE
    seeds = None
    if a.seeds:
        try:
            seeds = [int(s) for s in a.seeds.split(",") if s.strip()]
        except ValueError:
            print("error: --seeds takes a comma-separated list of integers", file=sys.stderr)
            return EXIT_USAGE
    mode = "registered" if (a.bin_root and not a.dry_run and not a.mock) else "dry"
    if a.dev_bin and mode == "registered":
        return EXIT_USAGE
    try:
        entries, index = E.load(root, EXPERIMENTS)
    except OSError as e:
        print(f"error: cannot read {EXPERIMENTS}: {e}", file=sys.stderr)
        return EXIT_IO
    entry = entries.get(eid)
    if entry is None:
        print(f"error: entry {eid} is not registered in {EXPERIMENTS}", file=sys.stderr)
        return EXIT_USAGE
    nn = entry.number.zfill(2)
    if mode == "registered":
        out_dir = root / RESULTS / f"E-{nn}"
        if (out_dir / "result.json").is_file():
            print(f"error: a recorded result exists in {RESULTS}/E-{nn}; a recorded outcome is never re-run",
                  file=sys.stderr)
            return EXIT_REFUSED
    else:
        out_dir = Path(a.out).resolve() if a.out else root / DRY_RESULTS / f"E-{nn}"
    try:
        out_dir.mkdir(parents=True, exist_ok=True)
        for name in RUN_FILES:
            if (out_dir / name).exists():
                (out_dir / name).unlink()
    except OSError as e:
        print(f"error: output folder not writable: {e}", file=sys.stderr)
        return EXIT_IO
    return Run(a, root, entry, mode, out_dir, seeds).execute()


class Run:
    def __init__(self, a, root, entry, mode, out_dir, seeds):
        self.a, self.root, self.entry, self.mode, self.out_dir = a, root, entry, mode, out_dir
        self.started = _utc(a.clock)
        self.deviations = []
        self.checks = []
        fm_path = root / FIXTURE_MANIFEST
        self.fixture_manifest = _read_json(fm_path)
        self.fixture_manifest_sha256 = (_sha256_bytes(fm_path.read_bytes().replace(b"\r\n", b"\n"))
                                        if fm_path.is_file() else None)
        self.fixture_set_sha256 = (self.fixture_manifest or {}).get("set_sha256")
        default_seeds = (self.fixture_manifest or {}).get("run_seeds") or []
        self.seeds = seeds if seeds is not None else list(default_seeds)
        if seeds is not None and mode == "registered":
            self.deviations.append(f"seeds overridden on the command line: {seeds} (default {default_seeds})")
        self.bin_dirs = {}
        if a.bin_root:
            for cfg in CONFIGURATIONS:
                if (Path(a.bin_root) / cfg).is_dir():
                    self.bin_dirs[cfg] = (Path(a.bin_root) / cfg).resolve()
        elif a.dev_bin:
            for cfg in CONFIGURATIONS:
                self.bin_dirs[cfg] = Path(a.dev_bin).resolve()
        self.provenance = {}
        self.evidence_source_commit = None
        self.method_gate = "skipped"
        self.methods_refused = []
        self.fallback_used = None
        self.rules_frozen = None
        self.ctx = Context(root, entry, mode, a.mock, self.seeds, out_dir, self.bin_dirs, self.fixture_manifest,
                           out_dir / "attempts.jsonl")
        (out_dir / "attempts.jsonl").write_bytes(b"")

    def step(self, name, ok, detail=""):
        status = "pass" if ok else "fail"
        self.checks.append({"step": name, "status": status, "detail": detail})
        self.ctx.check(name, status, detail)

    def skip(self, name, detail):
        self.checks.append({"step": name, "status": "skipped", "detail": detail})
        self.ctx.check(name, "skipped", detail)

    # -- checks --------------------------------------------------------------------------------------------------
    def check_freeze(self):
        e = self.entry
        frozen = freeze.read_frozen(self.root) or {}
        fz = (frozen.get("entries") or {}).get(e.id)
        if e.index_sha256 != e.sha256 or fz != e.sha256:
            self.step("entry_hash", False, f"computed {e.sha256}, Index {e.index_sha256}, frozen {fz}")
            raise Refusal("freeze_mismatch", f"{e.id} computed {e.sha256} registered {e.index_sha256} frozen {fz}")
        self.step("entry_hash", True, e.sha256)

    def analysis_path(self):
        return self.root / "scripts" / "r6" / f"e{self.entry.number.zfill(2)}" / "analysis.py"

    def check_analysis(self):
        p = self.analysis_path()
        if not p.is_file():
            self.step("analysis_module", False, "missing")
            raise Refusal("analysis_missing", f"scripts/r6/e{self.entry.number.zfill(2)}/analysis.py")
        self.step("analysis_module", True, p.relative_to(self.root).as_posix())

    def check_rules(self):
        frozen = freeze.read_frozen(self.root) or {}
        want = (frozen.get("claim_table_rules") or {}).get("sha256")
        got = freeze.rules_sha256(self.root)
        self.rules_frozen = got is not None and want == got
        self.rules_sha256 = got
        if self.mode != "registered":
            self.skip("claim_table_rules", f"dry run (frozen: {self.rules_frozen})")
            return
        if not self.rules_frozen:
            self.step("claim_table_rules", False, f"file {got}, frozen {want}")
            raise Refusal("rules_not_frozen", f"{RULES} sha256 {got} != frozen {want}")
        self.step("claim_table_rules", True, got)

    def check_build(self):
        if self.mode != "registered":
            env_dir = next(iter(self.bin_dirs.values()), None)
            for cfg in self.entry.configurations:
                if cfg in self.bin_dirs:
                    self.provenance[cfg] = {"clis": build_check.describe_tree(self.bin_dirs[cfg], STUDIO_CLIS,
                                                                              qt_path_env(self.bin_dirs[cfg]))}
            self.skip("evidence_build", "dry run (binaries not checked)" if env_dir else "dry run without binaries")
            return
        record = _read_json(self.root / EVIDENCE_BUILD)
        if record is None:
            self.step("evidence_build", False, "record missing")
            raise Refusal("wrong_build", f"{EVIDENCE_BUILD} missing")
        self.evidence_source_commit = record.get("source_commit")
        any_dir = Path(self.a.bin_root).resolve()
        ok, reason, prov = build_check.check(record, any_dir, self.entry.configurations,
                                             env=None)
        self.provenance = prov
        if not ok:
            self.step("evidence_build", False, reason)
            code, _, detail = reason.partition(": ")
            raise Refusal(code, detail)
        self.step("evidence_build", True, f"source commit {self.evidence_source_commit}")
        self.record = record

    def check_fixture(self):
        if self.mode != "registered":
            if self.fixture_manifest is None:
                self.skip("fixture_manifest", f"{FIXTURE_MANIFEST} missing (recorded as null)")
            else:
                self.skip("fixture_manifest", f"dry run (set {self.fixture_set_sha256})")
            return
        want = (getattr(self, "record", None) or {}).get("fixture_set_sha256")
        if self.fixture_manifest is None or self.fixture_set_sha256 != want:
            self.step("fixture_manifest", False, f"set {self.fixture_set_sha256}, record {want}")
            raise Refusal("fixture_mismatch", f"fixture set {self.fixture_set_sha256} != evidence build {want}")
        self.step("fixture_manifest", True, self.fixture_set_sha256)

    def check_clean(self):
        head = git(self.root, "rev-parse", "HEAD")
        status = git(self.root, "status", "--porcelain")
        self.driving_commit = head.strip() if head else None
        self.driving_clean = status is not None and status.strip() == ""
        if self.mode != "registered":
            self.skip("clean_tree", f"dry run (clean: {self.driving_clean})")
            return
        if not self.driving_clean:
            self.step("clean_tree", False, "uncommitted changes" if status is not None else "not a git tree")
            raise Refusal("dirty_tree", "the driving tree has uncommitted changes or is not a git tree")
        self.step("clean_tree", True, self.driving_commit)

    def check_methods(self):
        e = self.entry
        if not e.confirmatory:
            self.method_gate = "skipped"
            self.skip("method_gate", f"weight {e.weight or '-'} (no inferential primary)")
            return
        self.method_gate = "checked"
        known = validated_methods(self.root)
        refused = [m for m in e.methods if not _is_validated(known, m)]
        self.methods_refused = refused
        if not refused:
            self.step("method_gate", True, ", ".join(e.methods) or "no methods named")
            return
        if self.a.use_fallback and e.fallback and (e.fallback == "descriptive" or _is_validated(known, e.fallback)):
            self.fallback_used = e.fallback
            self.deviations.append(f"method {', '.join(refused)} refused (not validated in {VALIDATED_METHODS}); "
                                   f"pre-named fallback {e.fallback} used")
            self.step("method_gate", True, f"refused {', '.join(refused)}; fallback {e.fallback} used")
            self.ctx.fallback_active = True
            self.ctx.methods_refused = refused
            return
        self.step("method_gate", False, f"not validated: {', '.join(refused)}")
        raise Refusal("method_not_validated", ", ".join(refused))

    # -- analysis ------------------------------------------------------------------------------------------------
    def analyze(self):
        p = self.analysis_path()
        spec = importlib.util.spec_from_file_location(f"r6_analysis_e{self.entry.number}", p)
        mod = importlib.util.module_from_spec(spec)
        sys.path.insert(0, str(p.parent))
        try:
            spec.loader.exec_module(mod)
            return mod.analyze(self.ctx)
        finally:
            sys.path.remove(str(p.parent))

    # -- output --------------------------------------------------------------------------------------------------
    def manifest(self, outcome, exit_code):
        e = self.entry
        first = next(iter(self.provenance.values()), {}) if self.provenance else {}
        cli_versions = [c.get("version_json") or {} for cfg in self.provenance.values()
                        for c in (cfg.get("clis") or {}).values()]
        v0 = cli_versions[0] if cli_versions else {}
        if not hasattr(self, "driving_commit"):
            head = git(self.root, "rev-parse", "HEAD")
            status = git(self.root, "status", "--porcelain")
            self.driving_commit = head.strip() if head else None
            self.driving_clean = status is not None and status.strip() == ""
        if not hasattr(self, "rules_sha256"):
            self.rules_sha256 = freeze.rules_sha256(self.root)
            frozen = freeze.read_frozen(self.root) or {}
            self.rules_frozen = (self.rules_sha256 is not None and
                                 (frozen.get("claim_table_rules") or {}).get("sha256") == self.rules_sha256)
        return {
            "schema": "midigenesis.r6.run_manifest.v1",
            "entry": e.id, "entry_sha256": e.sha256, "entry_index_sha256": e.index_sha256,
            "mode": self.mode, "mock": bool(self.a.mock), "of_record": self.mode == "registered",
            "runner_version": RUNNER_VERSION, "scripts_r6_sha256": scripts_r6_sha256(self.root),
            "driving_commit": self.driving_commit, "driving_clean": self.driving_clean,
            "evidence_source_commit": self.evidence_source_commit if self.mode == "registered" else v0.get("sourceCommit"),
            "preset": first.get("preset"),
            "compiler": first.get("compiler") or v0.get("compiler"),
            "compiler_flags": {"fp": first.get("fp_mode") or v0.get("fpMode")},
            "build_type": first.get("build_type") or v0.get("buildType"),
            "qt": first.get("qt") if "qt" in first else v0.get("qt"),
            "engine_version": first.get("engine_version") or v0.get("engineVersion"),
            "configurations": self.provenance,
            "binary_sha256": "informational only (never used in a check; MSVC binaries embed paths and timestamps)",
            "seeds": self.seeds,
            "fixture_set_sha256": self.fixture_set_sha256, "fixture_manifest_sha256": self.fixture_manifest_sha256,
            "weight": e.weight, "family": e.family, "moves": e.moves, "methods": e.methods, "fallback": e.fallback,
            "support_rule": e.support_rule, "configurations_declared": e.configurations,
            "method_gate": self.method_gate, "methods_refused": self.methods_refused,
            "fallback_used": self.fallback_used,
            "claim_table_rules_sha256": self.rules_sha256, "claim_table_rules_frozen": self.rules_frozen,
            "checks": self.checks,
            "studio_calls": self.ctx.calls, "exclusions": self.ctx.exclusions,
            "started_utc": self.started, "ended_utc": _utc(self.a.clock),
            "outcome": outcome, "exit_code": exit_code,
            "reuse_key": ["entry_sha256", "evidence_source_commit", "preset", "compiler", "seeds",
                          "fixture_set_sha256", "driving_commit", "scripts_r6_sha256", "runner_version"],
        }

    def finish(self, res: dict, exit_code: int) -> int:
        e = self.entry
        res = dict(res)
        res.update({"schema": "midigenesis.r6.result.v1", "entry": e.id, "entry_sha256": e.sha256,
                    "mode": self.mode, "of_record": self.mode == "registered", "weight": e.weight,
                    "family": e.family, "moves": e.moves, "support_rule": e.support_rule,
                    "exclusions": self.ctx.exclusions,
                    "paper_consequence": R.paper_consequence(e, res.get("outcome"))})
        if self.fallback_used:
            res["fallback_used"] = self.fallback_used
        _write_json(self.out_dir / "result.json", res)
        (self.out_dir / "result.md").write_bytes(R.render_md(res).encode("utf-8"))
        dev = [f"# Deviations {e.id}", ""]
        dev += [f"- {d}" for d in self.deviations] if self.deviations else ["none"]
        if self.ctx.notes:
            dev += ["", "## Notes", ""] + [f"- {n}" for n in self.ctx.notes]
        (self.out_dir / "deviations.md").write_bytes(("\n".join(dev) + "\n").encode("utf-8"))
        _write_json(self.out_dir / "manifest.json", self.manifest(res["outcome"], exit_code))
        if self.a.evidence_dir:
            ev = Path(self.a.evidence_dir).resolve()
            ev.mkdir(parents=True, exist_ok=True)
            files = {}
            for name in RUN_FILES:
                shutil.copyfile(self.out_dir / name, ev / name)
                files[name] = _sha256_bytes((ev / name).read_bytes())
            _write_json(ev / "runner-run.json", {
                "command": "python -I scripts/r6/run_experiment.py " + " ".join(self._printable_argv()),
                "exit_code": exit_code, "outcome": res["outcome"], "files_sha256": files,
                "revision": getattr(self, "driving_commit", None)})
        word = res["outcome"] + (f": {res['reason']}" if res.get("reason") and res["outcome"] in ("not_run", "not_estimable") else "")
        print(f"outcome: {word}")
        return exit_code

    def _printable_argv(self):
        a = self.a
        out = [self.entry.id]
        for flag, val in (("--bin-root", a.bin_root), ("--dev-bin", a.dev_bin), ("--seeds", a.seeds)):
            if val:
                out += [flag, self.ctx.rel(val) if flag != "--seeds" else val]
        for flag, on in (("--dry-run", a.dry_run), ("--mock", a.mock), ("--use-fallback", a.use_fallback)):
            if on:
                out.append(flag)
        return out

    def execute(self) -> int:
        try:
            self.check_freeze()
            self.check_analysis()
            self.check_rules()
            self.check_build()
            self.check_fixture()
            self.check_clean()
            self.check_methods()
        except Refusal as r:
            return self.finish({"outcome": "not_run", "reason": r.reason}, EXIT_REFUSED)
        try:
            res = self.analyze()
        except Exception as ex:  # an analysis crash is a refusal of the analysis, recorded with its type
            self.deviations.append("analysis raised " + type(ex).__name__ + ": " +
                                   traceback.format_exception_only(type(ex), ex)[-1].strip())
            return self.finish({"outcome": "not_run", "reason": f"analysis_error: {type(ex).__name__}"},
                               EXIT_REFUSED)
        problems = R.validate(res, self.entry)
        if problems:
            for p in problems:
                print(f"error: invalid analysis result: {p}", file=sys.stderr)
            self.deviations.append("analysis result rejected: " + "; ".join(problems))
            return self.finish({"outcome": "not_run", "reason": "invalid_result: " + "; ".join(problems)},
                               EXIT_VALIDATION)
        code = EXIT_REFUSED if res["outcome"] == "not_run" else EXIT_OK
        return self.finish(res, code)
