"""Operator wrapper (MG-729, R6-182): `python -I scripts/experiments/studio.py op <verb> ...`.

A convenience entry point for recorded runs, not a capability gate: it starts the studio CLI and the experiment runner
from one table of argv templates and appends every child it starts to out/r6-operator/<session>/transcript.jsonl.
Verbs: plan, run, studio, status, verify, replay, report (table VERBS). One JSON document on stdout, diagnostics on
stderr, and only the R6-061 exit codes (table EXIT); a negative verdict is exit 0 with `result.outcome`. Offline: no
verb records consent, raises a budget, selects a provider or opens a network connection. Children run one at a time
(the plan allows at most 4), with an argv list (no shell), below-normal priority, the session scratch folder as
working directory and the build tree's Qt bin folder first on PATH; a failed step is never retried.
Documentation: docs/lab/engineering/rounds/round6/operator/op-cli.md. MG-737 (R6-184): transcript version 1 is a
hash chain (each record holds the previous record's sha256 and its own; chain-head.txt keeps the last), records the
provenance a replay needs (operator guide, skills, build identity, per step env digest, output files, studio revision
and content hash, runner result) and no model text; secret-like arguments are refused before anything runs or is
recorded; `op verify [--chain] [--schema]` checks it against operator/schema/transcript.schema.json. MG-740 adds
agent-free replay and MG-752 the typed client and the verbs for new experiments.
"""
import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the script directory off sys.path
import freeze  # noqa: E402,F401  (no Windows error dialogs for this process and its children)

WRAPPER_VERSION = "mg.r6.operator/0 (MG-729, transcript/1 MG-737, replay MG-740, dirty MG-888, clock MG-892)"
OUTPUT_SCHEMA = "mg.r6.operator/0"
TRANSCRIPT_SCHEMA = "mg.r6.operator.transcript/1"
TRANSCRIPT_SCHEMA_V0 = "mg.r6.operator.transcript/0"  # MG-729 transcripts: no chain
PLAN_SCHEMA = "mg.r6.operator.plan/0"
REPO = Path(__file__).resolve().parents[2]
OPERATOR = "docs/lab/engineering/rounds/round6/operator"
GUIDE = OPERATOR + "/operator-contract.md"  # the operator guide (MG-693)
SCHEMA_FILE = OPERATOR + "/schema/transcript.schema.json"
ZERO = "0" * 64  # prev_sha256 of the header
KINDS = ("header", "child", "rejected", "verdict")  # record kinds of transcript version 1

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
                       "--root", "{root}", "{clock}"],
    "runner": ["{python}", "-I", RUNNER, "{entry}", "{build}", "--out", "{scratch}/run", "--root", "{root}", "{clock}"],
}
OUTCOMES = ("completed", "step_unexpected_exit", "verified", "chain_broken", "schema_invalid", "replayed",
            "replay_mismatch")
SESSION_NAME = re.compile(r"^[A-Za-z0-9._-]{1,64}$")
HOST_OPTIONS = ("input", "project", "score", "clock", "seed", "base-revision")  # studio host options, not params
PROGRAMS = ("midigenesis_ws", "midigenesis_studio_core")
MAX_CHILDREN = 4  # the plan's cap; the wrapper runs one child at a time
CHILD_TIMEOUT = 900

# Secret-like arguments (MG-737, redaction rather than access control): refused before anything runs or is recorded.
SECRET_TEXT = (re.compile(r"sk-ant-"), re.compile(r"sk-[A-Za-z0-9_-]{20,}"), re.compile(r"(?i)\bbearer\s+\S"),
               re.compile(r"AKIA[A-Z0-9]{16}"))
SECRET_OPTION = re.compile(r"(?i)(^|-)(key|token|password|secret)$")  # api-key, access-key, secret-key end in key
SECRET_RUN = re.compile(r"[A-Za-z0-9+=_-]{40,}")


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
# The options of each verb (op studio passes everything else on to the studio command).
VERB_OPTIONS = {"plan": dict(COMMON, clock="value", **{"dev-bin": "value"}),
                "run": dict(COMMON, clock="value", **{"bin-root": "value"}),
                "verify": dict(COMMON, chain="flag", schema="flag"), "status": dict(COMMON), "report": dict(COMMON),
                "replay": dict(COMMON, bin="value", fresh="value", **{"cross-build": "flag"})}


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
        """Append records to the hash chain: prev_sha256 links each record to the one before, sha256 hashes the
        record's canonical form without itself; chain-head.txt keeps the last sha256."""
        old = self.records() if self.exists() else []
        seq, prev = len(old), (old[-1].get("sha256") or ZERO) if old else ZERO
        with self.transcript.open("ab") as f:
            for r in recs:
                seq += 1
                rec = {k: v for k, v in dict(r, seq=seq, prev_sha256=prev).items() if k != "sha256"}
                rec["sha256"] = prev = sha256(canonical(rec))
                f.write(canonical(rec) + b"\n")
        (self.dir / "chain-head.txt").write_text(prev, encoding="ascii")

    def create(self, header, pending, local):
        """Write session.json, then the header (seq 1) followed by the children already run for it."""
        self.dir.mkdir(parents=True, exist_ok=True)
        (self.dir / "session.json").write_text(json.dumps(local, indent=2, sort_keys=True), encoding="utf-8")
        self.local = local
        self.append([dict(header, kind="header", schema=TRANSCRIPT_SCHEMA, session=self.name,
                          wrapper_version=WRAPPER_VERSION, operator_guide_sha256=file_sha(REPO / GUIDE),
                          skills=skill_hashes())] + pending)


