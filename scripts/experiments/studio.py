"""Operator wrapper (MG-729, R6-182): `python -I scripts/experiments/studio.py op <verb> ...`.

A convenience entry point for recorded runs, not a capability gate: it starts the studio CLI and the experiment runner
from one table of argv templates and appends every child it starts to out/r6-operator/<session>/transcript.jsonl.
Verbs: plan, run, studio, status, verify, replay, report (table VERBS). One JSON document on stdout, diagnostics on
stderr, and only the R6-061 exit codes (table EXIT); a negative verdict is exit 0 with `result.outcome`. Offline: no
verb records consent, raises a budget, selects a provider or opens a network connection. Children run one at a time
(the plan allows at most 4), with an argv list (no shell), below-normal priority, the session scratch folder as
working directory and the build tree's Qt bin folder first on PATH; a failed step is never retried.
Documentation: docs/lab/engineering/rounds/round6/operator/op-cli.md. MG-737 adds the hash chain, MG-740 agent-free
replay and MG-752 the typed client and the verbs for new experiments.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

WRAPPER_VERSION = "mg.r6.operator/0 (MG-729)"
OUTPUT_SCHEMA = "mg.r6.operator/0"
TRANSCRIPT_SCHEMA = "mg.r6.operator.transcript/0"
PLAN_SCHEMA = "mg.r6.operator.plan/0"
REPO = Path(__file__).resolve().parents[2]

# The R6-061 exit codes the wrapper uses (the one table; no number appears anywhere else in this file).
EXIT = {"ok": 0, "internal": 1, "usage": 2, "io": 3, "validation": 5, "refused": 7}

# Every child the wrapper starts comes from this table. Placeholders in braces are filled per call; a list value is
# spliced in. Recorded argv keep the anchors {root}, {repo}, {sessions}, {scratch}, {bin}, {home} and {python} (no home
# paths).
RUNNER = "{repo}/scripts/experiments/run_experiment.py"  # this repository's runner; --root may name a planted root
TEMPLATES = {
    "catalog": ["{bin}/{program}", "studio", "--help", "--json"],
    "version": ["{bin}/{program}", "--version", "--json"],
    "studio": ["{bin}/{program}", "studio", "{words}", "{options}", "--json"],
    "runner-dry-run": ["{python}", "-I", RUNNER, "{entry}", "--dry-run", "--dev-bin", "{bin}", "--out", "{scratch}/plan",
                       "--root", "{root}"],
    "runner": ["{python}", "-I", RUNNER, "{entry}", "{build}", "--out", "{scratch}/run", "--root", "{root}"],
}
OUTCOMES = ("completed", "step_unexpected_exit", "verified", "chain_broken", "replayed", "replay_mismatch")
SESSION_NAME = re.compile(r"^[A-Za-z0-9._-]{1,64}$")
HOST_OPTIONS = ("input", "project", "score", "clock", "seed", "base-revision")  # studio host options, not params
PROGRAMS = ("midigenesis_ws", "midigenesis_studio_core")
MAX_CHILDREN = 4  # the plan's cap; the wrapper runs one child at a time
CHILD_TIMEOUT = 900


class OpError(Exception):
    """A refusal with an EXIT key (usage, io, validation, refused) and a stable code."""

    def __init__(self, key, code, message):
        super().__init__(message)
        self.key, self.code, self.message = key, code, message


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def canonical(doc) -> bytes:
    return json.dumps(doc, sort_keys=True, separators=(",", ":")).encode("utf-8")


def exe(name: str) -> str:
    return name + ".exe" if os.name == "nt" else name


# ------------------------------------------------------------------------------------------------ options
def parse_options(tokens, allowed):
    """`--name value` / `--flag` pairs. allowed: name -> "value" | "flag" | "list". Unknown options are usage errors."""
    opts, positional, i = {}, [], 0
    while i < len(tokens):
        t = tokens[i]
        if not t.startswith("--"):
            positional.append(t)
            i += 1
            continue
        name = t[2:]
        kind = allowed.get(name)
        if kind is None:
            raise OpError("usage", "op.usage.unknown_option", f"unknown option --{name}")
        if kind == "flag":
            opts[name] = True
            i += 1
            continue
        if i + 1 >= len(tokens):
            raise OpError("usage", "op.usage.missing_value", f"--{name} needs a value")
        if kind == "list":
            opts.setdefault(name, []).append(tokens[i + 1])
        else:
            opts[name] = tokens[i + 1]
        i += 2
    return opts, positional


COMMON = {"session": "value", "sessions": "value", "root": "value"}


# ------------------------------------------------------------------------------------------------ session
class Session:
    """out/r6-operator/<name>/: transcript.jsonl (recorded), session.json (local paths), plan.json, catalog.json, scratch/."""

    def __init__(self, opts, need=True, create=False):
        name = opts.get("session")
        if not name:
            raise OpError("usage", "op.usage.missing_session", "--session NAME is required")
        if not SESSION_NAME.match(name):
            raise OpError("validation", "op.validation.session", "field session: 1-64 letters, digits, '.', '_' or '-'")
        self.name = name
        self.root = Path(opts.get("root") or REPO).resolve()
        self.sessions = Path(opts.get("sessions") or self.root / "out" / "r6-operator").resolve()
        self.dir = self.sessions / name
        self.scratch = self.dir / "scratch"
        self.transcript = self.dir / "transcript.jsonl"
        self.local = json.loads((self.dir / "session.json").read_text(encoding="utf-8")) if self.exists() else {}
        if create and self.exists():
            raise OpError("refused", "op.refused.session_exists", f"session {name} exists; its plan is fixed")
        if need and not create and not self.exists():
            raise OpError("io", "op.io.no_session", f"session {name} does not exist")

    def exists(self):
        return self.transcript.is_file()

    def anchors(self, bin_dir=None):
        a = [("{scratch}", self.scratch), ("{sessions}", self.sessions), ("{root}", self.root), ("{repo}", REPO),
             ("{home}", Path.home())]
        b = bin_dir or self.local.get("bin")
        if b:
            a.insert(1, ("{bin}", Path(b).resolve()))
        return a

    def anchor(self, value: str, bin_dir=None) -> str:
        v = value.replace("\\", "/")
        if v == sys.executable.replace("\\", "/"):
            return "{python}"
        for token, path in self.anchors(bin_dir):
            p = str(path).replace("\\", "/")
            if v == p or v.startswith(p + "/"):
                return token + v[len(p):]
        return value

    def expand(self, value: str, bin_dir=None, scratch=None) -> str:
        if value == "{python}":
            return sys.executable
        for token, path in self.anchors(bin_dir):
            if token == "{scratch}" and scratch is not None:
                path = scratch
            if value.startswith(token):
                return str(path).replace("\\", "/") + value[len(token):]
        return value

    def records(self):
        return [json.loads(line) for line in self.transcript.read_text(encoding="utf-8").splitlines() if line.strip()]

    def append(self, recs):
        seq = len(self.records()) if self.exists() else 0
        with self.transcript.open("ab") as f:
            for r in recs:
                seq += 1
                f.write(canonical(dict(r, seq=seq)) + b"\n")

    def create(self, header, pending, local):
        """Write session.json, then the header (seq 1) followed by the children already run for it."""
        self.dir.mkdir(parents=True, exist_ok=True)
        (self.dir / "session.json").write_text(json.dumps(local, indent=2, sort_keys=True), encoding="utf-8")
        self.local = local
        self.append([dict(header, kind="header", schema=TRANSCRIPT_SCHEMA, session=self.name,
                          wrapper_version=WRAPPER_VERSION)] + pending)


# ------------------------------------------------------------------------------------------------ children
def qt_env(bin_dir: Path):
    """Environment with the build tree's Qt bin folder first on PATH (preamble P5); unchanged when no cache names Qt."""
    env = dict(os.environ)
    for folder in (bin_dir, bin_dir.parent, bin_dir.parent.parent):
        cache = folder / "CMakeCache.txt"
        if cache.is_file():
            for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
                if line.startswith("Qt6_DIR:"):
                    qt_bin = Path(line.split("=", 1)[1].strip()).parents[2] / "bin"
                    env["PATH"] = str(qt_bin) + os.pathsep + env.get("PATH", "")
                    return env
    return env


