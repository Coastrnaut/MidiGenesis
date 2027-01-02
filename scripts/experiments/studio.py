"""Operator wrapper (MG-729, R6-182; slimmed by MG-963): `python -I scripts/experiments/studio.py op <verb> ...`.

Every operator verb (plan, run, studio, status, verify, replay, report, new-experiment, freeze; table VERBS) runs in
`mg_evidence op <verb>` (MG-956..959): the same argv, stdout, stderr and exit code, nothing parsed here; without
mg_evidence the wrapper prints op.io.evidence_missing and exits 3. The alias `studio.py replay <session>/transcript.jsonl`
forwards as `op replay`. What stays in Python is the typed client that experiment scripts import (Client, StudioError,
the generated `api` block; `studio.py client-api write|check --bin DIR`) and the session, child and request helpers it
records its calls with (the transcript format of MG-737, written byte-identically by mg_evidence op).
Documentation: docs/lab/engineering/rounds/round6/operator/op-cli.md and
docs/lab/engineering/rounds/round6/operator/studio-client.md.
"""
import hashlib
import json
import keyword
import os
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the script directory off sys.path
import freeze  # noqa: E402,F401  (no Windows error dialogs for this process and its children)

WRAPPER_VERSION = "mg.r6.operator/0 (MG-729, transcript/1 MG-737, replay MG-740, dirty MG-888, clock MG-892)"
OUTPUT_SCHEMA = "mg.r6.operator/0"
TRANSCRIPT_SCHEMA = "mg.r6.operator.transcript/1"
REPO = Path(__file__).resolve().parents[2]
OPERATOR = "docs/lab/engineering/rounds/round6/operator"
GUIDE = OPERATOR + "/operator-contract.md"  # the operator guide (MG-693)
ZERO = "0" * 64  # prev_sha256 of the header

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
SESSION_NAME = re.compile(r"^[A-Za-z0-9._-]{1,64}$")
HOST_OPTIONS = ("input", "project", "score", "clock", "seed", "base-revision", "dry-run")  # host options, not params
PROGRAMS = ("midigenesis_ws", "midigenesis_studio_core")
CHILD_TIMEOUT = 900

# Secret-like arguments (MG-737, redaction rather than access control): refused before anything runs or is recorded.
SECRET_TEXT = (re.compile(r"sk-ant-"), re.compile(r"sk-[A-Za-z0-9_-]{20,}"), re.compile(r"(?i)\bbearer\s+\S"),
               re.compile(r"AKIA[A-Z0-9]{16}"))
SECRET_BYTES = tuple(re.compile(p.pattern.encode("ascii")) for p in SECRET_TEXT)  # the same shapes in a program's output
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
    """sha256 of the operator skill files in use (.claude/skills/r6-*/SKILL.md; MG-752, MG-810)."""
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
        # Same priority as the caller: a below-normal child starves beside normal-priority builds (gate 1220m, 2026-12-20).
        flags = subprocess.CREATE_NO_WINDOW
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
    """Content-addressed copy of a child's stdout or output file (local sidecar, not part of the chain). Bytes that hold a
    key-shaped value are not kept (MG-5348; keepBlob in tools/evidence/op_child.cpp decides alike)."""
    if any(p.search(data) for p in SECRET_BYTES):
        return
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
    if t == "boolean" and not (isinstance(value, bool) or value in ("true", "false")):  # False from a --params object too
        return "expects true or false"
    if t == "integer" and not re.fullmatch(r"-?[0-9]+", str(value)):
        return "expects an integer"
    if t in ("object", "array") and value is True:
        return f"expects {'an object' if t == 'object' else 'a list'}"
    if t == "string":
        if value is True:
            return "expects a value"
        if not isinstance(value, str):  # a value from a --params JSON object
            return "expects a string"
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


# ------------------------------------------------------------------------------------------------ the client's studio step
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


def studio_session(opts):
    """(session, binary folder, program, catalog) for `op studio` and the client: a new session records the catalog and
    version children in its header; a planned session fetches the catalog on its first studio call."""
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
    return s, bin_dir, program, json.loads((s.dir / "catalog.json").read_text(encoding="utf-8"))


def studio_child(s, bin_dir, program, entry, extra_words, rest):
    argv = fill("studio", {"bin": str(bin_dir), "program": exe(program), "words": list(entry["words"]) + extra_words,
                           "options": [t for t in rest if t != "--json"]})
    return run_child(s, "studio", "studio", argv, bin_dir)


STUDIO_OPTIONS = dict(COMMON, bin="value", program="value", expect="list")


def studio_request(catalog, rest, opts):
    """The checks `op studio` makes before any process starts (catalog lookup, parameter schema, --expect); a replay
    re-runs them on a recorded rejected request. Returns (catalog entry, extra words, the options)."""
    rest = list(rest)
    words = []
    while rest and not rest[0].startswith("--"):
        words.append(rest.pop(0))
    entry, extra_words = find_command(catalog, words)
    declared = (entry.get("params_schema") or {}).get("properties", {})
    params, i = {}, 0
    while i < len(rest):
        t = rest[i]
        if not t.startswith("--"):
            raise OpError("usage", "op.usage.positional", f"unexpected word {t} after the options")
        name = t[2:]
        value = rest[i + 1] if i + 1 < len(rest) and not rest[i + 1].startswith("--") else True
        if name == "params":  # the host's generic --params JSON object: its keys are checked as the named params
            try:
                given = json.loads(value) if isinstance(value, str) else None
            except ValueError:
                given = None
            if not isinstance(given, dict):
                raise OpError("validation", "op.validation.params", "field params: expects a JSON object")
            params.update(given)
        elif name in declared or (name not in HOST_OPTIONS and name != "json"):  # preview outcomes declares its own --input
            params[name] = value
        i += 1 if value is True else 2
    place_words(entry, extra_words, params)
    validate(entry, params)
    if not all(re.fullmatch(r"[0-9]+", x) for x in opts.get("expect", [])):
        raise OpError("usage", "op.usage.expect", "--expect takes an exit code")
    return entry, extra_words, rest


def place_words(entry, words, params):
    """Positional words after the command: each fills the first unset required string property (`do branch.list`),
    else goes to `args` when the schema has it (`provider show mock`), else to the property whose enum holds the word
    (`bench run smoke`); a word that fits nowhere goes to `args`, which a closed schema then refuses."""
    schema = entry.get("params_schema") or {}
    props, required, rest = schema.get("properties", {}), schema.get("required", []), []
    unset = lambda n: n not in params and n.replace("_", "-") not in params  # noqa: E731 (--key-from is key_from)
    for w in words:
        name = next((n for n in required if n in props and unset(n) and props[n].get("type") == "string"), None)
        if name is None and "args" not in props:
            name = next((n for n in sorted(props) if unset(n) and w in (props[n].get("enum") or [])), None)
        if name is None:
            rest.append(w)
        else:
            params[name] = w
    if rest:
        params.setdefault("args", rest)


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


# ------------------------------------------------------------------------------------------------ secret-like arguments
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


# ------------------------------------------------------------------------------------------------ client (MG-752)
# Research scripts: `sys.path.insert(0, <repo>/scripts/experiments)`, then `from studio import Client, StudioError, api`.
# A call is validated against the live catalog before any process starts, runs through the wrapper's `studio` template
# and is recorded once in the session transcript (a `studio` child record with a `client` object); it is never retried.
CLIENT_PROVIDER = re.compile(r"^(offline|mock|mock:.+|replay:.+)$")  # the catalog's own offline provider forms


class StudioError(Exception):
    """A refused or failed client call: exit (the studio exit code), code (diagnostic code), field (when named)."""

    def __init__(self, exit, code, message, field=None, envelope=None):
        super().__init__(message)
        self.exit, self.code, self.field, self.envelope = exit, code, field, envelope


@dataclass(frozen=True)
class Result:
    """One accepted call: the mg.studio.cli/1 envelope and its revision and content hash."""
    command_id: str
    exit: int
    envelope: dict
    revision: object
    content_hash: object