def file_sha(path: Path):
    return sha256(path.read_bytes()) if path.is_file() else None


def skill_hashes():
    """sha256 of the operator skill files in use (.claude/skills/r6-*/SKILL.md; none exist yet)."""
    return [{"path": p.relative_to(REPO).as_posix(), "sha256": file_sha(p)}
            for p in sorted((REPO / ".claude" / "skills").glob("r6-*/SKILL.md"))]


def preset_for(bin_dir: Path):
    """The configure preset whose binaryDir holds the binary folder, else None."""
    try:
        presets = json.loads((REPO / "CMakePresets.json").read_text(encoding="utf-8")).get("configurePresets", [])
    except (OSError, ValueError):
        return None
    for p in presets:
        d = p.get("binaryDir")
        if d:
            d = Path(d.replace("${sourceDir}", str(REPO))).resolve()
            if bin_dir == d or d in bin_dir.parents:
                return p.get("name")
    return None


def files_in(folder: Path):
    return {p.relative_to(folder).as_posix(): (p.stat().st_size, p.stat().st_mtime_ns)
            for p in folder.rglob("*") if p.is_file()} if folder.is_dir() else {}


# ------------------------------------------------------------------------------------------------ children
def qt_env(bin_dir: Path, settings=None):
    """Environment with the build tree's Qt bin folder first on PATH (preamble P5); unchanged when no cache names Qt.
    `settings` (a dict) receives what the wrapper set, for the record's environment digest."""
    env = dict(os.environ)
    for folder in (bin_dir, bin_dir.parent, bin_dir.parent.parent):
        cache = folder / "CMakeCache.txt"
        if cache.is_file():
            for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
                if line.startswith("Qt6_DIR:"):
                    qt_bin = Path(line.split("=", 1)[1].strip()).parents[2] / "bin"
                    env["PATH"] = str(qt_bin) + os.pathsep + env.get("PATH", "")
                    if settings is not None:
                        settings["PATH+"] = str(qt_bin)
                    return env
    return env


def fill(template_id, values):
    argv = []
    for part in TEMPLATES[template_id]:
        if part in ("{words}", "{options}", "{build}", "{clock}"):
            argv += values.get(part[1:-1], [])
            continue
        for key, val in dict(values, repo=str(REPO)).items():
            if isinstance(val, str):
                part = part.replace("{" + key + "}", val)
        argv.append(part)
    return argv


def run_child(session, verb, template_id, argv, bin_dir, scratch=None):
    """Start one child (argv list, no shell) and return (record, stdout bytes). Never retried. MG-740: the stdout bytes
    and output files are kept in <session>/blobs/<sha256>; a recorded child (not a replay) first notes the scratch files
    the operator placed since the last child (inputs.jsonl), so a replay can rebuild the scratch fresh."""
    cwd = Path(scratch or session.scratch)
    cwd.mkdir(parents=True, exist_ok=True)
    recording = scratch is None and verb != "replay"
    if recording:
        note_inputs(session, cwd)
    # The child gets exactly the argv a replay would rebuild from the record (anchored, forward slashes).
    recorded = [session.anchor(a, bin_dir) for a in argv]
    argv = [session.expand(a, bin_dir, scratch) for a in recorded]
    flags = 0
    if os.name == "nt":
        flags = subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS
    settings, before = {}, files_in(cwd)
    env = qt_env(Path(bin_dir), settings)
    try:
        proc = subprocess.run(argv, capture_output=True, cwd=str(cwd), env=env, timeout=CHILD_TIMEOUT,
                              creationflags=flags, shell=False)
        code, out, err = proc.returncode, proc.stdout, proc.stderr
    except FileNotFoundError as e:
        raise OpError("io", "op.io.no_binary", f"cannot start {Path(argv[0]).name}: {e.strerror}")
    except subprocess.TimeoutExpired as e:
        code, out, err = None, e.stdout or b"", e.stderr or b""
    after = files_in(cwd)
    files = [{"path": k, "sha256": file_sha(cwd / k), "bytes": after[k][0]} for k in sorted(after)
             if before.get(k) != after[k]]
    keep_blob(session, out)
    for f in files:
        keep_blob(session, (cwd / f["path"]).read_bytes())
    if recording:
        state = scratch_state(session)
        (session.dir / "scratch-state.json").write_text(json.dumps(
            {"children": state["children"] + 1, "files": scratch_hashes(cwd)}, sort_keys=True), encoding="utf-8")
    doc = json_out(out) or {}
    result_sha = None
    if template_id.startswith("runner") and "--out" in argv[:-1]:
        result_sha = file_sha(cwd / argv[argv.index("--out") + 1] / "result.json")
    rec = {"kind": "child", "verb": verb, "template": template_id, "argv": recorded,
           "cwd": session.anchor(str(cwd), bin_dir), "exit": code, "stdout_sha256": sha256(out), "stdout_bytes": len(out),
           "stderr_sha256": sha256(err), "stderr_bytes": len(err),
           "env_sha256": sha256(canonical({k: session.anchor(v, bin_dir) for k, v in settings.items()})),
           "files": files, "runner_result_sha256": result_sha,
           "envelope_revision": doc.get("revision") if isinstance(doc.get("revision"), str) else None,
           "envelope_content_hash": doc.get("content_hash") if isinstance(doc.get("content_hash"), str) else None}
    return rec, out