def fill(template_id, values):
    argv = []
    for part in TEMPLATES[template_id]:
        if part in ("{words}", "{options}", "{build}"):
            argv += values[part[1:-1]]
            continue
        for key, val in dict(values, repo=str(REPO)).items():
            if isinstance(val, str):
                part = part.replace("{" + key + "}", val)
        argv.append(part)
    return argv


def run_child(session, verb, template_id, argv, bin_dir, scratch=None):
    """Start one child (argv list, no shell) and return (record, stdout bytes). Never retried."""
    cwd = Path(scratch or session.scratch)
    cwd.mkdir(parents=True, exist_ok=True)
    # The child gets exactly the argv a replay would rebuild from the record (anchored, forward slashes).
    recorded = [session.anchor(a, bin_dir) for a in argv]
    argv = [session.expand(a, bin_dir, scratch) for a in recorded]
    flags = 0
    if os.name == "nt":
        flags = subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS
    try:
        proc = subprocess.run(argv, capture_output=True, cwd=str(cwd), env=qt_env(Path(bin_dir)), timeout=CHILD_TIMEOUT,
                              creationflags=flags, shell=False)
        code, out, err = proc.returncode, proc.stdout, proc.stderr
    except FileNotFoundError as e:
        raise OpError("io", "op.io.no_binary", f"cannot start {Path(argv[0]).name}: {e.strerror}")
    except subprocess.TimeoutExpired as e:
        code, out, err = None, e.stdout or b"", e.stderr or b""
    rec = {"kind": "child", "verb": verb, "template": template_id, "argv": recorded,
           "cwd": session.anchor(str(cwd), bin_dir), "exit": code, "stdout_sha256": sha256(out), "stdout_bytes": len(out),
           "stderr_sha256": sha256(err), "stderr_bytes": len(err)}
    return rec, out