class Client:
    """Typed studio calls recorded in the operator session `session` (out/r6-operator/<session>/ under `root`)."""

    def __init__(self, session, bin=None, sessions=None, root=None, program=None):
        opts = dict(session=session, bin=bin, sessions=sessions, root=root, program=program)
        self.opts = {k: str(v) for k, v in opts.items() if v is not None}

    def call(self, command_id, *words, expect=(0,), **params):
        s, bin_dir, program, catalog = studio_session(self.opts)
        entry = next((c for c in catalog.get("commands", []) if c.get("id") == command_id), None)
        tokens = client_tokens(entry["words"] if entry else command_id.split(), words, params)
        try:
            # First, as `op` does: the words of every other refusal are written to rejected.jsonl (MG-5348).
            if secret_like(tokens) is not None:
                raise OpError("validation", "op.validation.secret_like", "an argument looks like a credential")
            if entry is None:
                raise OpError("usage", "op.usage.unknown_request", f"unknown studio command {command_id}")
            provider = params.get("provider")
            if provider is not None and not CLIENT_PROVIDER.match(str(provider)):
                raise OpError("refused", "op.validation.provider",
                              "field provider: only offline, mock, mock:<script> or replay:<transcript>")
            entry, extra_words, rest = studio_request(catalog, tokens, {})
        except OpError as e:
            client_rejection(s, e, tokens)
            field = re.match(r"field ([A-Za-z0-9_-]+):", e.message)
            code = (catalog.get("invalid_params") or {}).get("exit", EXIT["usage"]) if e.key in ("usage", "validation") \
                and e.code != "op.validation.secret_like" else EXIT[e.key]
            raise StudioError(code, e.code, e.message, field.group(1) if field else None) from None
        with (s.dir / "children.log").open("ab") as f:  # every program start the client makes (unrecorded-call count)
            f.write(canonical({"command_id": command_id}) + b"\n")
        rec, out = studio_child(s, bin_dir, program, entry, extra_words, rest)
        doc = json_out(out)
        rec["client"] = {"command_id": command_id,
                         "args_sha256": sha256(canonical({"command": command_id, "words": [str(w) for w in words],
                                                          "params": {k: plain(v) for k, v in params.items()}})),
                         "envelope_sha256": sha256(canonical(doc)) if doc is not None else None,
                         "revision_content_hash": rec["envelope_content_hash"]}
        s.append([rec])
        ok = rec["exit"] in expect
        verdict(s, "studio", "completed" if ok else "step_unexpected_exit", None if ok else len(s.records()))
        if not ok:
            err = (doc or {}).get("error") or {}
            raise StudioError(rec["exit"], err.get("code"), err.get("message") or f"exit {rec['exit']}", None, doc)
        return Result(command_id, rec["exit"], doc, rec["envelope_revision"], rec["envelope_content_hash"])


def plain(v):
    return v if isinstance(v, (str, int, float, bool, type(None), list, dict)) else str(v)


def client_tokens(command_words, words, params):
    """The studio argv after the program: command words, positional words, then `--name value` (True: a bare flag;
    False and None: left out; a list: the option once per item; an object: its canonical JSON text)."""
    tokens = list(command_words) + [str(w) for w in words]
    for name, value in params.items():
        option = "--" + name.rstrip("_").replace("_", "-")
        if value is None or value is False:
            continue
        if value is True:
            tokens.append(option)
        elif isinstance(value, (list, tuple)):
            for item in value:
                tokens += [option, str(item)]
        elif isinstance(value, dict):
            tokens += [option, canonical(value).decode("utf-8")]
        else:
            tokens += [option, str(value)]
    return tokens


def client_rejection(s, e, tokens):
    """A refused client call: one `rejected` record; the anchored request goes to rejected.jsonl so a replay
    re-validates it (not for credential-like or provider refusals, which a replay reports as withheld)."""
    s.append([{"kind": "rejected", "verb": "studio", "code": e.code, "arg_index": None}])
    if e.code not in ("op.validation.secret_like", "op.validation.provider"):
        head = (s.dir / "chain-head.txt").read_text(encoding="ascii").strip()
        with (s.dir / "rejected.jsonl").open("ab") as f:
            f.write(canonical({"record_sha256": head, "verb": "studio", "argv": [s.anchor(a) for a in tokens]}) + b"\n")


def given(names):
    """The arguments a generated wrapper received (None left out; `from_` is the parameter `from`), host options kept."""
    out = {k.rstrip("_") if keyword.iskeyword(k.rstrip("_")) else k: v for k, v in names.items()
           if k not in ("client", "words", "host") and v is not None}
    return dict(out, **names.get("host", {}))


API_BEGIN, API_END = "# BEGIN generated studio api", "# END generated studio api"

PY_TYPES = {"string": "str", "integer": "int", "number": "float", "boolean": "bool", "array": "list", "object": "dict"}


def api_block(catalog):
    """The wrapper block: one static function per catalogued command (sorted ids); `args` become positional words."""
    lines = [API_BEGIN + " (python -I scripts/experiments/studio.py client-api write --bin DIR; do not edit)",
             "class api:", '    """api.<command>(client, *words, <params>, **host options) -> Result; see Client.call."""']
    for c in sorted(catalog.get("commands", []), key=lambda c: c["id"]):
        props = (c.get("params_schema") or {}).get("properties", {})
        parts = ["client", "*words"]
        for name in sorted(props):
            if name == "args":
                continue
            t = props[name].get("type")
            t = PY_TYPES.get(t[0] if isinstance(t, list) else t, "object")
            parts.append(f"{name}_: {t} = None" if keyword.iskeyword(name) else f"{name}: {t} = None")
        parts.append("**host")
        fn = re.sub(r"[^a-z0-9]+", "_", c["id"].lower()).strip("_")
        lines += ["", "    @staticmethod"] + wrap_def(f"    def {fn}(", parts, ") -> Result:")
        lines.append(f"        return client.call({json.dumps(c['id'])}, *words, **given(locals()))")
    return "\n".join(lines + [API_END]) + "\n"


def wrap_def(head, parts, tail, width=120):
    lines, line = [], head
    for i, part in enumerate(parts):
        piece = part + (", " if i + 1 < len(parts) else tail)
        if len(line) + len(piece.rstrip()) > width and line.strip() != head.strip():
            lines.append(line.rstrip())
            line = " " * len(head) + piece
        else:
            line += piece
    return lines + [line]


def client_api(argv):
    """`client-api write|check --bin DIR [--program P]`: regenerate or compare the wrapper block from the live catalog."""
    opts, pos = parse_options(argv, {"bin": "value", "program": "value"})
    if pos not in (["write"], ["check"]) or not opts.get("bin"):
        raise OpError("usage", "op.usage.client_api", "usage: studio.py client-api write|check --bin DIR [--program P]")
    bin_dir = Path(opts["bin"]).resolve()
    program = program_for(bin_dir, opts.get("program"))
    proc = subprocess.run(fill("catalog", {"bin": str(bin_dir), "program": exe(program)}), capture_output=True,
                          env=qt_env(bin_dir), timeout=CHILD_TIMEOUT, shell=False)
    catalog = (json_out(proc.stdout) or {}).get("result")
    if not isinstance(catalog, dict):
        raise OpError("io", "op.io.catalog", "the studio catalog could not be read")
    path = Path(__file__).resolve()
    text = path.read_text(encoding="utf-8")
    start = text.find("\n" + API_BEGIN) + 1  # the markers start a line (the constants above do not)
    end = text.find("\n" + API_END, start) + 1
    if start <= 0 or end <= 0:
        raise OpError("io", "op.io.api_markers", "the generated block markers are missing from studio.py")
    end += len(API_END) + 1
    fresh = api_block(catalog)
    ids = sorted(c["id"] for c in catalog.get("commands", []))
    if pos == ["write"]:
        path.write_bytes((text[:start] + fresh + text[end:]).encode("utf-8"))
    equal = text[start:end] == fresh
    return {"action": pos[0], "commands": len(ids), "wrappers": fresh.count("    @staticmethod"),
            "equal": equal or pos == ["write"]}