def keep_blob(session, data: bytes):
    """Content-addressed copy of a child's stdout or output file (local sidecar, not part of the chain)."""
    blob = session.dir / "blobs" / sha256(data)
    if not blob.is_file():
        blob.parent.mkdir(parents=True, exist_ok=True)
        blob.write_bytes(data)


def scratch_hashes(folder: Path):
    return {p.relative_to(folder).as_posix(): file_sha(p) for p in sorted(folder.rglob("*")) if p.is_file()}


def scratch_state(session):
    path = session.dir / "scratch-state.json"
    return json.loads(path.read_text(encoding="utf-8")) if path.is_file() else {"children": 0, "files": {}}


def note_inputs(session, cwd: Path):
    """Scratch files that are new or changed since the last recorded child were placed by the operator: keep their
    bytes and list them in inputs.jsonl with the number of recorded children that ran before them."""
    state = scratch_state(session)
    placed = [(k, v) for k, v in scratch_hashes(cwd).items() if state["files"].get(k) != v]
    if not placed:
        return
    with (session.dir / "inputs.jsonl").open("ab") as f:
        for path, digest in placed:
            keep_blob(session, (cwd / path).read_bytes())
            f.write(canonical({"after_children": state["children"], "path": path, "sha256": digest}) + b"\n")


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
        if name not in props and name.replace("-", "_") in props:  # --i-agree is the parameter i_agree
            name = name.replace("-", "_")
        if name not in props:
            if schema.get("additionalProperties") is False:
                raise OpError("validation", "op.validation.params", f"field {name}: not a parameter of studio {entry['id']}")
            continue
        issue = check_value(name, value, props[name])
        if issue:
            raise OpError("validation", "op.validation.params", f"field {name}: {issue}")
    for name in schema.get("required", []):
        if name not in params and name.replace("_", "-") not in params:
            raise OpError("validation", "op.validation.params", f"field {name}: required by studio {entry['id']}")


# ------------------------------------------------------------------------------------------------ verbs
def verdict(session, verb, outcome, step=None, extra=None):
    session.append([{"kind": "verdict", "verb": verb, "outcome": outcome, "step": step}])
    return dict(extra or {}, outcome=outcome, step=step)


def source_state(commit):
    """MG-888: the build's source commit as it reports it and its dirty state. A build configured on a tree with
    uncommitted changes stamps `<sha>-dirty` (kept as is, never normalised away): dirty true; a plain commit: false;
    `unknown` or missing (no git, not a checkout): commit and dirty state both null, never "clean"."""
    if not isinstance(commit, str) or commit in ("", "unknown"):
        return None, None
    return commit, commit.endswith("-dirty")


def version_records(session, verb, bin_dir, programs):
    recs, build = [], {}
    for p in programs:
        rec, out = run_child(session, verb, "version", fill("version", {"bin": str(bin_dir), "program": exe(p)}), bin_dir)
        recs.append(rec)
        doc = json_out(out.strip().splitlines()[-1] if out.strip() else b"") or {}
        commit, dirty = source_state(doc.get("sourceCommit"))
        build[p] = {"version_sha256": rec["stdout_sha256"], "source_commit": commit, "source_dirty": dirty,
                    "build_type": doc.get("buildType"), "compiler": doc.get("compiler"), "preset": preset_for(bin_dir),
                    "binary_sha256_info": file_sha(bin_dir / exe(p))}  # informational: MSVC binaries embed paths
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
    opts, rest = split_op_options(tokens, STUDIO_OPTIONS)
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
    entry, extra_words, rest = studio_request(catalog, rest, opts)
    expect = [int(x) for x in opts.get("expect", [])] or [EXIT["ok"]]
    argv = fill("studio", {"bin": str(bin_dir), "program": exe(program), "words": list(entry["words"]) + extra_words,
                           "options": [t for t in rest if t != "--json"]})
    rec, out = run_child(s, "studio", "studio", argv, bin_dir)
    s.append([rec])
    seq = len(s.records())
    outcome = "completed" if rec["exit"] in expect else "step_unexpected_exit"
    return verdict(s, "studio", outcome, None if outcome == "completed" else seq,
                   {"command": entry["id"], "child_exit": rec["exit"], "expected_exit": expect, "envelope": json_out(out)})


STUDIO_OPTIONS = dict(COMMON, bin="value", program="value", expect="list")


def studio_request(catalog, rest, opts):
    """The checks `op studio` makes before any process starts (catalog lookup, parameter schema, --expect); a replay
    re-runs them on a recorded rejected request. Returns (catalog entry, extra words, the options)."""
    rest = list(rest)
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
    return entry, extra_words, rest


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