def program_for(bin_dir: Path, wanted=None):
    names = [wanted] if wanted else list(PROGRAMS)
    for name in names:
        if (bin_dir / exe(name)).is_file():
            return name
    raise OpError("io", "op.io.no_binary", f"no {' or '.join(names)} in the binary folder")


def json_out(data: bytes):
    try:
        doc = json.loads(data.decode("utf-8"))
        return doc if isinstance(doc, dict) else None
    except (ValueError, UnicodeDecodeError):
        return None


# ------------------------------------------------------------------------------------------------ validation
def find_command(catalog, words):
    """(entry, remaining positional words) for the longest catalog `words` prefix, else a usage error."""
    best = None
    for c in catalog.get("commands", []):
        w = c.get("words", [])
        if words[:len(w)] == w and (best is None or len(w) > len(best["words"])):
            best = c
    if best is None:
        raise OpError("usage", "op.usage.unknown_request", f"unknown studio command {' '.join(words) or '(none)'}")
    return best, words[len(best["words"]):]


def check_value(name, value, spec):
    t = spec.get("type")
    if t == "boolean" and value not in (True, "true", "false"):
        return "expects true or false"
    if t == "integer" and not re.fullmatch(r"-?[0-9]+", str(value)):
        return "expects an integer"
    if t in ("object", "array") and value is True:
        return f"expects {'an object' if t == 'object' else 'a list'}"
    if t == "string":
        if value is True:
            return "expects a value"
        if "enum" in spec and value not in spec["enum"]:
            return f"expects one of {', '.join(spec['enum'])}"
        if "pattern" in spec and not re.search(spec["pattern"], value):
            return f"does not match {spec['pattern']}"
        if len(value) < spec.get("minLength", 0) or len(value) > spec.get("maxLength", len(value)):
            return "has the wrong length"
    return None


