#!/usr/bin/env python3
"""MG-649 (R6-245) governance check: the Round 6 sealed holdout set (standard library only, run with python -I).

Checks, in repository mode:
  1. tests/fixtures/r6/holdout/sealed.sha256: 72 lines ``<sha256>  <relative path>`` sorted by path (30 briefs,
     30 sidecars, 12 MGL songs) and one ``set <sha256>`` line, set = sha256 of the file lines joined with LF.
  2. tests/fixtures/r6/brief-targets.schema.json parses and requires tempo_bpm, metre, key, length_bars and
     sections, each target an object with ``value`` and a boolean ``stated_in_text``.
  3. No repository file (tracked or untracked non-ignored, up to 1 MiB) hashes to a listed holdout hash, and no
     path other than sealed.sha256 exists under tests/fixtures/r6/holdout/ (before the R6-235 unseal; once
     tests/fixtures/r6/holdout/unseal.json exists, exactly the listed files and that record are accepted there).
  4. .autonomy/evidence/MG-649/holdout-authoring.json names model id, date and the files read; none is an
     instrument path; its set hash equals the hash file's.
  5. R6-245 sits in a batch lower than 5 in docs/lab/engineering/rounds/round6/id-map.json.
  6. When the shared holdout directory {main}/out/r6-holdout exists: every file hash matches and every sidecar
     validates against the schema; otherwise the comparison is skipped and the skip is printed.

``--self-test`` plants each defect in temporary directories and requires the check to fail on it.
``--all`` runs the self-test and then the repository mode (the CTest governance.r6_holdout_sealed).
"""
import argparse
import hashlib
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(HERE))  # private copy of the former scripts/ file-list helper (MG-869; MG-866 ports both)
import repo_files  # noqa: E402

HASH_FILE = "tests/fixtures/r6/holdout/sealed.sha256"
HOLDOUT_DIR = "tests/fixtures/r6/holdout/"
UNSEAL_FILE = "tests/fixtures/r6/holdout/unseal.json"  # MG-776 (R6-235) unseal record; its presence ends the seal
SCHEMA_FILE = "tests/fixtures/r6/brief-targets.schema.json"
RECORD_FILE = "tests/fixtures/records/MG-649/holdout-authoring.json"  # copy of the local-only evidence record (2026-12-05)
ID_MAP = "docs/lab/engineering/rounds/round6/id-map.json"
SCHEMA_ID = "midigenesis.r6.brief_targets.v1"
RECORD_FORMAT = "midigenesis.r6.holdout_authoring.v1"
TARGETS = ("tempo_bpm", "metre", "key", "length_bars", "sections")
COUNTS = {"briefs": 30, "sidecars": 30, "songs": 12}
PATH_RES = {
    "briefs": re.compile(r"^briefs/brief-(\d\d)\.md$"),
    "sidecars": re.compile(r"^sidecars/brief-(\d\d)\.targets\.json$"),
    "songs": re.compile(r"^songs/song-(\d\d)\.mgl$"),
}
LINE_RE = re.compile(r"^([0-9a-f]{64})  (\S+)$")
SET_RE = re.compile(r"^set ([0-9a-f]{64})$")
SCAN_MAX_BYTES = 1 << 20
BATCH_LIMIT = 5

INSTRUMENT_PREFIXES = ("scripts/experiments/", "scripts/r6/", "src/analysis/", "src/evolution/", "tests/fixtures/r6/")
OWN_FIXTURES = ("tests/fixtures/r6/holdout/", SCHEMA_FILE)
INSTRUMENT_FILES = ("docs/lab/round6/experiments-r6.md",)
INSTRUMENT_WORDS = ("metric", "adherence", "theory")


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def is_instrument_path(path: str) -> bool:
    """Spec FR-007: instrument paths the authoring agent must not read."""
    p = path.replace("\\", "/").strip()
    p = p.split(" (", 1)[0].strip()  # annotations such as "docs/lab/round6/prompts.md (preamble, R6-245)"
    while p.startswith("./"):
        p = p[2:]
    low = p.lower()
    if low in INSTRUMENT_FILES:
        return True
    if low.startswith("tests/fixtures/r6/") and (low.startswith(OWN_FIXTURES[0]) or low == OWN_FIXTURES[1]):
        return False
    if low.startswith(INSTRUMENT_PREFIXES):
        return True
    if low.startswith("src/") and any(w in low for w in INSTRUMENT_WORDS):
        return True
    return False