# MG-892: the studio host's --clock format (whole or millisecond seconds, UTC).
CLOCK = re.compile(r"^(\d{4})-(\d{2})-(\d{2})T(\d{2}):(\d{2}):(\d{2})(\.\d{3})?Z$")


def clock_args(opts):
    """MG-892: `--clock T` for the runner, checked before any session change or child start; [] without the option
    (no clock is passed and nothing changes). Each verb uses only its own option."""
    t = opts.get("clock")
    if t is None:
        return []
    m = CLOCK.match(t)
    try:
        if not m:
            raise ValueError
        datetime.datetime(*(int(g) for g in m.groups()[:6]))
    except ValueError:
        raise OpError("validation", "op.validation.clock",
                      "field clock: a UTC time like 2026-01-01T00:00:00Z or 2026-01-01T00:00:00.000Z") from None
    return ["--clock", t]


def op_plan(tokens):
    opts, pos = parse_options(tokens, VERB_OPTIONS["plan"])
    clock = clock_args(opts)
    if len(pos) != 1:
        raise OpError("usage", "op.usage.entry", "op plan takes one entry id (Exx)")
    if not opts.get("dev-bin"):
        raise OpError("usage", "op.usage.missing_bin", "--dev-bin DIR is required")
    s = Session(opts, create=True)
    bin_dir = Path(opts["dev-bin"]).resolve()
    entry = pos[0].upper()
    argv = fill("runner-dry-run", {"python": sys.executable, "root": str(s.root), "entry": entry, "bin": str(bin_dir),
                                   "scratch": str(s.scratch), "clock": clock})
    s.dir.mkdir(parents=True, exist_ok=True)
    rec, _ = run_child(s, "plan", "runner-dry-run", argv, bin_dir)
    steps = plan_steps(s.scratch / "plan" / "attempts.jsonl")
    ver_recs, build = version_records(s, "plan", bin_dir, sorted({st["program"] for st in steps}))
    run_argv = [s.anchor(a, bin_dir) for a in fill("runner", {"python": sys.executable, "root": str(s.root), "entry": entry,
                                                              "build": ["--dry-run", "--dev-bin", str(bin_dir)],
                                                              "scratch": str(s.scratch), "clock": clock})]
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
    opts, pos = parse_options(tokens, VERB_OPTIONS["run"])
    clock = clock_args(opts)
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
                           "scratch": str(s.scratch), "clock": clock})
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
    opts, _ = parse_options(tokens, VERB_OPTIONS["verify"])
    s = Session(opts)
    lines = s.transcript.read_bytes().decode("utf-8", errors="replace").split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    if not lines:
        return broken(None, "op.chain.empty")
    try:
        first = json.loads(lines[0])
    except ValueError:
        return broken(1, "op.chain.not_json")
    # Chained (version 1) when the first record carries chain fields: a deleted header is then a broken chain.
    if not isinstance(first, dict) or (first.get("schema") != TRANSCRIPT_SCHEMA and "sha256" not in first):
        if opts.get("chain") or opts.get("schema"):
            return broken(1, "op.chain.unchained")
        return verify_v0(lines)
    schema = json.loads((REPO / SCHEMA_FILE).read_text(encoding="utf-8"))
    prev = ZERO
    for n, line in enumerate(lines, start=1):
        try:
            rec = json.loads(line)
        except ValueError:
            return broken(n, "op.chain.not_json")
        if (not isinstance(rec, dict) or rec.get("seq") != n or (n == 1) != (rec.get("kind") == "header")
                or rec.get("kind") not in KINDS):
            return broken(n, "op.chain.malformed")
        if canonical(rec) != line.encode("utf-8"):
            return broken(n, "op.chain.not_canonical")
        if sha256(canonical({k: v for k, v in rec.items() if k != "sha256"})) != rec.get("sha256"):
            return broken(n, "op.chain.record_hash")
        if rec.get("prev_sha256") != prev:
            return broken(n, "op.chain.prev_link")
        problem = schema_problem(rec, schema)
        if problem:
            return {"outcome": "schema_invalid", "step": n, "reason": "op.schema." + problem[0], "field": problem[1]}
        prev = rec["sha256"]
    head = s.dir / "chain-head.txt"
    if not head.is_file() or head.read_text(encoding="ascii", errors="replace").strip() != prev:
        return broken(len(lines), "op.chain.head")
    return {"outcome": "verified", "step": None, "records": len(lines), "head": prev}


def broken(step, reason):
    return {"outcome": "chain_broken", "step": step, "reason": reason}


def verify_v0(lines):
    """The MG-729 structure check of an unchained (version 0) transcript."""
    for n, line in enumerate(lines, start=1):
        try:
            rec = json.loads(line)
        except ValueError:
            return broken(n, "op.chain.not_json")
        kind = rec.get("kind")
        bad = (rec.get("seq") != n or kind not in REQUIRED or (n == 1) != (kind == "header")
               or any(k not in rec for k in REQUIRED.get(kind, ()))
               or (kind == "child" and rec.get("template") not in TEMPLATES)
               or (kind == "verdict" and rec.get("outcome") not in OUTCOMES))
        if bad:
            return broken(n, "op.chain.malformed")
    return {"outcome": "verified", "step": None, "records": len(lines)}