def validate(entry, params):
    schema = entry.get("params_schema") or {}
    props = schema.get("properties", {})
    for name, value in params.items():
        if name not in props:
            if schema.get("additionalProperties") is False:
                raise OpError("validation", "op.validation.params", f"field {name}: not a parameter of studio {entry['id']}")
            continue
        issue = check_value(name, value, props[name])
        if issue:
            raise OpError("validation", "op.validation.params", f"field {name}: {issue}")
    for name in schema.get("required", []):
        if name not in params:
            raise OpError("validation", "op.validation.params", f"field {name}: required by studio {entry['id']}")


# ------------------------------------------------------------------------------------------------ verbs
def verdict(session, verb, outcome, step=None, extra=None):
    session.append([{"kind": "verdict", "verb": verb, "outcome": outcome, "step": step}])
    return dict(extra or {}, outcome=outcome, step=step)


def version_records(session, verb, bin_dir, programs):
    recs, build = [], {}
    for p in programs:
        rec, out = run_child(session, verb, "version", fill("version", {"bin": str(bin_dir), "program": exe(p)}), bin_dir)
        recs.append(rec)
        doc = json_out(out.strip().splitlines()[-1] if out.strip() else b"") or {}
        build[p] = {"version_sha256": rec["stdout_sha256"], "source_commit": doc.get("sourceCommit")}
    return recs, build


def fetch_catalog(s, bin_dir, program):
    """Run the catalog child and keep the catalog in the session (one catalog per session)."""
    rec, out = run_child(s, "studio", "catalog", fill("catalog", {"bin": str(bin_dir), "program": exe(program)}), bin_dir)
    catalog = (json_out(out) or {}).get("result")
    if not isinstance(catalog, dict):
        raise OpError("io", "op.io.catalog", "the studio catalog could not be read")
    s.dir.mkdir(parents=True, exist_ok=True)
    (s.dir / "catalog.json").write_text(json.dumps(catalog, sort_keys=True), encoding="utf-8")
    return rec


def op_studio(tokens):
    opts, rest = split_op_options(tokens, dict(COMMON, bin="value", program="value", expect="list"))
    s = Session(opts, need=False)
    if not s.exists() and not opts.get("bin"):
        raise OpError("usage", "op.usage.missing_bin", "--bin DIR is required for a new session")
    bin_dir = Path(opts.get("bin") or s.local["bin"]).resolve()
    program = opts.get("program") or s.local.get("program") or program_for(bin_dir)
    program_for(bin_dir, program)
    if not s.exists():
        cat_rec = fetch_catalog(s, bin_dir, program)
        ver_recs, build = version_records(s, "studio", bin_dir, [program])
        s.create({"entry": None, "plan_sha256": None, "build": build}, [cat_rec] + ver_recs,
                 {"bin": str(bin_dir), "program": program, "root": str(s.root)})
    elif not (s.dir / "catalog.json").is_file():  # a planned session's first studio call
        s.append([fetch_catalog(s, bin_dir, program)])
    catalog = json.loads((s.dir / "catalog.json").read_text(encoding="utf-8"))
    # Validation before any process starts.
    words = []
    while rest and not rest[0].startswith("--"):
        words.append(rest.pop(0))
    entry, extra_words = find_command(catalog, words)
    params, i = {}, 0
    while i < len(rest):
        t = rest[i]
        if not t.startswith("--"):
            raise OpError("usage", "op.usage.positional", f"unexpected word {t} after the options")
        name = t[2:]
        value = rest[i + 1] if i + 1 < len(rest) and not rest[i + 1].startswith("--") else True
        if name not in HOST_OPTIONS and name != "json":
            params[name] = value
        i += 1 if value is True else 2
    if extra_words:
        params.setdefault("args", extra_words)
    validate(entry, params)
    if not all(re.fullmatch(r"[0-9]+", x) for x in opts.get("expect", [])):
        raise OpError("usage", "op.usage.expect", "--expect takes an exit code")
    expect = [int(x) for x in opts.get("expect", [])] or [EXIT["ok"]]
    argv = fill("studio", {"bin": str(bin_dir), "program": exe(program), "words": list(entry["words"]) + extra_words,
                           "options": [t for t in rest if t != "--json"]})
    rec, out = run_child(s, "studio", "studio", argv, bin_dir)
    s.append([rec])
    seq = len(s.records())
    outcome = "completed" if rec["exit"] in expect else "step_unexpected_exit"
    return verdict(s, "studio", outcome, None if outcome == "completed" else seq,
                   {"command": entry["id"], "child_exit": rec["exit"], "expected_exit": expect, "envelope": json_out(out)})