# ---------------------------------------------------------------- 1. hash file

def parse_hash_file(text: str):
    """(entries [(sha, path)], set_hash, errors)."""
    errors = []
    if not text.endswith("\n") or text.endswith("\n\n"):
        errors.append("hash file must end with exactly one LF")
    if "\r" in text:
        errors.append("hash file contains CR characters")
    lines = text.rstrip("\n").split("\n") if text else []
    if not lines or not lines[-1]:
        return [], None, errors + ["hash file is empty"]
    m = SET_RE.match(lines[-1])
    set_hash = m.group(1) if m else None
    if not m:
        errors.append("last line must be 'set <sha256>'")
    entries = []
    for n, line in enumerate(lines[:-1] if m else lines, 1):
        lm = LINE_RE.match(line)
        if not lm:
            errors.append(f"line {n}: not '<sha256>  <relative path>': {line!r}")
            continue
        sha, path = lm.groups()
        if "\\" in path or path.startswith("/") or ":" in path or ".." in path.split("/"):
            errors.append(f"line {n}: path must be relative with forward slashes: {path}")
        entries.append((sha, path))
    paths = [p for _, p in entries]
    if paths != sorted(paths):
        errors.append("file lines are not sorted by path")
    if len(set(paths)) != len(paths):
        errors.append("duplicate path in hash file")
    if len({s for s, _ in entries}) != len(entries):
        errors.append("duplicate hash in hash file")
    kinds = {k: set() for k in PATH_RES}
    for p in paths:
        for kind, rx in PATH_RES.items():
            mm = rx.match(p)
            if mm:
                kinds[kind].add(mm.group(1))
                break
        else:
            errors.append(f"unexpected holdout path: {p}")
    for kind, want in COUNTS.items():
        if len(kinds[kind]) != want:
            errors.append(f"{kind}: {len(kinds[kind])} files, expected {want}")
    if kinds["briefs"] != kinds["sidecars"]:
        errors.append("every brief needs the sidecar with the same number")
    if len(entries) != sum(COUNTS.values()):
        errors.append(f"{len(entries)} file lines, expected {sum(COUNTS.values())}")
    if set_hash is not None:
        file_lines = lines[:-1]
        recomputed = sha256_bytes("\n".join(file_lines).encode("utf-8"))
        if recomputed != set_hash:
            errors.append(f"set hash does not recompute (recorded {set_hash}, computed {recomputed})")
    return entries, set_hash, errors


def render_hash_file(entries) -> str:
    """Contract format for (sha, path) pairs; used by the seal helper and the self-test."""
    file_lines = [f"{sha}  {path}" for sha, path in sorted(entries, key=lambda e: e[1])]
    set_hash = sha256_bytes("\n".join(file_lines).encode("utf-8"))
    return "\n".join(file_lines + [f"set {set_hash}"]) + "\n"


# ---------------------------------------------------------------- 2. schema and sidecar validation

def check_schema_doc(schema) -> list:
    errors = []
    if not isinstance(schema, dict):
        return ["schema is not a JSON object"]
    if "2020-12" not in str(schema.get("$schema", "")):
        errors.append("schema must declare JSON Schema draft 2020-12")
    req = schema.get("required", [])
    props = schema.get("properties", {})
    for t in TARGETS:
        if t not in req:
            errors.append(f"schema does not require target {t}")
        tp = props.get(t)
        if not isinstance(tp, dict):
            errors.append(f"schema has no property {t}")
            continue
        if not {"value", "stated_in_text"} <= set(tp.get("required", [])):
            errors.append(f"target {t} must require value and stated_in_text")
        sit = tp.get("properties", {}).get("stated_in_text", {})
        if sit.get("type") != "boolean":
            errors.append(f"target {t}: stated_in_text must be boolean")
    return errors