# A JSON Schema 2020-12 subset (type, const, enum, pattern, minimum, required, properties, additionalProperties, items,
# local $ref); a record is checked against $defs[<kind>]. Returns (keyword, field) for the first problem, else None.
def schema_problem(rec, root):
    sch = root.get("$defs", {}).get(rec.get("kind"))
    return ("kind", "kind") if sch is None else value_problem(rec, sch, root, "")


TYPES = {"string": lambda v: isinstance(v, str), "integer": lambda v: isinstance(v, int) and not isinstance(v, bool),
         "null": lambda v: v is None, "array": lambda v: isinstance(v, list), "object": lambda v: isinstance(v, dict),
         "boolean": lambda v: isinstance(v, bool)}


def value_problem(v, sch, root, path):
    if "$ref" in sch:
        sch = root["$defs"][sch["$ref"].rsplit("/", 1)[-1]]
    types = sch.get("type")
    if types and not any(TYPES[t](v) for t in ([types] if isinstance(types, str) else types)):
        return "type", path
    if "const" in sch and v != sch["const"]:
        return "const", path
    if "enum" in sch and v not in sch["enum"]:
        return "enum", path
    if isinstance(v, str) and "pattern" in sch and not re.search(sch["pattern"], v):
        return "pattern", path
    if TYPES["integer"](v) and v < sch.get("minimum", v):
        return "minimum", path
    if isinstance(v, dict):
        props = sch.get("properties", {})
        for name in sch.get("required", []):
            if name not in v:
                return "required", (path + "." + name).lstrip(".")
        for name, item in v.items():
            field = (path + "." + name).lstrip(".")
            if name not in props:
                if sch.get("additionalProperties") is False:
                    return "additionalProperties", field
                if isinstance(sch.get("additionalProperties"), dict):
                    p = value_problem(item, sch["additionalProperties"], root, field)
                    if p:
                        return p
                continue
            p = value_problem(item, props[name], root, field)
            if p:
                return p
    if isinstance(v, list) and "items" in sch:
        for k, item in enumerate(v):
            p = value_problem(item, sch["items"], root, f"{path}[{k}]")
            if p:
                return p
    return None


# ------------------------------------------------------------------------------------------------ replay (MG-740)
REPLAY_SCHEMA = "mg.r6.operator.replay/1"
VOLATILE_FILE = "scripts/experiments/studio_volatile.json"  # frozen mg.r6.volatile/1; the evidence bundle reuses it
COMPARED = ("exit", "stdout_sha256", "envelope_revision", "envelope_content_hash", "files", "runner_result_sha256")
BUILD_FIELDS = ("source_commit", "preset", "compiler", "build_type")  # never binary_sha256_info (MSVC embeds paths)
REPLAY_PROVIDER = re.compile(r"^(offline|mock:.+|replay:.+)$")  # the only arms a replay runs


def op_replay(tokens):
    """Agent-free replay: verify the chain, check the build, rebuild the scratch fresh from the recorded inputs,
    re-execute every recorded child once through its template and compare it field by field (report
    mg.r6.operator.replay/1 in <fresh>/replay-report.json). A mismatch is a verdict, not an error."""
    opts, _ = parse_options(tokens, VERB_OPTIONS["replay"])
    s = Session(opts)
    if not opts.get("root") and s.local.get("root"):
        s.root = Path(s.local["root"]).resolve()
    check = op_verify(["--session", s.name, "--sessions", str(s.sessions), "--root", str(s.root), "--chain"])
    if check["outcome"] != "verified":
        raise OpError("refused", "op.replay.unverified", f"the transcript does not verify ({check['outcome']} at record "
                      f"{check.get('step')}: {check.get('reason') or check.get('field')}); nothing was run")
    if opts.get("fresh"):
        fresh = Path(opts["fresh"]).resolve()
        if fresh.exists() and (not fresh.is_dir() or any(fresh.iterdir())):
            raise OpError("refused", "op.replay.fresh_not_empty", "--fresh must name a new or empty folder")
    else:
        fresh = s.dir / "replay-scratch"
        shutil.rmtree(fresh, ignore_errors=True)
    recs = s.records()
    bin_dir = Path(opts.get("bin") or s.local["bin"]).resolve()
    recorded_build = recs[0].get("build") or {}
    ver_recs, build = version_records(s, "replay", bin_dir, sorted(recorded_build))
    differs = {p: [f for f in BUILD_FIELDS if build[p].get(f) != v.get(f)] for p, v in recorded_build.items()}
    differs = {p: f for p, f in differs.items() if f}
    if differs and not opts.get("cross-build"):
        raise OpError("refused", "op.replay.build_mismatch", "the replaying build differs from the recorded one in "
                      + "; ".join(f"{p}: {', '.join(f)}" for p, f in sorted(differs.items()))
                      + "; nothing was run (--cross-build replays without identity evidence)")
    fresh.mkdir(parents=True, exist_ok=True)
    vol = json.loads((REPO / VOLATILE_FILE).read_text(encoding="utf-8"))
    norm = Normalizer(vol, [(str(path), token) for token, path in s.anchors(bin_dir)] + [(str(fresh), "{scratch}")])
    pending, inputs = replay_inputs(s, recs), []
    steps, new_recs, ordinal = [], [], 0
    for r in recs:
        if r.get("kind") != "child" or r.get("verb") == "replay":
            continue
        ordinal += 1
        while pending and pending[0]["after_children"] < ordinal:  # placed by the operator before this child
            inputs.append(place_input(s, pending.pop(0), fresh))
        if r.get("template") != "version":
            steps.append(replay_step(s, r, bin_dir, fresh, norm, new_recs))
    inputs += [place_input(s, x, fresh) for x in pending]
    rejections = replay_rejections(s, recs)
    first = next((st["seq"] for st in steps if st["verdict"] != "identical"), None)
    if first is None:
        first = next((x["seq"] for x in rejections if x["verdict"] == "mismatch"), None)
    outcome = "replayed" if first is None else "replay_mismatch"
    report = {"schema": REPLAY_SCHEMA, "session": s.name, "chain_head": check["head"],
              "build": {"recorded": recorded_build, "replaying": build, "differs": differs, "cross_build": bool(differs)},
              "volatile_version": vol["version"], "fresh": s.anchor(str(fresh), bin_dir), "inputs": inputs,
              "steps": steps, "rejections": rejections, "outcome": outcome, "first_mismatch": first,
              "counts": {"steps": len(steps), "identical": sum(st["verdict"] == "identical" for st in steps),
                         "rejections": len(rejections),
                         "withheld": sum(x["verdict"] == "withheld" for x in rejections)},
              "identity_evidence": outcome == "replayed" and not differs}
    (fresh / "replay-report.json").write_bytes(json.dumps(report, indent=2, sort_keys=True).encode("utf-8") + b"\n")
    s.append(ver_recs + new_recs)
    return verdict(s, "replay", outcome, first, report)