def split_op_options(tokens, allowed):
    """Op options anywhere in the tokens; everything else is returned in order for the studio command."""
    opts, rest, i = {}, [], 0
    while i < len(tokens):
        t = tokens[i]
        name = t[2:] if t.startswith("--") else None
        if name in allowed:
            if i + 1 >= len(tokens):
                raise OpError("usage", "op.usage.missing_value", f"--{name} needs a value")
            if allowed[name] == "list":
                opts.setdefault(name, []).append(tokens[i + 1])
            else:
                opts[name] = tokens[i + 1]
            i += 2
        else:
            rest.append(t)
            i += 1
    return opts, rest


def plan_steps(attempts: Path):
    steps = []
    if attempts.is_file():
        for line in attempts.read_text(encoding="utf-8").splitlines():
            rec = json.loads(line) if line.strip() else {}
            if rec.get("kind") == "call":
                steps.append({"step": len(steps) + 1, "program": rec["program"], "config": rec["config"],
                              "argv": [rec["program"], "studio", *rec["args"]], "expected_exit": [rec["exit"]]})
    return steps


def op_plan(tokens):
    opts, pos = parse_options(tokens, dict(COMMON, **{"dev-bin": "value"}))
    if len(pos) != 1:
        raise OpError("usage", "op.usage.entry", "op plan takes one entry id (Exx)")
    if not opts.get("dev-bin"):
        raise OpError("usage", "op.usage.missing_bin", "--dev-bin DIR is required")
    s = Session(opts, create=True)
    bin_dir = Path(opts["dev-bin"]).resolve()
    entry = pos[0].upper()
    argv = fill("runner-dry-run", {"python": sys.executable, "root": str(s.root), "entry": entry, "bin": str(bin_dir),
                                   "scratch": str(s.scratch)})
    s.dir.mkdir(parents=True, exist_ok=True)
    rec, _ = run_child(s, "plan", "runner-dry-run", argv, bin_dir)
    steps = plan_steps(s.scratch / "plan" / "attempts.jsonl")
    ver_recs, build = version_records(s, "plan", bin_dir, sorted({st["program"] for st in steps}))
    run_argv = [s.anchor(a, bin_dir) for a in fill("runner", {"python": sys.executable, "root": str(s.root), "entry": entry,
                                                              "build": ["--dry-run", "--dev-bin", str(bin_dir)],
                                                              "scratch": str(s.scratch)})]
    plan = {"schema": PLAN_SCHEMA, "entry": entry, "runner_exit": rec["exit"], "runner_argv": run_argv, "steps": steps,
            "binaries": build}
    plan_sha = sha256(canonical(plan))
    (s.dir / "plan.json").write_bytes(canonical(plan))
    s.create({"entry": entry, "plan_sha256": plan_sha, "build": build}, [rec] + ver_recs,
             {"bin": str(bin_dir), "root": str(s.root), "entry": entry})
    if rec["exit"] != EXIT["ok"]:  # the dry run itself failed: the plan is recorded but names the failing step
        return verdict(s, "plan", "step_unexpected_exit", "runner", {"plan": plan, "plan_sha256": plan_sha})
    return {"outcome": "completed", "step": None, "plan": plan, "plan_sha256": plan_sha}