def check_schema_file(path: Path) -> list:
    if not path.is_file():
        return [f"schema missing: {path.name}"]
    try:
        schema = json.loads(path.read_text(encoding="utf-8"))
    except (ValueError, UnicodeDecodeError) as exc:
        return [f"schema is not valid JSON: {exc}"]
    return check_schema_doc(schema)


_TYPES = {
    "object": lambda v: isinstance(v, dict),
    "array": lambda v: isinstance(v, list),
    "string": lambda v: isinstance(v, str),
    "integer": lambda v: isinstance(v, int) and not isinstance(v, bool),
    "number": lambda v: isinstance(v, (int, float)) and not isinstance(v, bool),
    "boolean": lambda v: isinstance(v, bool),
}


def validate(value, schema, where="$") -> list:
    """Subset of JSON Schema used by brief-targets.schema.json (type, const, enum, pattern, minimum, maximum,
    minItems, items, required, properties, additionalProperties false)."""
    errors = []
    t = schema.get("type")
    if t and not _TYPES[t](value):
        return [f"{where}: expected {t}"]
    if "const" in schema and value != schema["const"]:
        errors.append(f"{where}: must equal {schema['const']!r}")
    if "enum" in schema and value not in schema["enum"]:
        errors.append(f"{where}: not one of {schema['enum']}")
    if "pattern" in schema and isinstance(value, str) and not re.search(schema["pattern"], value):
        errors.append(f"{where}: does not match {schema['pattern']}")
    if "minimum" in schema and isinstance(value, (int, float)) and value < schema["minimum"]:
        errors.append(f"{where}: below {schema['minimum']}")
    if "maximum" in schema and isinstance(value, (int, float)) and value > schema["maximum"]:
        errors.append(f"{where}: above {schema['maximum']}")
    if isinstance(value, list):
        if len(value) < schema.get("minItems", 0):
            errors.append(f"{where}: fewer than {schema['minItems']} items")
        if "items" in schema:
            for i, item in enumerate(value):
                errors += validate(item, schema["items"], f"{where}[{i}]")
    if isinstance(value, dict):
        for r in schema.get("required", []):
            if r not in value:
                errors.append(f"{where}: missing {r}")
        props = schema.get("properties", {})
        for k, v in value.items():
            if k in props:
                errors += validate(v, props[k], f"{where}.{k}")
            elif schema.get("additionalProperties") is False:
                errors.append(f"{where}: unexpected key {k}")
    return errors


def validate_sidecar(doc, schema, stem: str) -> list:
    errors = validate(doc, schema)
    if errors:
        return errors
    if doc["brief_id"] != stem:
        errors.append(f"brief_id {doc['brief_id']} differs from file stem {stem}")
    total = sum(s["bars"] for s in doc["sections"]["value"])
    if total != doc["length_bars"]["value"]:
        errors.append(f"length_bars {doc['length_bars']['value']} differs from the section sum {total}")
    return errors


# ---------------------------------------------------------------- 3. repository absence

def git_blob_id(data: bytes) -> str:
    """git's object id of a blob with these bytes (SHA-1 over 'blob <len>\\0' + data)."""
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def _git(repo: Path, *args):
    try:
        r = subprocess.run(["git", "-C", str(repo), "-c", "core.quotepath=off", *args], capture_output=True,
                           timeout=120)
    except (OSError, subprocess.SubprocessError):
        return None
    return r.stdout.decode("utf-8", errors="surrogateescape") if r.returncode == 0 else None


def _is_git_top(repo: Path) -> bool:
    top = _git(repo, "rev-parse", "--show-toplevel")
    return bool(top) and Path(top.strip()).resolve() == repo.resolve()