class Normalizer:
    """JSON bytes without the volatile keys and with absolute paths replaced by their anchors (content comparison)."""

    def __init__(self, vol, anchors):
        self.keys = set(vol["json_keys"])
        self.presence_only = set(vol["presence_only_files"])
        pairs = []
        for path, token in anchors:
            p = path.replace("\\", "/").rstrip("/")
            pairs += [(re.compile(re.escape(p), re.I), token), (re.compile(re.escape(p.replace("/", "\\")), re.I), token)]
        self.pairs = sorted(pairs, key=lambda x: -len(x[0].pattern))

    def walk(self, v):
        if isinstance(v, dict):
            return {k: self.walk(x) for k, x in v.items() if k not in self.keys}
        if isinstance(v, list):
            return [self.walk(x) for x in v]
        if isinstance(v, str):
            for pattern, token in self.pairs:
                v = pattern.sub(lambda _: token, v)
            return v.replace("\\", "/") if "{" in v else v
        return v

    def __call__(self, data):
        try:
            return canonical(self.walk(json.loads(data.decode("utf-8"))))
        except (ValueError, UnicodeDecodeError, AttributeError):
            return None


def blob(s, digest, fallback=None):
    """The kept bytes of a recorded sha256 (blobs/, else a fallback file whose sha256 still matches)."""
    path = s.dir / "blobs" / str(digest)
    if path.is_file():
        return path.read_bytes()
    if fallback is not None and file_sha(fallback) == digest:
        return fallback.read_bytes()
    return None


def same_content(s, a, b, norm, fallback=None):
    x, y = blob(s, a, fallback), blob(s, b)
    return x is not None and y is not None and norm(x) is not None and norm(x) == norm(y)


def replay_inputs(s, recs):
    """The operator-placed scratch files in recording order (inputs.jsonl); a session recorded before MG-740 has no
    list, so every scratch file that no recorded child wrote is an input placed before the first child."""
    path = s.dir / "inputs.jsonl"
    if path.is_file():
        return [json.loads(x) for x in path.read_text(encoding="utf-8").splitlines() if x.strip()]
    produced = {f["path"] for r in recs if r.get("kind") == "child" for f in r.get("files") or []}
    return [{"after_children": 0, "path": k, "sha256": v} for k, v in scratch_hashes(s.scratch).items()
            if k not in produced] if s.scratch.is_dir() else []


def place_input(s, item, fresh):
    data = blob(s, item["sha256"], s.scratch / item["path"])
    if data is None:
        raise OpError("io", "op.io.input", f"recorded input {item['path']} is no longer available")
    target = fresh / item["path"]
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
    return {"path": item["path"], "sha256": item["sha256"]}


def template_ok(template_id, argv):
    """The argv starts with its template's fixed part (the replay never runs anything else)."""
    t = TEMPLATES.get(template_id)
    if t is None or not argv:
        return False
    for part, a in zip(t, argv):
        if part in ("{words}", "{options}", "{build}", "{entry}"):
            return True
        if part == "{bin}/{program}":
            if not re.fullmatch(r"\{bin\}/[A-Za-z0-9_.-]+", a):
                return False
        elif part != a:
            return False
    return len(argv) >= len(t)


def provider_of(argv):
    for i, a in enumerate(argv):
        if a == "--provider" and i + 1 < len(argv):
            return argv[i + 1]
        if a.startswith("--provider="):
            return a.split("=", 1)[1]
    return None