def op_run(tokens):
    opts, pos = parse_options(tokens, dict(COMMON, **{"bin-root": "value"}))
    if pos:
        raise OpError("usage", "op.usage.positional", f"unexpected word {pos[0]}")
    s = Session(opts)
    if not (s.dir / "plan.json").is_file():
        raise OpError("refused", "op.refused.no_plan", "run needs a plan: run op plan first")
    plan = json.loads((s.dir / "plan.json").read_text(encoding="utf-8"))
    bin_dir = Path(s.local["bin"])
    registered = bool(opts.get("bin-root"))
    build = ["--bin-root", str(Path(opts["bin-root"]).resolve())] if registered else ["--dry-run", "--dev-bin", str(bin_dir)]
    argv = fill("runner", {"python": sys.executable, "root": str(s.root), "entry": plan["entry"], "build": build,
                           "scratch": str(s.scratch)})
    rec, _ = run_child(s, "run", "runner", argv, bin_dir)
    s.append([rec])
    out_dir = (s.root / "docs/lab/engineering/rounds/round6/results" / f"E-{plan['entry'][1:]}") if registered \
        else s.scratch / "run"
    result = json_out((out_dir / "result.json").read_bytes()) if (out_dir / "result.json").is_file() else None
    extra = {"runner_exit": rec["exit"], "runner_outcome": (result or {}).get("outcome")}
    if rec["exit"] != EXIT["ok"]:
        return verdict(s, "run", "step_unexpected_exit", "runner", extra)
    calls = plan_steps(out_dir / "attempts.jsonl")
    steps = plan["steps"]
    for i in range(max(len(calls), len(steps))):
        if i >= len(calls) or i >= len(steps) or calls[i]["expected_exit"][0] not in steps[i]["expected_exit"]:
            return verdict(s, "run", "step_unexpected_exit", i + 1, extra)
    return verdict(s, "run", "completed", None, extra)


REQUIRED = {"header": ("seq", "schema", "session", "wrapper_version", "plan_sha256", "build"),
            "child": ("seq", "verb", "template", "argv", "cwd", "exit", "stdout_sha256", "stdout_bytes", "stderr_sha256",
                      "stderr_bytes"),
            "verdict": ("seq", "verb", "outcome", "step")}


def op_verify(tokens):
    opts, _ = parse_options(tokens, dict(COMMON))
    s = Session(opts)
    lines = s.transcript.read_text(encoding="utf-8").splitlines()
    for n, line in enumerate(lines, start=1):
        try:
            rec = json.loads(line)
        except ValueError:
            return {"outcome": "chain_broken", "step": n, "reason": "not JSON"}
        kind = rec.get("kind")
        bad = (rec.get("seq") != n or kind not in REQUIRED or (n == 1) != (kind == "header")
               or any(k not in rec for k in REQUIRED.get(kind, ()))
               or (kind == "child" and rec.get("template") not in TEMPLATES)
               or (kind == "verdict" and rec.get("outcome") not in OUTCOMES))
        if bad:
            return {"outcome": "chain_broken", "step": n, "reason": f"record {n} is out of order or malformed"}
    return {"outcome": "verified", "step": None, "records": len(lines)}