def check_absent(repo: Path, entries, files=None, blob_ids=None) -> list:
    """Spec FR-003. In a git work tree, index entries are compared by git blob id (no file reads; the ids come
    from the authoring record and are verified against the holdout files when they are present) and only
    untracked non-ignored or modified files are hashed. Elsewhere (self-test directories) every file is hashed."""
    errors = []
    listed = {sha for sha, _ in entries}
    # After the MG-776 unseal (record present) exactly the listed files and the record may sit in the holdout folder;
    # MG-776's own verify command checks them against the hash file and the evidence build.
    allowed = {HASH_FILE}
    if (repo / UNSEAL_FILE).is_file():
        allowed |= {HOLDOUT_DIR + p for _, p in entries} | {UNSEAL_FILE}
    if files is None and _is_git_top(repo):
        if not blob_ids:
            return ["authoring record lacks git_blob_ids for the repository scan"]
        blobs = set(blob_ids)
        staged = _git(repo, "ls-files", "-s", "-z") or ""
        for rec in staged.split("\0"):
            if not rec:
                continue
            meta, _, rel = rec.partition("\t")
            if rel in allowed:
                continue
            if rel.startswith(HOLDOUT_DIR):
                errors.append(f"holdout directory holds a file before the unseal: {rel}")
            parts = meta.split()
            if len(parts) >= 2 and parts[1] in blobs:
                errors.append(f"repository file equals a sealed holdout file: {rel}")
        changed = _git(repo, "ls-files", "-z", "-m", "-o", "--exclude-standard") or ""
        files = sorted({rel for rel in changed.split("\0") if rel and (repo / rel).is_file()})
    elif files is None:
        files = repo_files.repo_files(repo)
    for rel in files:
        if rel in allowed:
            continue
        if rel.startswith(HOLDOUT_DIR):
            errors.append(f"holdout directory holds a file before the unseal: {rel}")
        p = repo / rel
        try:
            if p.stat().st_size > SCAN_MAX_BYTES:
                continue
            data = p.read_bytes()
        except OSError:
            continue
        if sha256_bytes(data) in listed or (b"\r\n" in data and sha256_bytes(data.replace(b"\r\n", b"\n")) in listed):
            errors.append(f"repository file equals a sealed holdout file: {rel}")
    return errors


# ---------------------------------------------------------------- 4./5. authoring record and batch rule

def check_record(path: Path, set_hash) -> list:
    if not path.is_file():
        return [f"authoring record missing: {RECORD_FILE}"]
    try:
        rec = json.loads(path.read_text(encoding="utf-8"))
    except (ValueError, UnicodeDecodeError) as exc:
        return [f"authoring record is not valid JSON: {exc}"]
    errors = []
    if rec.get("format") != RECORD_FORMAT:
        errors.append(f"authoring record format must be {RECORD_FORMAT}")
    if not isinstance(rec.get("model_id"), str) or not rec["model_id"].strip():
        errors.append("authoring record names no model_id")
    if not isinstance(rec.get("date"), str) or not re.match(r"^\d{4}-\d{2}-\d{2}$", rec["date"]):
        errors.append("authoring record has no ISO date")
    files = rec.get("files_read")
    if not isinstance(files, list) or not files or not all(isinstance(f, str) and f.strip() for f in files):
        errors.append("authoring record lists no files_read")
    else:
        for f in files:
            if is_instrument_path(f):
                errors.append(f"authoring record lists an instrument path as read: {f}")
    if rec.get("counts") != COUNTS:
        errors.append(f"authoring record counts must be {COUNTS}")
    if set_hash is not None and rec.get("set_sha256") != set_hash:
        errors.append("authoring record set_sha256 differs from the hash file")
    blobs = rec.get("git_blob_ids")
    if (not isinstance(blobs, list) or len(blobs) != sum(COUNTS.values())
            or not all(isinstance(b, str) and re.fullmatch(r"[0-9a-f]{40}", b) for b in blobs)):
        errors.append("authoring record git_blob_ids must list 72 git blob ids")
    ver = rec.get("verification", {})
    if ver.get("files_hashed") != 72 or ver.get("mismatches") != 0 or ver.get("sidecars_valid") != 30:
        errors.append("authoring record verification must be 72 hashed, 0 mismatches, 30 sidecars valid")
    return errors