def replay_step(s, r, bin_dir, fresh, norm, new_recs):
    argv = r.get("argv") or []
    words = None
    if r.get("template") == "studio":
        words = []
        for a in argv[2:]:
            if a.startswith("--"):
                break
            words.append(a)
    step = {"seq": r["seq"], "template": r.get("template"), "command": words, "verdict": "identical", "field": None,
            "code": None, "recorded": None, "replayed": None, "volatile_only": [], "script_replay": None}
    if not template_ok(r.get("template"), argv):
        return dict(step, verdict="refused", field="template", code="op.replay.template")
    provider = provider_of(argv)
    if provider is not None and not REPLAY_PROVIDER.match(provider):
        return dict(step, verdict="refused", field="provider", code="op.replay.provider_refused", recorded=provider)
    new, _ = run_child(s, "replay", r["template"], [s.expand(a, bin_dir, fresh) for a in argv], bin_dir, fresh)
    new_recs.append(new)
    for field in COMPARED:
        a, b = r.get(field), new.get(field)
        if field == "files":
            problem = files_problem(s, a or [], b or [], norm, step)
            if problem:
                return dict(step, verdict="mismatch", field="files", recorded=problem[0], replayed=problem[1])
            continue
        if a == b:
            continue
        if field in ("stdout_sha256", "runner_result_sha256") and same_content(s, a, b, norm):
            step["volatile_only"].append(field)
            continue
        return dict(step, verdict="mismatch", field=field, recorded=a, replayed=b)
    if words == ["run"] and "--transcript" in argv:
        script_check(s, r, bin_dir, fresh, new_recs, step)
    return step


def files_problem(s, recorded, replayed, norm, step):
    """(recorded, replayed) of the first differing output file (missing, extra or other content), else None."""
    a = {f["path"]: f["sha256"] for f in recorded}
    b = {f["path"]: f["sha256"] for f in replayed}
    for path in sorted(set(a) | set(b)):
        if path not in b:
            return {"path": path, "sha256": a[path]}, {"path": path, "missing": True}
        if path not in a:
            return {"path": path, "extra": True}, {"path": path, "sha256": b[path]}
        if a[path] != b[path]:
            if path.rsplit("/", 1)[-1] in norm.presence_only:
                if "files" not in step["volatile_only"]:
                    step["volatile_only"].append("files")
                continue
            if not same_content(s, a[path], b[path], norm, s.scratch / path):
                return {"path": path, "sha256": a[path]}, {"path": path, "sha256": b[path]}
            if "files" not in step["volatile_only"]:
                step["volatile_only"].append("files")
    return None


def script_check(s, r, bin_dir, fresh, new_recs, step):
    """FR-007: a `studio run --transcript T` step is also checked line by line with `studio replay` on the recorded T
    (its kept bytes, copied to <session>/replay-check/<seq>.jsonl) and the step's host options in the fresh scratch."""
    argv = r["argv"]
    t = argv[argv.index("--transcript") + 1]
    rel = t[len("{scratch}/"):] if t.startswith("{scratch}/") else None
    if rel is None and not t.startswith("{") and not Path(t).is_absolute():
        rel = Path(t).as_posix()  # relative to the scratch (the child's working folder)
    digest = next((f["sha256"] for f in r.get("files") or [] if f["path"] == rel), None)
    data = blob(s, digest, s.scratch / rel) if digest and rel else None
    if data is None:
        step.update(verdict="mismatch", field="script_replay", recorded=t, replayed={"missing": True})
        return
    copy = s.dir / "replay-check" / f"{r['seq']}.jsonl"
    copy.parent.mkdir(parents=True, exist_ok=True)
    copy.write_bytes(data)
    host = []
    for i, a in enumerate(argv[:-1]):
        if a in ("--input", "--project", "--seed", "--clock"):  # studio replay needs the recorded pins
            host += [a, s.expand(argv[i + 1], bin_dir, fresh)]
    check = [s.expand(argv[0], bin_dir), "studio", "replay", "--transcript", str(copy)] + host + ["--json"]
    new, out = run_child(s, "replay", "studio", check, bin_dir, fresh)
    new_recs.append(new)
    outcome = ((json_out(out) or {}).get("result") or {}).get("outcome")
    step["script_replay"] = {"exit": new["exit"], "outcome": outcome}
    if step["verdict"] == "identical" and (new["exit"] != EXIT["ok"] or outcome != "identical"):
        step.update(verdict="mismatch", field="script_replay", recorded="identical", replayed=outcome)


def replay_rejections(s, recs):
    """FR-008: each rejected request is re-validated in-process (never starting a child) and compared on its code."""
    side = {}
    if (s.dir / "rejected.jsonl").is_file():
        for line in (s.dir / "rejected.jsonl").read_text(encoding="utf-8").splitlines():
            if line.strip():
                e = json.loads(line)
                side[e["record_sha256"]] = e
    catalog_file = s.dir / "catalog.json"
    catalog = json.loads(catalog_file.read_text(encoding="utf-8")) if catalog_file.is_file() else None
    rows = []
    for r in recs:
        if r.get("kind") != "rejected":
            continue
        row = {"seq": r["seq"], "code": r["code"], "replayed_code": None, "verdict": "withheld", "reason": None}
        e = side.get(r["sha256"])
        if r["code"] == "op.validation.secret_like":
            row["reason"] = "secret_like"  # no argument values were kept
        elif e is None:
            row["reason"] = "no_argv"  # recorded before MG-740
        elif not re.match(r"^op\.(usage|validation)\.", r["code"]):
            row["reason"] = "session_state"  # refused on the session's state, not on the request itself
        else:
            row["replayed_code"] = revalidate(s, e, catalog)
            row["verdict"] = "identical" if row["replayed_code"] == r["code"] else "mismatch"
        rows.append(row)
    return rows