def op_replay(tokens):
    opts, _ = parse_options(tokens, dict(COMMON, bin="value", **{"cross-build": "flag"}))
    s = Session(opts)
    recs = s.records()
    header = recs[0]
    bin_dir = Path(opts.get("bin") or s.local["bin"]).resolve()
    ver_recs, build = version_records(s, "replay", bin_dir, sorted(header.get("build") or {}))
    s.append(ver_recs)
    same = all(build[p]["version_sha256"] == v.get("version_sha256") for p, v in (header.get("build") or {}).items())
    if not same and not opts.get("cross-build"):
        raise OpError("refused", "op.refused.other_build", "the binaries differ from the recorded build; use --cross-build")
    scratch = s.dir / "replay-scratch"
    shutil.rmtree(scratch, ignore_errors=True)
    shutil.copytree(s.scratch, scratch) if s.scratch.is_dir() else scratch.mkdir(parents=True)
    for r in recs:
        if r.get("kind") != "child" or r.get("verb") == "replay" or r["template"] == "version":
            continue
        argv = [s.expand(a, bin_dir, scratch) for a in r["argv"]]
        new, _ = run_child(s, "replay", r["template"], argv, bin_dir, scratch)
        s.append([new])
        compare_output = r["template"] in ("studio", "catalog") and same
        if new["exit"] != r["exit"] or (compare_output and new["stdout_sha256"] != r["stdout_sha256"]):
            return verdict(s, "replay", "replay_mismatch", r["seq"], {"cross_build": not same})
    return verdict(s, "replay", "replayed", None, {"cross_build": not same})


def op_report(tokens):
    opts, _ = parse_options(tokens, dict(COMMON))
    s = Session(opts)
    recs = s.records()
    result = s.scratch / "run" / "result.json"
    return {"session": s.name, "plan_sha256": recs[0].get("plan_sha256"), "build": recs[0].get("build"),
            "children": [{k: r[k] for k in ("seq", "verb", "template", "exit", "stdout_sha256")} for r in recs
                         if r.get("kind") == "child"],
            "verdicts": [{k: r[k] for k in ("seq", "verb", "outcome", "step")} for r in recs if r.get("kind") == "verdict"],
            "runner_result": {"sha256": sha256(result.read_bytes()), "outcome": (json_out(result.read_bytes()) or {})
                              .get("outcome")} if result.is_file() else None}


def op_status(tokens):
    opts, _ = parse_options(tokens, dict(COMMON))
    s = Session(opts)
    recs = s.records()
    verdicts = [r for r in recs if r.get("kind") == "verdict"]
    return {"session": s.name, "entry": recs[0].get("entry"), "records": len(recs),
            "children": sum(r.get("kind") == "child" for r in recs), "has_plan": (s.dir / "plan.json").is_file(),
            "last_outcome": verdicts[-1]["outcome"] if verdicts else None}


VERBS = {"plan": op_plan, "run": op_run, "studio": op_studio, "status": op_status, "verify": op_verify,
         "replay": op_replay, "report": op_report}


def emit(doc, stream=sys.stdout):
    stream.write(json.dumps(doc, sort_keys=True) + "\n")


def main(argv):
    if len(argv) < 2 or argv[0] != "op":
        emit({"schema": OUTPUT_SCHEMA, "verb": None, "ok": False,
              "error": {"code": "op.usage.verb", "message": "usage: studio.py op <verb> ..."}})
        return EXIT["usage"]
    verb = argv[1]
    try:
        if verb not in VERBS:
            raise OpError("usage", "op.usage.unknown_verb", f"unknown verb {verb}; verbs: {', '.join(VERBS)}")
        result = VERBS[verb](argv[2:])
    except OpError as e:
        print(f"error: {e.message}", file=sys.stderr)
        emit({"schema": OUTPUT_SCHEMA, "verb": verb, "ok": False, "error": {"code": e.code, "message": e.message}})
        return EXIT[e.key]
    except Exception as e:  # a bug in the wrapper itself
        print(f"internal error: {type(e).__name__}: {e}", file=sys.stderr)
        emit({"schema": OUTPUT_SCHEMA, "verb": verb, "ok": False, "error": {"code": "op.internal", "message": str(e)}})
        return EXIT["internal"]
    emit({"schema": OUTPUT_SCHEMA, "verb": verb, "ok": True, "result": result})
    return EXIT["ok"]


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
