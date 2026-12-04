"""Evidence-build check: every CLI the R6-230 record lists for a used configuration must report, through
`--version --json`, the recorded source commit, build type, /fp mode, Qt flag and compiler (never binary sha256)."""
import hashlib
import json
import os
import subprocess
from pathlib import Path

# (version JSON key, record key)
FIELDS = (("sourceCommit", "source_commit"), ("buildType", "build_type"), ("fpMode", "fp_mode"), ("qt", "qt"),
          ("compiler", "compiler"))


def exe(folder: Path, name: str) -> Path:
    return folder / (name + ".exe" if os.name == "nt" else name)


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def version_json(path: Path, env=None):
    """(parsed JSON or None, detail)."""
    try:
        proc = subprocess.run([str(path), "--version", "--json"], capture_output=True, text=True, timeout=60, env=env)
    except (OSError, subprocess.TimeoutExpired) as e:
        return None, f"could not run: {type(e).__name__}"
    if proc.returncode != 0:
        return None, f"exit {proc.returncode}"
    try:
        doc = json.loads(proc.stdout.strip().splitlines()[-1])
    except (ValueError, IndexError):
        return None, "output is not JSON"
    return (doc, "ok") if isinstance(doc, dict) else (None, "output is not a JSON object")


def describe_tree(folder: Path, clis, env=None) -> dict:
    """Version JSON and informational sha256 of the CLIs present in a folder (dry runs; nothing is checked)."""
    out = {}
    for name in clis:
        p = exe(folder, name)
        if p.is_file():
            doc, _ = version_json(p, env)
            out[name] = {"version_json": doc, "binary_sha256_informational": sha256_file(p)}
    return out


def check(record: dict, bin_root: Path, configurations, env=None):
    """(ok, reason, per-configuration provenance). reason is `wrong_build: ...` on failure."""
    if not isinstance(record, dict) or not isinstance(record.get("configurations"), dict):
        return False, "wrong_build: evidence-build record missing or without configurations", {}
    want_commit = record.get("source_commit")
    prov = {}
    for cfg in configurations:
        rec = record["configurations"].get(cfg)
        if not isinstance(rec, dict):
            return False, f"wrong_build: configuration {cfg} not in the evidence-build record", prov
        folder = bin_root / cfg
        if not folder.is_dir():
            return False, f"wrong_build: configuration folder {cfg} missing under --bin-root", prov
        clis = rec.get("clis") or []
        if not clis:
            return False, f"wrong_build: configuration {cfg} lists no CLI", prov
        entry = {k: rec.get(k) for k in ("preset", "build_type", "fp_mode", "qt", "compiler", "engine_version")}
        entry["clis"] = {}
        for name in clis:
            p = exe(folder, name)
            if not p.is_file():
                return False, f"wrong_build: {name} missing in {cfg}", prov
            doc, detail = version_json(p, env)
            if doc is None:
                return False, f"wrong_build: {name} {cfg} --version --json {detail}", prov
            want = dict(rec)
            want["source_commit"] = want_commit
            for got_key, rec_key in FIELDS:
                if doc.get(got_key) != want.get(rec_key):
                    return (False, f"wrong_build: {name} {cfg} {rec_key} {doc.get(got_key)!r} != "
                                   f"{want.get(rec_key)!r}", prov)
            entry["clis"][name] = {"version_json": doc, "binary_sha256_informational": sha256_file(p)}
        prov[cfg] = entry
    return True, "ok", prov