def check_batch(path: Path) -> list:
    try:
        doc = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        return [f"id map unreadable: {exc}"]
    for f in doc.get("features", []):
        if f.get("r6") == "R6-245":
            b = f.get("batch")
            if not isinstance(b, int) or b >= BATCH_LIMIT:
                return [f"R6-245 is in batch {b}; it must be in a batch lower than {BATCH_LIMIT}"]
            return []
    return ["R6-245 is not in the id map"]


# ---------------------------------------------------------------- 6. shared holdout directory

def check_holdout_root(root: Path, entries, schema_path: Path, blob_ids=None):
    """(errors, message)."""
    if not root.is_dir():
        return [], f"holdout files: directory absent ({root}), comparison skipped"
    errors = []
    if blob_ids is not None:
        actual = sorted(git_blob_id((root / rel).read_bytes()) for _, rel in entries if (root / rel).is_file())
        if sorted(blob_ids) != actual:
            errors.append("authoring record git_blob_ids differ from the holdout files")
    try:
        schema = json.loads(schema_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        schema = None
    on_disk = sorted(p.relative_to(root).as_posix() for p in root.rglob("*") if p.is_file())
    listed = {path for _, path in entries}
    for extra in sorted(set(on_disk) - listed):
        errors.append(f"holdout directory holds an unlisted file: {extra}")
    ok = 0
    valid = 0
    for sha, rel in entries:
        p = root / rel
        if not p.is_file():
            errors.append(f"holdout file missing: {rel}")
            continue
        data = p.read_bytes()
        if sha256_bytes(data) != sha:
            errors.append(f"holdout file hash differs: {rel}")
        else:
            ok += 1
        if rel.startswith("sidecars/") and schema is not None:
            try:
                doc = json.loads(data.decode("utf-8"))
                errs = validate_sidecar(doc, schema, rel.split("/")[-1].split(".")[0])
            except (ValueError, UnicodeDecodeError) as exc:
                errs = [str(exc)]
            if errs:
                errors.append(f"sidecar invalid: {rel}: {errs[0]}")
            else:
                valid += 1
    return errors, f"holdout files: verified {ok}/{len(entries)}, sidecars valid {valid}"


# ---------------------------------------------------------------- driver

def main_checkout(repo: Path) -> Path:
    r = subprocess.run(["git", "-C", str(repo), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                       capture_output=True, text=True, timeout=60)
    if r.returncode != 0 or not r.stdout.strip():
        return repo
    return Path(r.stdout.strip()).resolve().parent


def run_repo(repo: Path, holdout_root: Path, files=None, quiet=False):
    errors = []
    hp = repo / HASH_FILE
    entries, set_hash = [], None
    if not hp.is_file():
        errors.append(f"hash file missing: {HASH_FILE}")
    else:
        entries, set_hash, errs = parse_hash_file(hp.read_bytes().decode("utf-8"))
        errors += errs
    errors += check_schema_file(repo / SCHEMA_FILE)
    rec_errors = check_record(repo / RECORD_FILE, set_hash)
    blob_ids = None
    if not rec_errors:
        blob_ids = json.loads((repo / RECORD_FILE).read_text(encoding="utf-8")).get("git_blob_ids")
    if entries:
        errors += check_absent(repo, entries, files, blob_ids)
    errors += rec_errors
    errors += check_batch(repo / ID_MAP)
    msg = ""
    if entries:
        errs, msg = check_holdout_root(holdout_root, entries, repo / SCHEMA_FILE, blob_ids)
        errors += errs
    if not quiet and msg:
        print(msg)
    return errors


def self_test() -> int:
    """Plant each defect and require a named failure; a valid synthetic set must pass."""
    failures = []
    schema = json.loads((REPO / SCHEMA_FILE).read_text(encoding="utf-8")) if (REPO / SCHEMA_FILE).is_file() else None
    if schema is None:
        print("self-test: schema missing, cannot build the synthetic set")
        return 1

    def sidecar(n):
        return {"schema": SCHEMA_ID, "brief_id": f"brief-{n:02d}",
                "tempo_bpm": {"value": 100, "stated_in_text": True},
                "metre": {"value": "4/4", "stated_in_text": False},
                "key": {"value": "D minor", "stated_in_text": True},
                "length_bars": {"value": 16, "stated_in_text": False},
                "sections": {"value": [{"name": "A", "bars": 8}, {"name": "B", "bars": 8}],
                             "stated_in_text": True}}

    def build(tmp: Path):
        repo = tmp / "repo"
        root = tmp / "holdout"
        files = {}
        for n in range(1, 31):
            files[f"briefs/brief-{n:02d}.md"] = f"synthetic brief {n}\n".encode()
            files[f"sidecars/brief-{n:02d}.targets.json"] = json.dumps(sidecar(n)).encode()
        for n in range(1, 13):
            files[f"songs/song-{n:02d}.mgl"] = f"synthetic song {n}\n".encode()
        for rel, data in files.items():
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_bytes(data)
        entries = [(sha256_bytes(d), rel) for rel, d in files.items()]
        text = render_hash_file(entries)
        set_hash = text.rstrip("\n").split("\n")[-1].split(" ")[1]
        for rel in (HASH_FILE, SCHEMA_FILE, RECORD_FILE, ID_MAP):
            (repo / rel).parent.mkdir(parents=True, exist_ok=True)
        (repo / HASH_FILE).write_bytes(text.encode())
        (repo / SCHEMA_FILE).write_text(json.dumps(schema), encoding="utf-8")
        record = {"format": RECORD_FORMAT, "feature": "MG-649", "r6": "R6-245", "model_id": "synthetic-model",
                  "date": "2026-12-04", "files_read": ["docs/mgl/README.md", "docs/samples/a.mgl"],
                  "counts": dict(COUNTS), "set_sha256": set_hash,
                  "git_blob_ids": sorted(git_blob_id(d) for d in files.values()),
                  "verification": {"files_hashed": 72, "mismatches": 0, "sidecars_valid": 30}}
        (repo / RECORD_FILE).write_text(json.dumps(record), encoding="utf-8")
        (repo / ID_MAP).write_text(json.dumps({"features": [{"r6": "R6-245", "batch": 2}]}), encoding="utf-8")
        return repo, root, files, record

    def tracked(repo):
        return sorted(p.relative_to(repo).as_posix() for p in repo.rglob("*") if p.is_file())

    def case(name, mutate, expect):
        with tempfile.TemporaryDirectory() as td:
            repo, root, files, record = build(Path(td))
            mutate(repo, root, files, record)
            errs = run_repo(repo, root, tracked(repo), quiet=True)
            if expect is None:
                if errs:
                    failures.append(f"{name}: expected pass, got {errs}")
            elif not any(expect in e for e in errs):
                failures.append(f"{name}: expected failure containing {expect!r}, got {errs}")

    def edit_hash(fn):
        def m(repo, root, files, record):
            p = repo / HASH_FILE
            p.write_bytes(fn(p.read_bytes().decode()).encode())
        return m

    def lines_op(fn, reseal=True):
        def t(text):
            lines = text.rstrip("\n").split("\n")
            body = fn(lines[:-1])
            if not reseal:
                return "\n".join(body + [lines[-1]]) + "\n"
            return "\n".join(body + ["set " + sha256_bytes("\n".join(body).encode())]) + "\n"
        return t

    def write_record(fn):
        def m(repo, root, files, record):
            fn(record)
            (repo / RECORD_FILE).write_text(json.dumps(record), encoding="utf-8")
        return m

    def write_schema(fn):
        def m(repo, root, files, record):
            s = json.loads(json.dumps(schema))
            fn(s)
            (repo / SCHEMA_FILE).write_text(json.dumps(s), encoding="utf-8")
        return m

    def plant(rel, data_from=None, data=None):
        def m(repo, root, files, record):
            (repo / rel).parent.mkdir(parents=True, exist_ok=True)
            (repo / rel).write_bytes(files[data_from] if data_from else data)
        return m

    noop = lambda *a: None  # noqa: E731
    first_line = lambda ls: ["0" * 64 + ls[0][64:]] + ls[1:]  # noqa: E731
    case("valid synthetic set", noop, None)
    # US1: hash-file format
    case("changed file line", edit_hash(lines_op(first_line, reseal=False)), "set hash does not recompute")
    case("missing line", edit_hash(lines_op(lambda ls: ls[1:])), "expected 30")
    case("extra line (73)", edit_hash(lines_op(lambda ls: ls + ["a" * 64 + "  songs/song-13.mgl"])), "songs: 13")
    case("unsorted paths", edit_hash(lines_op(lambda ls: [ls[1], ls[0]] + ls[2:])), "not sorted")
    case("duplicate path", edit_hash(lines_op(lambda ls: ls[:1] + ["b" * 64 + ls[0][64:]] + ls[1:])),
         "duplicate path")
    case("duplicate hash", edit_hash(lines_op(lambda ls: ls[:1] + [ls[0][:64] + ls[1][64:]] + ls[2:])),
         "duplicate hash")
    case("wrong set hash", edit_hash(lambda t: t[: t.rindex("set ") + 4] + "f" * 64 + "\n"),
         "set hash does not recompute")
    case("backslash path", edit_hash(lines_op(lambda ls: [ls[0].replace("briefs/", "briefs\\")] + ls[1:])),
         "forward slashes")
    case("uppercase hex", edit_hash(lines_op(lambda ls: [ls[0][:64].upper() + ls[0][64:]] + ls[1:])),
         "not '<sha256>")
    case("extra blank line", edit_hash(lambda t: t + "\n"), "exactly one LF")
    case("missing hash file", lambda repo, *a: (repo / HASH_FILE).unlink(), "hash file missing")
    case("holdout file mismatch", lambda repo, root, *a: (root / "songs/song-01.mgl").write_bytes(b"changed\n"),
         "hash differs")
    # US3: schema
    case("schema without a required target", write_schema(lambda s: s["required"].remove("metre")),
         "does not require target metre")
    case("target without stated_in_text",
         write_schema(lambda s: s["properties"]["key"]["required"].remove("stated_in_text")),
         "must require value and stated_in_text")
    case("schema invalid JSON", lambda repo, *a: (repo / SCHEMA_FILE).write_text("{", encoding="utf-8"),
         "not valid JSON")
    # US2: absence from the repository
    case("renamed holdout copy committed", plant("docs/notes/idea.txt", data_from="songs/song-05.mgl"),
         "equals a sealed holdout file")
    case("CRLF holdout copy committed",
         lambda repo, root, files, rec: plant("docs/x.md", data=files["briefs/brief-02.md"].replace(b"\n", b"\r\n"))(
             repo, root, files, rec), "equals a sealed holdout file")
    case("file under holdout dir", plant(HOLDOUT_DIR + "briefs/brief-01.md", data=b"other\n"),
         "holdout directory holds a file")

    def unsealed(extra=None, record_file=True):  # MG-776: once the unseal record exists the listed files are accepted
        def m(repo, root, files, record):
            for rel, data in files.items():
                plant(HOLDOUT_DIR + rel, data=data)(repo, root, files, record)
            if record_file:
                plant(UNSEAL_FILE, data=b"{}\n")(repo, root, files, record)
            if extra:
                plant(HOLDOUT_DIR + extra, data=b"other\n")(repo, root, files, record)
        return m
    case("unsealed set accepted", unsealed(), None)
    case("unsealed set with an unlisted file", unsealed("notes.txt"), "holdout directory holds a file")
    case("listed files without the unseal record", unsealed(record_file=False), "holdout directory holds a file")
    # US4: authoring record and batch rule
    for bad in ("scripts/experiments/run_experiment.py", "scripts/r6/run_experiment.py", "src/analysis/x.cpp", "src/evolution/y.cpp",
                "tests/fixtures/r6/briefs/a.json", "docs/lab/round6/experiments-r6.md", "src/core/theory.cpp",
                "src/ai/adherence.cpp", "src/generators/metrics.h"):
        case(f"instrument read {bad}", write_record(lambda r, b=bad: r["files_read"].append(b)),
             "instrument path")
    case("record without model_id", write_record(lambda r: r.pop("model_id")), "no model_id")
    case("record without date", write_record(lambda r: r.update(date="today")), "no ISO date")
    case("record without files_read", write_record(lambda r: r.update(files_read=[])), "no files_read")
    case("record set hash differs", write_record(lambda r: r.update(set_sha256="0" * 64)), "set_sha256 differs")
    case("record missing", lambda repo, *a: (repo / RECORD_FILE).unlink(), "authoring record missing")
    case("record without git_blob_ids", write_record(lambda r: r.pop("git_blob_ids")), "git_blob_ids must list")
    case("record blob ids differ from the files",
         write_record(lambda r: r.update(git_blob_ids=["0" * 40] + r["git_blob_ids"][1:])),
         "git_blob_ids differ")

    # US2 in a git work tree: index entries compared by blob id, untracked files hashed.
    def git_case(name, plant_fn, expect):
        with tempfile.TemporaryDirectory() as td:
            repo, root, files, record = build(Path(td))
            if subprocess.run(["git", "init", "-q", str(repo)], capture_output=True).returncode != 0:
                failures.append(f"{name}: git init failed")
                return
            subprocess.run(["git", "-C", str(repo), "add", "-A"], capture_output=True)
            plant_fn(repo, files)
            errs = run_repo(repo, root, None, quiet=True)
            if expect is None:
                if errs:
                    failures.append(f"{name}: expected pass, got {errs}")
            elif not any(expect in e for e in errs):
                failures.append(f"{name}: expected failure containing {expect!r}, got {errs}")

    def staged_copy(repo, files):
        (repo / "notes").mkdir()
        (repo / "notes/kept.txt").write_bytes(files["sidecars/brief-07.targets.json"])
        subprocess.run(["git", "-C", str(repo), "add", "notes/kept.txt"], capture_output=True)

    def untracked_copy(repo, files):
        (repo / "draft.mgl").write_bytes(files["songs/song-09.mgl"])

    git_case("git: clean index", lambda *a: None, None)
    git_case("git: staged holdout copy", staged_copy, "equals a sealed holdout file")
    git_case("git: untracked holdout copy", untracked_copy, "equals a sealed holdout file")
    case("batch 5", lambda repo, *a: (repo / ID_MAP).write_text(
        json.dumps({"features": [{"r6": "R6-245", "batch": 5}]}), encoding="utf-8"), "batch 5")

    # Sidecar negative case (shared holdout directory mode) and own-fixture paths are not instruments.
    with tempfile.TemporaryDirectory() as td:
        repo, root, files, record = build(Path(td))
        bad = json.loads(files["sidecars/brief-03.targets.json"])
        bad["length_bars"]["value"] = 99
        data = json.dumps(bad).encode()
        (root / "sidecars/brief-03.targets.json").write_bytes(data)
        entries = [(sha256_bytes(data) if rel == "sidecars/brief-03.targets.json" else sha256_bytes(d), rel)
                   for rel, d in files.items()]
        errs, _ = check_holdout_root(root, entries, repo / SCHEMA_FILE)
        if not any("sidecar invalid" in e for e in errs):
            failures.append(f"invalid sidecar: expected failure, got {errs}")
    for own in (HASH_FILE, SCHEMA_FILE, "docs/lab/round6/prompts.md (preamble and R6-245 section only)",
                "docs/mgl/README.md"):
        if is_instrument_path(own):
            failures.append(f"own or allowed path classified as instrument: {own}")

    for f in failures:
        print("SELF-TEST FAIL:", f)
    if failures:
        return 1
    print("self-test: OK")
    return 0


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--repo", type=Path, default=REPO)
    ap.add_argument("--holdout-root", type=Path, default=None)
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--all", action="store_true", help="self-test, then repository mode")
    a = ap.parse_args(argv)
    if a.self_test or a.all:
        rc = self_test()
        if rc or a.self_test:
            return rc
    repo = a.repo.resolve()
    root = a.holdout_root or (main_checkout(repo) / "out" / "r6-holdout")
    errors = run_repo(repo, root)
    for e in errors:
        print("FAIL:", e)
    if errors:
        print(f"holdout sealed: {len(errors)} problem(s)")
        return 1
    print("holdout sealed: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