# BEGIN generated studio api (python -I scripts/experiments/studio.py client-api write --bin DIR; do not edit)
class api:
    """api.<command>(client, *words, <params>, **host options) -> Result; see Client.call."""

    @staticmethod
    def adherence(client, *words, baseline: bool = None, branch: str = None, brief: str = None, findings: bool = None,
                  plan: str = None, segments: bool = None, **host) -> Result:
        return client.call("adherence", *words, **given(locals()))

    @staticmethod
    def album_add_track(client, *words, album_base: str = None, compile_seed: str = None, id: str = None,
                        mgl: str = None, reason: str = None, slot: str = None, song: str = None, title: str = None,
                        **host) -> Result:
        return client.call("album add-track", *words, **given(locals()))

    @staticmethod
    def album_arc(client, *words, album: str = None, deciding_pair: bool = None, order_profile: str = None,
                  rank: bool = None, suggest_order: bool = None, **host) -> Result:
        return client.call("album arc", *words, **given(locals()))

    @staticmethod
    def album_bible(client, *words, approval: str = None, max_tokens: int = None, model: str = None, prompt: str = None,
                    provider: str = None, session: str = None, **host) -> Result:
        return client.call("album bible", *words, **given(locals()))

    @staticmethod
    def album_bible_check(client, *words, album: str = None, **host) -> Result:
        return client.call("album bible-check", *words, **given(locals()))

    @staticmethod
    def album_boundaries(client, *words, album: str = None, around: str = None, out: str = None, select: str = None,
                         track: str = None, **host) -> Result:
        return client.call("album boundaries", *words, **given(locals()))

    @staticmethod
    def album_check(client, *words, album_revision: str = None, **host) -> Result:
        return client.call("album check", *words, **given(locals()))

    @staticmethod
    def album_create(client, *words, file: str = None, keys: str = None, reason: str = None, title: str = None,
                     track_titles: str = None, tracks: str = None, **host) -> Result:
        return client.call("album create", *words, **given(locals()))

    @staticmethod
    def album_cue_sheet(client, *words, album: str = None, gap: str = None, gaps: str = None, out: str = None,
                        overwrite: bool = None, **host) -> Result:
        return client.call("album cue-sheet", *words, **given(locals()))

    @staticmethod
    def album_duplicates(client, *words, album: str = None, controls: bool = None, **host) -> Result:
        return client.call("album duplicates", *words, **given(locals()))

    @staticmethod
    def album_export(client, *words, album_revision: str = None, out: str = None, overwrite: bool = None,
                     replace_changed: str = None, **host) -> Result:
        return client.call("album export", *words, **given(locals()))

    @staticmethod
    def album_export_lanes(client, *words, album_revision: str = None, assign: str = None, exclude_muted: bool = None,
                           keep_sounds: bool = None, out: str = None, **host) -> Result:
        return client.call("album export-lanes", *words, **given(locals()))

    @staticmethod
    def album_findings(client, *words, album: str = None, **host) -> Result:
        return client.call("album findings", *words, **given(locals()))

    @staticmethod
    def album_lanes(client, *words, album_base: str = None, clear: bool = None, reason: str = None, set: str = None,
                    **host) -> Result:
        return client.call("album lanes", *words, **given(locals()))

    @staticmethod
    def album_links(client, *words, album: str = None, **host) -> Result:
        return client.call("album links", *words, **given(locals()))

    @staticmethod
    def album_motif_map(client, *words, album: str = None, order_links: bool = None, **host) -> Result:
        return client.call("album motif-map", *words, **given(locals()))

    @staticmethod
    def album_opinion(client, *words, approval: str = None, max_tokens: int = None, model: str = None,
                      prompt: str = None, provider: str = None, session: str = None, **host) -> Result:
        return client.call("album opinion", *words, **given(locals()))

    @staticmethod
    def album_order(client, *words, album_base: str = None, apply: bool = None, reason: str = None, **host) -> Result:
        return client.call("album order", *words, **given(locals()))

    @staticmethod
    def album_record(client, *words, **host) -> Result:
        return client.call("album record", *words, **given(locals()))

    @staticmethod
    def album_relations(client, *words, album_revision: str = None, plan: str = None, **host) -> Result:
        return client.call("album relations", *words, **given(locals()))

    @staticmethod
    def album_reprise(client, *words, base: str = None, from_: str = None, mark: bool = None, note: str = None,
                      to: str = None, unmark: str = None, **host) -> Result:
        return client.call("album reprise", *words, **given(locals()))

    @staticmethod
    def album_seam_window(client, *words, album: str = None, onset_window: str = None, track: str = None,
                          **host) -> Result:
        return client.call("album seam-window", *words, **given(locals()))

    @staticmethod
    def album_sequence(client, *words, album: str = None, continuity: bool = None, order_profile: str = None,
                       profile_file: str = None, **host) -> Result:
        return client.call("album sequence", *words, **given(locals()))

    @staticmethod
    def album_stage(client, *words, album: str = None, check: str = None, out: str = None, overwrite: bool = None,
                    **host) -> Result:
        return client.call("album stage", *words, **given(locals()))

    @staticmethod
    def album_timbre(client, *words, album: str = None, **host) -> Result:
        return client.call("album timbre", *words, **given(locals()))

    @staticmethod
    def album_transition(client, *words, album: str = None, from_: str = None, gap: str = None, head: str = None,
                         out: str = None, overwrite: bool = None, tail: str = None, wav: bool = None, **host) -> Result:
        return client.call("album transition", *words, **given(locals()))

    @staticmethod
    def analyze(client, *words, all: bool = None, branch: str = None, composite: bool = None, engine_mode: str = None,
                groove: str = None, humanize: str = None, mgl: str = None, revision: str = None, seeds: str = None,
                trace: str = None, weights: str = None, **host) -> Result:
        return client.call("analyze", *words, **given(locals()))

    @staticmethod
    def analyze_form_review(client, *words, branch: str = None, open_end: str = None, **host) -> Result:
        return client.call("analyze form-review", *words, **given(locals()))

    @staticmethod
    def analyze_form_score(client, *words, branch: str = None, target: str = None, **host) -> Result:
        return client.call("analyze form-score", *words, **given(locals()))

    @staticmethod
    def analyze_leaps(client, *words, branch: str = None, **host) -> Result:
        return client.call("analyze leaps", *words, **given(locals()))

    @staticmethod
    def analyze_seeds(client, *words, branch: str = None, compare: str = None, n: str = None, spec: str = None,
                      **host) -> Result:
        return client.call("analyze seeds", *words, **given(locals()))

    @staticmethod
    def analyze_seeds_compare(client, *words, against: str = None, branch: str = None, n: str = None, spec: str = None,
                              **host) -> Result:
        return client.call("analyze seeds-compare", *words, **given(locals()))

    @staticmethod
    def audibility_check(client, *words, cells: str = None, keys: str = None, overwrite: bool = None,
                         parent: str = None, receipts: str = None, setup: str = None, **host) -> Result:
        return client.call("audibility check", *words, **given(locals()))

    @staticmethod
    def audibility_plan(client, *words, kit: str = None, mix: str = None, permit: str = None, root: str = None,
                        template: str = None, **host) -> Result:
        return client.call("audibility plan", *words, **given(locals()))

    @staticmethod
    def audibility_probe_cells(client, *words, cells: str = None, overwrite: bool = None, **host) -> Result:
        return client.call("audibility probe-cells", *words, **given(locals()))

    @staticmethod
    def audibility_receipt(client, *words, legacy: str = None, receipts: str = None, rendered: float = None,
                           root: str = None, rows: str = None, rule: str = None, script: str = None, **host) -> Result:
        return client.call("audibility receipt", *words, **given(locals()))

    @staticmethod
    def audit_compare(client, *words, **host) -> Result:
        return client.call("audit compare", *words, **given(locals()))

    @staticmethod
    def audit_export(client, *words, audit: str = None, out: str = None, overwrite: bool = None, prices: list = None,
                     reservations: list = None, **host) -> Result:
        return client.call("audit export", *words, **given(locals()))

    @staticmethod
    def auto_album(client, *words, album_brief: str = None, album_patience: int = None, arm: str = None,
                   budget: str = None, guard: str = None, guard_pad_bass: bool = None, key_recheck: str = None,
                   passes: int = None, provider: str = None, scripts: str = None, stop: str = None, **host) -> Result:
        return client.call("auto album", *words, **given(locals()))

    @staticmethod
    def auto_album_status(client, *words, album_run: int = None, **host) -> Result:
        return client.call("auto album-status", *words, **given(locals()))

    @staticmethod
    def auto_curve(client, *words, run: int = None, **host) -> Result:
        return client.call("auto curve", *words, **given(locals()))

    @staticmethod
    def auto_faults(client, *words, run: int = None, **host) -> Result:
        return client.call("auto faults", *words, **given(locals()))

    @staticmethod
    def auto_log(client, *words, album_run: int = None, census_runs: str = None, run: int = None, trace: bool = None,
                 trace_budget: int = None, **host) -> Result:
        return client.call("auto log", *words, **given(locals()))

    @staticmethod
    def auto_revise(client, *words, arm: str = None, brief: str = None, constraint: str = None, key_recheck: str = None,
                    plan: str = None, rounds: int = None, seed_base: int = None, **host) -> Result:
        return client.call("auto revise", *words, **given(locals()))

    @staticmethod
    def auto_run(client, *words, arm: str = None, brief: str = None, budget: str = None, continue_run: int = None,
                 guard_pad_bass: bool = None, key_recheck: str = None, mock_script: str = None, n: int = None,
                 novelty_guard: str = None, plan: str = None, provider: str = None, stop: str = None, **host) -> Result:
        return client.call("auto run", *words, **given(locals()))

    @staticmethod
    def auto_status(client, *words, run: int = None, **host) -> Result:
        return client.call("auto status", *words, **given(locals()))

    @staticmethod
    def auto_stop(client, *words, run: int = None, **host) -> Result:
        return client.call("auto stop", *words, **given(locals()))

    @staticmethod
    def bench_run(client, *words, active_track_edit: bool = None, grid: str = None, iterations: int = None,
                  large_only: bool = None, merge: list = None, out: str = None, overwrite: bool = None,
                  part: str = None, warmup: int = None, **host) -> Result:
        return client.call("bench run", *words, **given(locals()))

    @staticmethod
    def branch_create(client, *words, branch: str = None, from_: str = None, kind: str = None, name: str = None,
                      **host) -> Result:
        return client.call("branch create", *words, **given(locals()))

    @staticmethod
    def branch_diff(client, *words, branch: str = None, from_: str = None, notes: bool = None, request_bars: str = None,
                    request_tracks: str = None, to: str = None, **host) -> Result:
        return client.call("branch diff", *words, **given(locals()))

    @staticmethod
    def branch_list(client, *words, branch: str = None, **host) -> Result:
        return client.call("branch list", *words, **given(locals()))

    @staticmethod
    def branch_merge(client, *words, accept_semantic: bool = None, answers: str = None, bars: str = None,
                     branch: str = None, from_: str = None, track: str = None, **host) -> Result:
        return client.call("branch merge", *words, **given(locals()))

    @staticmethod
    def branch_promote(client, *words, branch: str = None, candidate: str = None, hash: str = None,
                       promote: bool = None, **host) -> Result:
        return client.call("branch promote", *words, **given(locals()))

    @staticmethod
    def branch_switch(client, *words, branch: str = None, **host) -> Result:
        return client.call("branch switch", *words, **given(locals()))

    @staticmethod
    def budget_breaker_reset(client, *words, session: str = None, **host) -> Result:
        return client.call("budget breaker-reset", *words, **given(locals()))

    @staticmethod
    def budget_check(client, *words, calls: int = None, max_tokens: int = None, model: str = None, prompt: str = None,
                     provider: str = None, retained_tokens: int = None, session: str = None, **host) -> Result:
        return client.call("budget check", *words, **given(locals()))

    @staticmethod
    def budget_overruns(client, *words, session: str = None, **host) -> Result:
        return client.call("budget overruns", *words, **given(locals()))

    @staticmethod
    def budget_set(client, *words, breaker_threshold: int = None, max_call_cost_micros: int = None,
                   max_cost_usd: float = None, max_input_tokens: int = None, max_output_tokens: int = None,
                   max_requests: int = None, session: str = None, **host) -> Result:
        return client.call("budget set", *words, **given(locals()))

    @staticmethod
    def budget_show(client, *words, session: str = None, **host) -> Result:
        return client.call("budget show", *words, **given(locals()))

    @staticmethod
    def budget_uncertainty(client, *words, session: str = None, **host) -> Result:
        return client.call("budget uncertainty", *words, **given(locals()))

    @staticmethod
    def budget_verify(client, *words, session: str = None, **host) -> Result:
        return client.call("budget verify", *words, **given(locals()))

    @staticmethod
    def chart_analyze(client, *words, dialect: str = None, industrial_reference: str = None, lead_lane: str = None,
                      lead_title: str = None, loop_bars: int = None, original: str = None, profile: str = None,
                      references: str = None, weights: str = None, **host) -> Result:
        return client.call("chart analyze", *words, **given(locals()))

    @staticmethod
    def chart_calibrate(client, *words, base: str = None, dialect: str = None, exclude: str = None, format: str = None,
                        out_dir: str = None, overwrite: bool = None, split_seed: int = None, **host) -> Result:
        return client.call("chart calibrate", *words, **given(locals()))

    @staticmethod
    def chart_check(client, *words, dialect: str = None, lanes: str = None, layout: str = None, **host) -> Result:
        return client.call("chart check", *words, **given(locals()))

    @staticmethod
    def chart_check_corpus(client, *words, out: str = None, overwrite: bool = None, **host) -> Result:
        return client.call("chart check-corpus", *words, **given(locals()))

    @staticmethod
    def chart_corpus(client, *words, out: str = None, overwrite: bool = None, **host) -> Result:
        return client.call("chart corpus", *words, **given(locals()))

    @staticmethod
    def chart_format(client, *words, **host) -> Result:
        return client.call("chart format", *words, **given(locals()))

    @staticmethod
    def chart_from_score(client, *words, branch: str = None, revision: str = None, **host) -> Result:
        return client.call("chart from-score", *words, **given(locals()))

    @staticmethod
    def chart_headroom(client, *words, dialect: str = None, lead_lane: str = None, original: str = None,
                       parent: str = None, verdict: list = None, weights: str = None, witness: list = None,
                       **host) -> Result:
        return client.call("chart headroom", *words, **given(locals()))

    @staticmethod
    def chart_manifest(client, *words, out: str = None, overwrite: bool = None, status: str = None, **host) -> Result:
        return client.call("chart manifest", *words, **given(locals()))

    @staticmethod
    def chart_parity(client, *words, out: str = None, overwrite: bool = None, **host) -> Result:
        return client.call("chart parity", *words, **given(locals()))

    @staticmethod
    def chart_patch(client, *words, branch: str = None, patch: str = None, **host) -> Result:
        return client.call("chart patch", *words, **given(locals()))

    @staticmethod
    def chart_repair(client, *words, block: list = None, branch: str = None, close_uncertain: str = None,
                     max_reply_bytes: int = None, max_request_bytes: int = None, replies: str = None,
                     revise: str = None, **host) -> Result:
        return client.call("chart repair", *words, **given(locals()))

    @staticmethod
    def consent_record(client, *words, i_agree: bool = None, scope: str = None, **host) -> Result:
        return client.call("consent record", *words, **given(locals()))

    @staticmethod
    def consent_rights(client, *words, answer: str = None, clear: bool = None, **host) -> Result:
        return client.call("consent rights", *words, **given(locals()))

    @staticmethod
    def consent_show(client, *words, **host) -> Result:
        return client.call("consent show", *words, **given(locals()))

    @staticmethod
    def consent_withdraw(client, *words, **host) -> Result:
        return client.call("consent withdraw", *words, **given(locals()))

    @staticmethod
    def corpus_attributes(client, *words, holdout_prompts: str = None, preregistration: str = None, root: str = None,
                          sources: str = None, tuning_prompts: str = None, write: bool = None, **host) -> Result:
        return client.call("corpus attributes", *words, **given(locals()))

    @staticmethod
    def corpus_census(client, *words, check: str = None, out: str = None, overwrite: bool = None, root: str = None,
                      sources: str = None, **host) -> Result:
        return client.call("corpus census", *words, **given(locals()))

    @staticmethod
    def corpus_holdout_verify(client, *words, evidence_build: str = None, root: str = None, **host) -> Result:
        return client.call("corpus holdout-verify", *words, **given(locals()))

    @staticmethod
    def corpus_read(client, *words, kind: str = None, root: str = None, source: str = None, sources: str = None,
                    **host) -> Result:
        return client.call("corpus read", *words, **given(locals()))

    @staticmethod
    def corpus_taxonomy(client, *words, check: bool = None, json_out: str = None, md: str = None,
                        overwrite: bool = None, p1: str = None, registry: str = None, root: str = None,
                        sources: str = None, **host) -> Result:
        return client.call("corpus taxonomy", *words, **given(locals()))

    @staticmethod
    def critique_check(client, *words, branch: str = None, critique: str = None, facts: str = None,
                       facts_song: str = None, sources: bool = None, tool_results: str = None, **host) -> Result:
        return client.call("critique check", *words, **given(locals()))

    @staticmethod
    def critique_consistency(client, *words, branch: str = None, seeds: str = None, **host) -> Result:
        return client.call("critique consistency", *words, **given(locals()))

    @staticmethod
    def critique_counterfactual(client, *words, arms: str = None, branch: str = None, classes: str = None,
                                mapping: str = None, sizes: str = None, song_id: str = None, **host) -> Result:
        return client.call("critique counterfactual", *words, **given(locals()))

    @staticmethod
    def critique_facts(client, *words, song: str = None, target_seconds: float = None, **host) -> Result:
        return client.call("critique facts", *words, **given(locals()))

    @staticmethod
    def critique_list(client, *words, critic: str = None, **host) -> Result:
        return client.call("critique list", *words, **given(locals()))

    @staticmethod
    def critique_rates(client, *words, facts: str = None, labelled: str = None, **host) -> Result:
        return client.call("critique rates", *words, **given(locals()))

    @staticmethod
    def critique_run(client, *words, branch: str = None, critic: str = None, endpoint: str = None, model: str = None,
                     provider: str = None, revision: str = None, role: str = None, send_rights_confirmed: bool = None,
                     timeout_s: int = None, **host) -> Result:
        return client.call("critique run", *words, **given(locals()))

    @staticmethod
    def critique_s5a(client, *words, endpoint: str = None, max_output_tokens: int = None, model: str = None,
                     out: str = None, overwrite: bool = None, provider: str = None, song: str = None,
                     target_seconds: float = None, timeout_s: int = None, **host) -> Result:
        return client.call("critique s5a", *words, **given(locals()))

    @staticmethod
    def critique_show(client, *words, **host) -> Result:
        return client.call("critique show", *words, **given(locals()))

    @staticmethod
    def do(client, *words, branch: str = None, command: str = None, params: dict = None, **host) -> Result:
        return client.call("do", *words, **given(locals()))

    @staticmethod
    def edit_apply(client, *words, branch: str = None, ops: str = None, **host) -> Result:
        return client.call("edit apply", *words, **given(locals()))

    @staticmethod
    def edit_hook(client, *words, branch: str = None, clear: bool = None, end_bar: str = None, start_bar: str = None,
                  track: str = None, **host) -> Result:
        return client.call("edit hook", *words, **given(locals()))

    @staticmethod
    def edit_tuning(client, *words, branch: str = None, tuning: str = None, **host) -> Result:
        return client.call("edit tuning", *words, **given(locals()))

    @staticmethod
    def export(client, *words, ai_provenance: bool = None, articulations: str = None, branch: str = None,
               chord_symbols: bool = None, clips: str = None, exclude_muted: bool = None, export_report: bool = None,
               features: str = None, format: str = None, licence: str = None, no_program_changes: bool = None,
               originality_screen: bool = None, out: str = None, overwrite: bool = None, phrase: str = None,
               record_reference_set: bool = None, references: str = None, revision: str = None, song_marks: bool = None,
               tracks: str = None, **host) -> Result:
        return client.call("export", *words, **given(locals()))

    @staticmethod
    def export_verify(client, *words, file: str = None, **host) -> Result:
        return client.call("export verify", *words, **given(locals()))

    @staticmethod
    def handoff_show(client, *words, session: str = None, **host) -> Result:
        return client.call("handoff show", *words, **given(locals()))

    @staticmethod
    def harmony(client, *words, branch: str = None, **host) -> Result:
        return client.call("harmony", *words, **given(locals()))

    @staticmethod
    def history_list(client, *words, branch: str = None, limit: str = None, **host) -> Result:
        return client.call("history list", *words, **given(locals()))

    @staticmethod
    def history_search(client, *words, author: str = None, before: str = None, branch: str = None, decision: str = None,
                       instrument: str = None, limit: str = None, model: str = None, provider: str = None,
                       role: str = None, section: str = None, since: str = None, until: str = None, **host) -> Result:
        return client.call("history search", *words, **given(locals()))

    @staticmethod
    def info(client, *words, branch: str = None, **host) -> Result:
        return client.call("info", *words, **given(locals()))

    @staticmethod
    def keys_add(client, *words, cap_usd: float = None, key_from: str = None, ledger: str = None,
                 owner_override: bool = None, **host) -> Result:
        return client.call("keys add", *words, **given(locals()))

    @staticmethod
    def keys_caps(client, *words, cap_usd: float = None, clear_exhausted: bool = None, combined_usd: float = None,
                  ledger: str = None, owner_override: bool = None, **host) -> Result:
        return client.call("keys caps", *words, **given(locals()))

    @staticmethod
    def keys_import(client, *words, cap_usd: float = None, file: str = None, label_prefix: str = None,
                    ledger: str = None, owner_override: bool = None, **host) -> Result:
        return client.call("keys import", *words, **given(locals()))

    @staticmethod
    def keys_list(client, *words, ledger: str = None, **host) -> Result:
        return client.call("keys list", *words, **given(locals()))

    @staticmethod
    def keys_remove(client, *words, confirm_delete: bool = None, ledger: str = None, **host) -> Result:
        return client.call("keys remove", *words, **given(locals()))

    @staticmethod
    def keys_terms(client, *words, ledger: str = None, source: str = None, version: str = None, **host) -> Result:
        return client.call("keys terms", *words, **given(locals()))

    @staticmethod
    def lab_arm(client, *words, arm: str = None, branch: str = None, budget: str = None, genre_hint: str = None,
                key_report: bool = None, out: str = None, overwrite: bool = None, prompt: str = None,
                prompt_id: str = None, prompts: str = None, replay: str = None, tempo_hint: str = None,
                **host) -> Result:
        return client.call("lab arm", *words, **given(locals()))

    @staticmethod
    def lab_attributes(client, *words, branch: str = None, brief: str = None, mode: str = None, plan: str = None,
                       prompt_id: str = None, **host) -> Result:
        return client.call("lab attributes", *words, **given(locals()))

    @staticmethod
    def lab_check_set(client, *words, frozen: str = None, manifest: str = None, recorded: str = None,
                      regenerate_from: str = None, **host) -> Result:
        return client.call("lab check-set", *words, **given(locals()))

    @staticmethod
    def lab_control(client, *words, branch: str = None, kind: str = None, like: str = None, out: str = None,
                    overwrite: bool = None, **host) -> Result:
        return client.call("lab control", *words, **given(locals()))

    @staticmethod
    def lab_critic_ablation(client, *words, branch: str = None, budget: str = None, compile_seed: str = None,
                            seeds: str = None, song: str = None, **host) -> Result:
        return client.call("lab critic-ablation", *words, **given(locals()))

    @staticmethod
    def lab_critique_loop(client, *words, branch: str = None, budget: str = None, compile_seed: str = None,
                          mode: str = None, rounds: str = None, song: str = None, **host) -> Result:
        return client.call("lab critique-loop", *words, **given(locals()))

    @staticmethod
    def lab_detect(client, *words, branch: str = None, compile_seed: str = None, detector: str = None,
                   labels: str = None, motif_bar: str = None, motif_bars: str = None, motif_track: str = None,
                   song: str = None, **host) -> Result:
        return client.call("lab detect", *words, **given(locals()))

    @staticmethod
    def lab_lock_cases(client, *words, branch: str = None, mode: str = None, **host) -> Result:
        return client.call("lab lock-cases", *words, **given(locals()))

    @staticmethod
    def lab_perturb(client, *words, branch: str = None, input: str = None, kind: str = None, out: str = None,
                    overwrite: bool = None, plan: str = None, strength: str = None, **host) -> Result:
        return client.call("lab perturb", *words, **given(locals()))

    @staticmethod
    def lab_plant(client, *words, branch: str = None, compile_seed: str = None, labels_out: str = None,
                  level: str = None, out: str = None, overwrite: bool = None, song: str = None, song_id: str = None,
                  transform: str = None, **host) -> Result:
        return client.call("lab plant", *words, **given(locals()))

    @staticmethod
    def lab_propose_fuzz(client, *words, count: str = None, **host) -> Result:
        return client.call("lab propose-fuzz", *words, **given(locals()))

    @staticmethod
    def lab_qd(client, *words, branch: str = None, compile_seed: str = None, evaluations: str = None,
               method: str = None, reference_policy: str = None, references: str = None, song: str = None,
               **host) -> Result:
        return client.call("lab qd", *words, **given(locals()))

    @staticmethod
    def lab_rank(client, *words, branch: str = None, compile_seed: str = None, compile_seeds: list = None,
                 objectives: str = None, plan: str = None, pool: str = None, previous_profile: str = None,
                 previous_weights: str = None, ranker: str = None, resolve: str = None, seeds: str = None,
                 weight_profile: str = None, **host) -> Result:
        return client.call("lab rank", *words, **given(locals()))

    @staticmethod
    def lab_retry(client, *words, automatic: str = None, branch: str = None, max: str = None, script: str = None,
                  **host) -> Result:
        return client.call("lab retry", *words, **given(locals()))

    @staticmethod
    def lab_seam_table(client, *words, branch: str = None, mode: str = None, seeds: str = None, **host) -> Result:
        return client.call("lab seam-table", *words, **given(locals()))

    @staticmethod
    def lab_sweep(client, *words, control: str = None, out: str = None, presets: str = None, seeds: int = None,
                  settings: int = None, **host) -> Result:
        return client.call("lab sweep", *words, **given(locals()))

    @staticmethod
    def listen_packet(client, *words, bin_manifest: str = None, branch: str = None, build_branch: str = None,
                      build_commit: str = None, config: str = None, key_dir: str = None, packet: str = None,
                      renderer: str = None, **host) -> Result:
        return client.call("listen packet", *words, **given(locals()))

    @staticmethod
    def listen_unblind(client, *words, branch: str = None, key_dir: str = None, locked_sha256: str = None,
                       of_record: bool = None, overwrite: bool = None, packet_id: str = None, save_as: str = None,
                       sheet: str = None, **host) -> Result:
        return client.call("listen unblind", *words, **given(locals()))

    @staticmethod
    def lock_add(client, *words, branch: str = None, chord: str = None, end_bar: str = None, kind: str = None,
                 lock: str = None, notes: str = None, reason: str = None, scope: str = None, section: str = None,
                 start_bar: str = None, track: str = None, tracks: str = None, **host) -> Result:
        return client.call("lock add", *words, **given(locals()))

    @staticmethod
    def lock_list(client, *words, branch: str = None, revision: str = None, **host) -> Result:
        return client.call("lock list", *words, **given(locals()))

    @staticmethod
    def lock_remove(client, *words, branch: str = None, chord: str = None, end_bar: str = None, kind: str = None,
                    lock: str = None, notes: str = None, reason: str = None, scope: str = None, section: str = None,
                    start_bar: str = None, track: str = None, tracks: str = None, **host) -> Result:
        return client.call("lock remove", *words, **given(locals()))

    @staticmethod
    def lyric_fit(client, *words, branch: str = None, lyrics: str = None, track: str = None, **host) -> Result:
        return client.call("lyric fit", *words, **given(locals()))

    @staticmethod
    def melody_expectancy(client, *words, branch: str = None, track: str = None, **host) -> Result:
        return client.call("melody expectancy", *words, **given(locals()))

    @staticmethod
    def melody_motifs(client, *words, branch: str = None, start: str = None, start_notes: str = None, track: str = None,
                      **host) -> Result:
        return client.call("melody motifs", *words, **given(locals()))

    @staticmethod
    def melody_recurrence(client, *words, branch: str = None, recall: bool = None, **host) -> Result:
        return client.call("melody recurrence", *words, **given(locals()))

    @staticmethod
    def metrics(client, *words, branch: str = None, composite: bool = None, mgl: str = None, revision: str = None,
                seeds: str = None, smf_roundtrip: bool = None, trace: str = None, weights: str = None,
                **host) -> Result:
        return client.call("metrics", *words, **given(locals()))

    @staticmethod
    def metrics_batch(client, *words, all: bool = None, coverage: str = None, drum_map: str = None, jobs: str = None,
                      lead_lane_from: str = None, list: str = None, out: str = None, overwrite: bool = None,
                      part: str = None, window_bars: str = None, **host) -> Result:
        return client.call("metrics batch", *words, **given(locals()))

    @staticmethod
    def metrics_card(client, *words, all: bool = None, id: str = None, markdown: str = None, overwrite: bool = None,
                     results: str = None, **host) -> Result:
        return client.call("metrics card", *words, **given(locals()))

    @staticmethod
    def metrics_details(client, *words, branch: str = None, id: str = None, track: str = None, **host) -> Result:
        return client.call("metrics details", *words, **given(locals()))

    @staticmethod
    def mgl_ablate(client, *words, branch: str = None, input: str = None, kind: str = None, out: str = None,
                   overwrite: bool = None, **host) -> Result:
        return client.call("mgl ablate", *words, **given(locals()))

    @staticmethod
    def mgl_diagnostics(client, *words, explain: str = None, list: bool = None, **host) -> Result:
        return client.call("mgl diagnostics", *words, **given(locals()))

    @staticmethod
    def mgl_fuzz(client, *words, cases: str = None, mgl: str = None, mode: str = None, seed: str = None,
                 **host) -> Result:
        return client.call("mgl fuzz", *words, **given(locals()))

    @staticmethod
    def mgl_grammar(client, *words, format: str = None, **host) -> Result:
        return client.call("mgl grammar", *words, **given(locals()))

    @staticmethod
    def mgl_repair(client, *words, counterexamples: bool = None, info: str = None, mgl: str = None,
                   provider: str = None, **host) -> Result:
        return client.call("mgl repair", *words, **given(locals()))

    @staticmethod
    def mgl_roundtrip(client, *words, mgl: str = None, **host) -> Result:
        return client.call("mgl roundtrip", *words, **given(locals()))

    @staticmethod
    def mgl_validate(client, *words, fixes: bool = None, mgl: str = None, **host) -> Result:
        return client.call("mgl validate", *words, **given(locals()))

    @staticmethod
    def motif_answer(client, *words, allow_octave: bool = None, at_bar: str = None, end_bar: str = None,
                     semitones: str = None, start_bar: str = None, steps: str = None, track: str = None,
                     **host) -> Result:
        return client.call("motif answer", *words, **given(locals()))

    @staticmethod
    def part_add(client, *words, engine: str = None, name: str = None, role: str = None, section: list = None,
                 **host) -> Result:
        return client.call("part add", *words, **given(locals()))

    @staticmethod
    def part_alternatives(client, *words, context: bool = None, context_section: str = None, end_bar: str = None,
                          engine: str = None, motif: bool = None, n: str = None, register_high: str = None,
                          register_low: str = None, start_bar: str = None, track: str = None, **host) -> Result:
        return client.call("part alternatives", *words, **given(locals()))

    @staticmethod
    def plan_apply(client, *words, branch: str = None, guard_pad_bass: bool = None, made_from: str = None,
                   mgl: str = None, plan_audit_id: str = None, replace: bool = None, **host) -> Result:
        return client.call("plan apply", *words, **given(locals()))

    @staticmethod
    def plan_diff(client, *words, branch: str = None, melody_metrics: bool = None, mgl: str = None, **host) -> Result:
        return client.call("plan diff", *words, **given(locals()))

    @staticmethod
    def plan_lint(client, *words, mgl: str = None, **host) -> Result:
        return client.call("plan lint", *words, **given(locals()))

    @staticmethod
    def plan_response(client, *words, branch: str = None, from_: str = None, mgl: str = None, param: str = None,
                      probe: bool = None, section: str = None, to: str = None, **host) -> Result:
        return client.call("plan response", *words, **given(locals()))

    @staticmethod
    def plan_set(client, *words, branch: str = None, energy: str = None, input: str = None, out: str = None,
                 overwrite: bool = None, param: str = None, probe: bool = None, section: str = None, value: str = None,
                 **host) -> Result:
        return client.call("plan set", *words, **given(locals()))

    @staticmethod
    def plan_show(client, *words, branch: str = None, revision: str = None, **host) -> Result:
        return client.call("plan show", *words, **given(locals()))

    @staticmethod
    def preview_outcomes(client, *words, input: list = None, **host) -> Result:
        return client.call("preview outcomes", *words, **given(locals()))

    @staticmethod
    def private_add(client, *words, branch: str = None, end_bar: str = None, kind: str = None, section: str = None,
                    start_bar: str = None, tracks: str = None, **host) -> Result:
        return client.call("private add", *words, **given(locals()))

    @staticmethod
    def private_list(client, *words, branch: str = None, **host) -> Result:
        return client.call("private list", *words, **given(locals()))

    @staticmethod
    def private_remove(client, *words, branch: str = None, confirm_visible_to_ai: bool = None, mark: str = None,
                       **host) -> Result:
        return client.call("private remove", *words, **given(locals()))

    @staticmethod
    def private_settle(client, *words, branch: str = None, open_to_ai: bool = None, **host) -> Result:
        return client.call("private settle", *words, **given(locals()))

    @staticmethod
    def proof_d_record(client, *words, budget: str = None, out: str = None, outcomes: str = None,
                       overwrite: bool = None, run: str = None, **host) -> Result:
        return client.call("proof-d record", *words, **given(locals()))

    @staticmethod
    def proposals_accept(client, *words, base: str = None, merge_stale: bool = None, **host) -> Result:
        return client.call("proposals accept", *words, **given(locals()))

    @staticmethod
    def proposals_check(client, *words, **host) -> Result:
        return client.call("proposals check", *words, **given(locals()))

    @staticmethod
    def proposals_list(client, *words, state: str = None, **host) -> Result:
        return client.call("proposals list", *words, **given(locals()))

    @staticmethod
    def proposals_reject(client, *words, reason: str = None, **host) -> Result:
        return client.call("proposals reject", *words, **given(locals()))

    @staticmethod
    def proposals_show(client, *words, **host) -> Result:
        return client.call("proposals show", *words, **given(locals()))

    @staticmethod
    def provider_list(client, *words, **host) -> Result:
        return client.call("provider list", *words, **given(locals()))

    @staticmethod
    def provider_select(client, *words, provider: str = None, **host) -> Result:
        return client.call("provider select", *words, **given(locals()))

    @staticmethod
    def provider_send(client, *words, max_tokens: int = None, model: str = None, out: str = None,
                      overwrite: bool = None, prompt: str = None, provider: str = None, retained_tokens: int = None,
                      session: str = None, **host) -> Result:
        return client.call("provider send", *words, **given(locals()))

    @staticmethod
    def provider_show(client, *words, **host) -> Result:
        return client.call("provider show", *words, **given(locals()))

    @staticmethod
    def range_build(client, *words, declaration: str = None, e41: str = None, genre: str = None, out: str = None,
                    overwrite: bool = None, screen: str = None, statistics: str = None, term_cap: int = None,
                    **host) -> Result:
        return client.call("range build", *words, **given(locals()))

    @staticmethod
    def range_gate(client, *words, agreement: str = None, append: str = None, coverage: str = None, date: str = None,
                   out: str = None, overwrite: bool = None, profile_file: str = None, profile_resource: str = None,
                   replace: bool = None, set: list = None, **host) -> Result:
        return client.call("range gate", *words, **given(locals()))

    @staticmethod
    def range_screen(client, *words, declaration: str = None, determinism: str = None, determinism_rerun: str = None,
                     e41: str = None, genre: str = None, out: str = None, overwrite: bool = None,
                     prototype: bool = None, scored: list = None, statistics: str = None, variants: list = None,
                     **host) -> Result:
        return client.call("range screen", *words, **given(locals()))

    @staticmethod
    def range_variants(client, *words, genre_median: str = None, jobs: str = None, lead_lane_from: str = None,
                       list: str = None, ops: str = None, out: str = None, overwrite: bool = None, seeds: str = None,
                       **host) -> Result:
        return client.call("range variants", *words, **given(locals()))

    @staticmethod
    def replay(client, *words, branch: str = None, require_build: bool = None, transcript: str = None,
               **host) -> Result:
        return client.call("replay", *words, **given(locals()))

    @staticmethod
    def reproduce(client, *words, archive: str = None, branch: str = None, engine_family: str = None,
                  engine_mode: str = None, expect_sha256: str = None, mgl: str = None, other_plan: list = None,
                  recorded: str = None, revision: str = None, seeds: str = None, **host) -> Result:
        return client.call("reproduce", *words, **given(locals()))

    @staticmethod
    def revision_restore(client, *words, branch: str = None, reason: str = None, target: str = None, **host) -> Result:
        return client.call("revision restore", *words, **given(locals()))

    @staticmethod
    def revision_show(client, *words, branch: str = None, revision: str = None, **host) -> Result:
        return client.call("revision show", *words, **given(locals()))

    @staticmethod
    def role_list(client, *words, **host) -> Result:
        return client.call("role list", *words, **given(locals()))

    @staticmethod
    def role_run(client, *words, branch: str = None, content_scope: str = None, events: bool = None,
                 max_turns: int = None, min_tool_tokens: int = None, output_budget: int = None, prices: list = None,
                 provider: str = None, session: str = None, task: str = None, **host) -> Result:
        return client.call("role run", *words, **given(locals()))

    @staticmethod
    def role_show(client, *words, **host) -> Result:
        return client.call("role show", *words, **given(locals()))

    @staticmethod
    def run(client, *words, atomic: bool = None, branch: str = None, continue_on_error: bool = None,
            overwrite: bool = None, script: str = None, transcript: str = None, **host) -> Result:
        return client.call("run", *words, **given(locals()))

    @staticmethod
    def screen(client, *words, alerts: bool = None, bars: str = None, branch: str = None,
               compare_detectors: bool = None, features: str = None, mode: str = None,
               record_reference_set: bool = None, references: str = None, threshold: str = None, tracks: str = None,
               uncertainty: bool = None, **host) -> Result:
        return client.call("screen", *words, **given(locals()))

    @staticmethod
    def smf_diff(client, *words, a: str = None, b: str = None, branch: str = None, drop_report: str = None,
                 events: bool = None, target: str = None, what: str = None, **host) -> Result:
        return client.call("smf diff", *words, **given(locals()))

    @staticmethod
    def smf_dump(client, *words, branch: str = None, input: str = None, maps: bool = None, notes: bool = None,
                 **host) -> Result:
        return client.call("smf dump", *words, **given(locals()))

    @staticmethod
    def smf_risks(client, *words, branch: str = None, **host) -> Result:
        return client.call("smf risks", *words, **given(locals()))

    @staticmethod
    def smf_write(client, *words, branch: str = None, from_: str = None, layout: str = None, like: str = None,
                  out: str = None, overwrite: bool = None, **host) -> Result:
        return client.call("smf write", *words, **given(locals()))

    @staticmethod
    def snapshot(client, *words, branch: str = None, engine_mode: str = None, format: str = None, groove: str = None,
                 humanize: str = None, out: str = None, overwrite: bool = None, revision: str = None, **host) -> Result:
        return client.call("snapshot", *words, **given(locals()))

    @staticmethod
    def song_completeness(client, *words, branch: str = None, **host) -> Result:
        return client.call("song completeness", *words, **given(locals()))

    @staticmethod
    def song_create(client, *words, abandon_stored_plan: str = None, abandon_uncertain: bool = None,
                    accept_plan_value: list = None, approve: bool = None, attempts: int = None, branch: str = None,
                    brief: str = None, fallback: str = None, guard_pad_bass: bool = None, lane: str = None,
                    layers: int = None, model: str = None, out: str = None, out_dir: str = None, overwrite: bool = None,
                    plan_out: str = None, plan_prompt: int = None, provider: str = None, resume: bool = None,
                    session: str = None, tuning: str = None, until: str = None, **host) -> Result:
        return client.call("song create", *words, **given(locals()))

    @staticmethod
    def song_dead_sections(client, *words, branch: str = None, **host) -> Result:
        return client.call("song dead-sections", *words, **given(locals()))

    @staticmethod
    def song_lineage(client, *words, bars: str = None, branch: str = None, notes: bool = None, revision: str = None,
                     track: str = None, **host) -> Result:
        return client.call("song lineage", *words, **given(locals()))

    @staticmethod
    def song_replay(client, *words, branch: str = None, **host) -> Result:
        return client.call("song replay", *words, **given(locals()))

    @staticmethod
    def song_sections(client, *words, branch: str = None, **host) -> Result:
        return client.call("song sections", *words, **given(locals()))

    @staticmethod
    def song_status(client, *words, branch: str = None, brief: str = None, layers: int = None, tuning: str = None,
                    **host) -> Result:
        return client.call("song status", *words, **given(locals()))

    @staticmethod
    def sound_check(client, *words, enforce: bool = None, keymap: str = None, keymap_profile: str = None,
                    original: str = None, parent: str = None, proven: str = None, report_only: bool = None,
                    **host) -> Result:
        return client.call("sound check", *words, **given(locals()))

    @staticmethod
    def stats_adjust(client, *words, alpha: float = None, correction: str = None, data: str = None, ids: list = None,
                     p: list = None, p_file: str = None, p_map: dict = None, q: float = None, registry: str = None,
                     **host) -> Result:
        return client.call("stats adjust", *words, **given(locals()))

    @staticmethod
    def stats_association(client, *words, ci: bool = None, clusters: list = None, data: str = None,
                          effective_number: bool = None, groups: list = None, high: list = None, interval: bool = None,
                          level: float = None, low: list = None, max_unknown: float = None, method: str = None,
                          methods: dict = None, min_abs_rho: float = None, mu: float = None, pair_clusters: list = None,
                          pearson: bool = None, rater1: list = None, rater2: list = None, records: list = None,
                          resamples: int = None, seed: int = None, songs: list = None, table: dict = None,
                          traits: dict = None, x: list = None, y: list = None, **host) -> Result:
        return client.call("stats association", *words, **given(locals()))

    @staticmethod
    def stats_bootstrap(client, *words, clusters: list = None, data: str = None, effect: str = None,
                        level: float = None, method: str = None, resamples: int = None, seed: int = None,
                        statistic: str = None, units: list = None, **host) -> Result:
        return client.call("stats bootstrap", *words, **given(locals()))

    @staticmethod
    def stats_describe(client, *words, **host) -> Result:
        return client.call("stats describe", *words, **given(locals()))

    @staticmethod
    def stats_multiverse(client, *words, data: str = None, declaration: dict = None, declaration_file: str = None,
                         frozen_estimate: float = None, manifest: str = None, raw: str = None, result: str = None,
                         **host) -> Result:
        return client.call("stats multiverse", *words, **given(locals()))

    @staticmethod
    def stats_paired(client, *words, alpha: float = None, alternative: str = None, clusters: list = None,
                     data: str = None, diffs: list = None, hl: bool = None, level: float = None,
                     mde_power: float = None, reps: int = None, resamples: int = None, seed: int = None,
                     test: str = None, tost_margin: float = None, zero_method: str = None, **host) -> Result:
        return client.call("stats paired", *words, **given(locals()))

    @staticmethod
    def stats_power(client, *words, data: str = None, design: dict = None, entry: str = None, experiments: str = None,
                    reps: int = None, searches: bool = None, seed: int = None, units_text: str = None,
                    **host) -> Result:
        return client.call("stats power", *words, **given(locals()))

    @staticmethod
    def stats_proportion(client, *words, a: int = None, alpha: float = None, alternative: str = None, b: int = None,
                         c: int = None, d: int = None, data: str = None, k: int = None, k1: int = None, k2: int = None,
                         level: float = None, mde_power: float = None, n: int = None, n1: int = None, n2: int = None,
                         newcombe_method: int = None, p0: float = None, **host) -> Result:
        return client.call("stats proportion", *words, **given(locals()))

    @staticmethod
    def stats_validate(client, *words, data: str = None, out: str = None, record: str = None, record_out: str = None,
                       reference_dir: str = None, simulate: bool = None, **host) -> Result:
        return client.call("stats validate", *words, **given(locals()))

    @staticmethod
    def storage_cleanup(client, *words, branch: str = None, confirm: str = None, drafts: str = None,
                        lose_unmerged: bool = None, **host) -> Result:
        return client.call("storage cleanup", *words, **given(locals()))

    @staticmethod
    def theory_check(client, *words, audition: bool = None, branch: str = None, cadence_definitions: str = None,
                     details: bool = None, humanize: str = None, notes: str = None, preprocessing: str = None,
                     report: bool = None, rules: str = None, style: str = None, voice_separation: str = None,
                     **host) -> Result:
        return client.call("theory check", *words, **given(locals()))

    @staticmethod
    def theory_export_notes(client, *words, branch: str = None, humanize: str = None, out: str = None,
                            overwrite: bool = None, passage_id: str = None, **host) -> Result:
        return client.call("theory export-notes", *words, **given(locals()))

    @staticmethod
    def theory_fixtures_check(client, *words, definitions: str = None, no_regenerate: bool = None, root: str = None,
                              self_test: bool = None, **host) -> Result:
        return client.call("theory fixtures check", *words, **given(locals()))

    @staticmethod
    def theory_fixtures_check_definitions(client, *words, definitions: str = None, root: str = None,
                                          self_test: bool = None, **host) -> Result:
        return client.call("theory fixtures check-definitions", *words, **given(locals()))

    @staticmethod
    def theory_fixtures_generate(client, *words, definitions: str = None, out: str = None, overwrite: bool = None,
                                 root: str = None, split: str = None, version: int = None, **host) -> Result:
        return client.call("theory fixtures generate", *words, **given(locals()))

    @staticmethod
    def theory_fixtures_write_manifest(client, *words, definitions: str = None, out: str = None, overwrite: bool = None,
                                       root: str = None, **host) -> Result:
        return client.call("theory fixtures write-manifest", *words, **given(locals()))

    @staticmethod
    def theory_harmony_notes(client, *words, branch: str = None, **host) -> Result:
        return client.call("theory harmony-notes", *words, **given(locals()))

    @staticmethod
    def theory_key(client, *words, bars: str = None, bass_weight: str = None, batch: bool = None, branch: str = None,
                   estimator: str = None, inputs: str = None, mode: str = None, profile: str = None,
                   sections: bool = None, **host) -> Result:
        return client.call("theory key", *words, **given(locals()))

    @staticmethod
    def toolsafety_audit(client, *words, **host) -> Result:
        return client.call("toolsafety audit", *words, **given(locals()))

    @staticmethod
    def toolsafety_fuzz(client, *words, per_tool: int = None, tools: str = None, **host) -> Result:
        return client.call("toolsafety fuzz", *words, **given(locals()))

    @staticmethod
    def toolsafety_inject(client, *words, ablation: str = None, arm: str = None, **host) -> Result:
        return client.call("toolsafety inject", *words, **given(locals()))

    @staticmethod
    def toolsafety_limits(client, *words, **host) -> Result:
        return client.call("toolsafety limits", *words, **given(locals()))

    @staticmethod
    def toolsafety_propose_only(client, *words, role: str = None, **host) -> Result:
        return client.call("toolsafety propose-only", *words, **given(locals()))

    @staticmethod
    def validity_critique_set_check(client, *words, set: str = None, templates: str = None, **host) -> Result:
        return client.call("validity critique-set check", *words, **given(locals()))

    @staticmethod
    def validity_critique_set_write(client, *words, facts: str = None, out: str = None, overwrite: bool = None,
                                    templates: str = None, **host) -> Result:
        return client.call("validity critique-set write", *words, **given(locals()))

    @staticmethod
    def validity_levels(client, *words, branch: str = None, construct: str = None, levels: str = None,
                        metrics: str = None, min_clusters: str = None, recorded: str = None, stratum: str = None,
                        summary: str = None, **host) -> Result:
        return client.call("validity levels", *words, **given(locals()))

    @staticmethod
    def validity_matrix(client, *words, branch: str = None, engine_family: str = None, metrics: str = None,
                        **host) -> Result:
        return client.call("validity matrix", *words, **given(locals()))

    @staticmethod
    def validity_metamorphic(client, *words, branch: str = None, cases: str = None, component: str = None,
                             max_seconds: str = None, metrics: str = None, out: str = None, overwrite: bool = None,
                             relation: str = None, **host) -> Result:
        return client.call("validity metamorphic", *words, **given(locals()))

    @staticmethod
    def validity_paraphrase_audit(client, *words, briefs: str = None, paraphrases: str = None, sidecars: str = None,
                                  **host) -> Result:
        return client.call("validity paraphrase-audit", *words, **given(locals()))

    @staticmethod
    def validity_plan_fields(client, *words, a: str = None, announced: str = None, b: str = None, genre_a: str = None,
                             genre_b: str = None, genre_probe: str = None, probe: str = None, targets: str = None,
                             text: str = None, **host) -> Result:
        return client.call("validity plan-fields", *words, **given(locals()))