def revalidate(s, e, catalog):
    """The code the request gets today from the checks made before any process starts (None: it would be accepted)."""
    tokens, verb = [s.expand(a) for a in e.get("argv") or []], e.get("verb")
    try:
        if secret_like(tokens) is not None:
            return "op.validation.secret_like"
        if verb not in VERBS:
            raise OpError("usage", "op.usage.unknown_verb", "")
        if verb == "studio":
            opts, rest = split_op_options(tokens, STUDIO_OPTIONS)
            if catalog is None:
                return "op.io.catalog"
            studio_request(catalog, rest, opts)
            return None
        _, pos = parse_options(tokens, VERB_OPTIONS[verb])
        if verb == "plan" and len(pos) != 1:
            raise OpError("usage", "op.usage.entry", "")
        if verb == "plan" and "--dev-bin" not in tokens:
            raise OpError("usage", "op.usage.missing_bin", "")
        if verb == "run" and pos:
            raise OpError("usage", "op.usage.positional", "")
    except OpError as x:
        return x.code
    return None


def op_report(tokens):
    opts, _ = parse_options(tokens, VERB_OPTIONS["report"])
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
    opts, _ = parse_options(tokens, VERB_OPTIONS["status"])
    s = Session(opts)
    recs = s.records()
    verdicts = [r for r in recs if r.get("kind") == "verdict"]
    return {"session": s.name, "entry": recs[0].get("entry"), "records": len(recs),
            "children": sum(r.get("kind") == "child" for r in recs), "has_plan": (s.dir / "plan.json").is_file(),
            "last_outcome": verdicts[-1]["outcome"] if verdicts else None}


VERBS = {"plan": op_plan, "run": op_run, "studio": op_studio, "status": op_status, "verify": op_verify,
         "replay": op_replay, "report": op_report}


def secret_like(argv):
    """Position (in the `op ...` arguments) of the first secret-like argument, else None (research R3 patterns)."""
    for i, t in enumerate(argv):
        if any(p.search(t) for p in SECRET_TEXT):
            return i
        if i > 0 and argv[i - 1].startswith("--") and SECRET_OPTION.search(argv[i - 1][2:]):
            return i
        for run in SECRET_RUN.findall(t):
            if re.fullmatch(r"[0-9a-f]{40}|[0-9a-f]{64}", run):
                continue
            if re.search(r"[A-Z]", run) and re.search(r"[a-z]", run) and re.search(r"[0-9]", run):
                return i
    return None


def record_rejection(tokens, verb, code, position):
    """A refused request on an existing session gets a `rejected` record (verb, code, position; nothing else). MG-740:
    the anchored arguments of a request that is not secret-like go to the local sidecar rejected.jsonl (not chained)."""
    opts = {}
    for i, t in enumerate(tokens[:-1]):
        if t[2:] in COMMON and t.startswith("--"):
            opts[t[2:]] = tokens[i + 1]
    if not SESSION_NAME.match(opts.get("session") or ""):
        return
    try:
        s = Session(opts, need=False)
        if s.exists():
            s.append([{"kind": "rejected", "verb": verb if verb in VERBS else None, "code": code, "arg_index": position}])
            if code != "op.validation.secret_like":  # MG-740: the anchored request, so a replay can re-validate it
                head = (s.dir / "chain-head.txt").read_text(encoding="ascii").strip()
                with (s.dir / "rejected.jsonl").open("ab") as f:
                    f.write(canonical({"record_sha256": head, "verb": verb,
                                       "argv": [s.anchor(a) for a in tokens]}) + b"\n")
    except (OpError, OSError, ValueError):
        pass


def emit(doc, stream=sys.stdout):
    stream.write(json.dumps(doc, sort_keys=True) + "\n")


def main(argv):
    if len(argv) >= 2 and argv[0] == "replay":  # alias: studio.py replay <session>/transcript.jsonl [options]
        transcript = Path(argv[1]).resolve()
        argv = ["op", "replay", "--session", transcript.parent.name, "--sessions", str(transcript.parent.parent)] + argv[2:]
    if len(argv) < 2 or argv[0] != "op":
        emit({"schema": OUTPUT_SCHEMA, "verb": None, "ok": False,
              "error": {"code": "op.usage.verb", "message": "usage: studio.py op <verb> ..."}})
        return EXIT["usage"]
    verb = argv[1]
    try:
        position = secret_like(argv)
        if position is not None:
            raise OpError("validation", "op.validation.secret_like",
                          f"argument {position} looks like a credential; nothing was started and its value was not recorded")
        if verb not in VERBS:
            raise OpError("usage", "op.usage.unknown_verb", f"unknown verb {verb}; verbs: {', '.join(VERBS)}")
        result = VERBS[verb](argv[2:])
    except OpError as e:
        record_rejection(argv[2:], verb, e.code, position if e.code == "op.validation.secret_like" else None)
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