# END generated studio api


# ------------------------------------------------------------------------------------------------ experiments (MG-752)
EXP_OPTIONS = {"root": "value"}
# The operator verbs `mg_evidence op` takes (MG-956..959; skill and walkthrough line checks read this table).
VERBS = ("plan", "run", "studio", "status", "verify", "replay", "report", "new-experiment", "freeze")


def emit(doc, stream=sys.stdout):
    stream.write(json.dumps(doc, sort_keys=True) + "\n")


def evidence_tool():
    """mg_evidence: MG_EVIDENCE (a file or a folder), else the repository's Release build trees."""
    name = "mg_evidence.exe" if os.name == "nt" else "mg_evidence"
    places = [Path(os.environ["MG_EVIDENCE"])] if os.environ.get("MG_EVIDENCE") else [
        REPO / "build" / p / sub for p in ("windows-msvc-ninja", "windows-msvc", "linux-gcc", "linux-clang", "macos-clang")
        for sub in ("Release", "bin/Release", "src/Release", "src")]
    for p in places:
        f = p if p.is_file() else p / name
        if f.is_file():
            return f
    return None


def forward_op(args):
    """`studio.py op <verb> ...` -> `mg_evidence op <verb> ...`: same argv, stdout, stderr and exit, nothing parsed."""
    tool = evidence_tool()
    if tool is None:
        emit({"schema": OUTPUT_SCHEMA, "verb": args[0], "ok": False,
              "error": {"code": "op.io.evidence_missing", "message": "mg_evidence not found (set MG_EVIDENCE)"}})
        return EXIT["io"]
    sys.stdout.flush()
    env = dict(os.environ, MG_OP_PYTHON=sys.executable)
    env.setdefault("MG_EVIDENCE_PYTHON", sys.executable)  # mg_evidence reads this name
    return subprocess.run([str(tool), "op", *args], env=env).returncode


def main(argv):
    if len(argv) >= 2 and argv[0] == "replay":  # alias: studio.py replay <session>/transcript.jsonl [options]
        transcript = Path(argv[1]).resolve()
        argv = ["op", "replay", "--session", transcript.parent.name, "--sessions", str(transcript.parent.parent)] + argv[2:]
    if argv[:1] == ["client-api"]:
        argv = ["op", "client-api"] + argv[1:]
    if len(argv) < 2 or argv[0] != "op":
        emit({"schema": OUTPUT_SCHEMA, "verb": None, "ok": False,
              "error": {"code": "op.usage.verb", "message": "usage: studio.py op <verb> ..."}})
        return EXIT["usage"]
    verb = argv[1]
    if verb != "client-api":  # MG-963 T018: every op verb runs in `mg_evidence op` (MG-956..959); argv as given
        return forward_op(argv[1:])
    try:
        position = secret_like(argv)
        if position is not None:
            raise OpError("validation", "op.validation.secret_like",
                          f"argument {position} looks like a credential; nothing was started and its value was not recorded")
        result = client_api(argv[2:])
    except OpError as e:
        print(f"error: {e.message}", file=sys.stderr)
        emit({"schema": OUTPUT_SCHEMA, "verb": verb, "ok": False, "error": {"code": e.code, "message": e.message}})
        return EXIT[e.key]
    except Exception as e:  # a bug in the client generator itself
        print(f"internal error: {type(e).__name__}: {e}", file=sys.stderr)
        emit({"schema": OUTPUT_SCHEMA, "verb": verb, "ok": False, "error": {"code": "op.internal", "message": str(e)}})
        return EXIT["internal"]
    emit({"schema": OUTPUT_SCHEMA, "verb": verb, "ok": True, "result": result})
    return EXIT["ok"] if result["equal"] else EXIT["internal"]


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
