#!/usr/bin/env python3
"""MG-145 experimental-protocol checker (standard library only, run with `python -I`).

  python -I scripts/protocol_check.py check [--root DIR]
  python -I scripts/protocol_check.py freeze VERSION [--by NAME] [--root DIR]
  python -I scripts/protocol_check.py manifest FILE [--root DIR]

check   validates docs/lab/engineering/protocol: version index and frozen-version hashes, preregistration fields, outcomes
        against docs/metrics/metric-registry.json, arms, analysis plan, original prompt sets (disjoint by id
        and normalised text, sizes, holdout fraction), the holdout hash commitment, holdout leaks into the
        declared tuning paths, the human-evidence record (pending = no studies; only owner-run studies) and, when
        present, the MG-285 human-study status record (owner-blocked / ready = no participants, ratings or results).
freeze  records a draft version's SHA-256 in the index; refuses an already-frozen version or a failing check.
manifest validates a reproducibility manifest against the frozen protocol.
Exit 0 clean, 1 problems (`PROTOCOL ...`, `MANIFEST ...`, `REFUSED ...`), 2 IO/JSON error.
"""
import argparse
import datetime
import hashlib
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
PROTO = Path("docs/lab/engineering/protocol")
REQUIRED = ["schema", "version", "predecessor", "rationale", "hypotheses", "outcomes", "human_scales", "arms",
            "blinding", "sample_size", "analysis", "prompts", "holdout_sha256", "tuning_paths"]
ANALYSIS = ["test", "alpha", "correction", "effect_size", "bootstrap_resamples"]
BLINDING = ["anonymisation", "ordering", "renderer"]
ARM_KINDS = {"baseline", "system", "ablation"}
HEX40 = re.compile(r"^[0-9a-f]{40}$")
HEX64 = re.compile(r"^[0-9a-f]{64}$")


class ProtocolError(Exception):
    pass


def norm_bytes(p: Path) -> bytes:
    return p.read_bytes().replace(b"\r\n", b"\n")


def sha_file(p: Path) -> str:
    return hashlib.sha256(norm_bytes(p)).hexdigest()


def norm_text(s: str) -> str:
    return " ".join(s.lower().split())


def load(p: Path):
    try:
        return json.loads(p.read_text(encoding="utf-8-sig"))
    except (OSError, ValueError) as e:
        raise ProtocolError(f"cannot read {p}: {e}")


class Protocol:
    def __init__(self, root: Path):
        self.root = root
        self.dir = root / PROTO
        self.index = load(self.dir / "index.json")
        self.versions = {}
        for v in self.index.get("versions", []):
            self.versions[v["version"]] = (v, load(self.dir / v["file"]))
        reg = load(root / "docs" / "metrics" / "metric-registry.json")
        self.metrics = {m["id"] for m in reg.get("metrics", [])}

    def latest(self):
        return self.versions[max(self.versions)][1] if self.versions else {}

    def prompt_sets(self, pre):
        p = pre.get("prompts", {})
        return load(self.dir / p.get("tuning", "")), load(self.dir / p.get("holdout", ""))


def check_version(n, entry, pre, proto: Protocol, problems):
    tag = f"PROTOCOL v{n}"
    for f in REQUIRED:
        if f not in pre:
            problems.append(f"{tag} missing field '{f}'")
    if pre.get("schema") != "midigenesis.preregistration" or pre.get("version") != n:
        problems.append(f"{tag} schema/version mismatch")
    if n > 1:
        if pre.get("predecessor") != n - 1:
            problems.append(f"{tag} predecessor must be {n - 1}")
        if not str(pre.get("rationale") or "").strip():
            problems.append(f"{tag} rationale required for a new version")
    if entry.get("status") == "frozen":
        recorded = entry.get("sha256")
        actual = sha_file(proto.dir / entry["file"])
        if recorded != actual:
            problems.append(f"{tag} frozen content changed (sha256 {actual[:12]} != recorded {str(recorded)[:12]}); create a new version instead")
    elif entry.get("status") != "draft":
        problems.append(f"{tag} bad status '{entry.get('status')}'")
    scales = {s.get("id") for s in pre.get("human_scales", [])}
    for s in pre.get("human_scales", []):
        if not s.get("question") or not isinstance(s.get("levels"), int) or s["levels"] < 2:
            problems.append(f"{tag} human scale {s.get('id')} needs a question and >= 2 levels")
    outcomes = {o.get("id") for o in pre.get("outcomes", [])}
    if not any(o.get("primary") for o in pre.get("outcomes", [])):
        problems.append(f"{tag} needs at least one primary outcome")
    for o in pre.get("outcomes", []):
        if o.get("kind") == "metric":
            if o.get("metric") not in proto.metrics:
                problems.append(f"{tag} outcome {o.get('id')} unknown metric {o.get('metric')}")
        elif o.get("kind") == "human":
            if o.get("scale") not in scales:
                problems.append(f"{tag} outcome {o.get('id')} unknown human scale {o.get('scale')}")
        else:
            problems.append(f"{tag} outcome {o.get('id')} bad kind '{o.get('kind')}'")
    for h in pre.get("hypotheses", []):
        if not h.get("statement") or not h.get("outcomes"):
            problems.append(f"{tag} hypothesis {h.get('id')} needs a statement and outcomes")
        for oid in h.get("outcomes", []):
            if oid not in outcomes:
                problems.append(f"{tag} hypothesis {h.get('id')} cites unknown outcome {oid}")
    arms = {a.get("id"): a for a in pre.get("arms", [])}
    if not any(a.get("kind") == "baseline" for a in arms.values()):
        problems.append(f"{tag} needs a baseline arm")
    for aid, a in arms.items():
        if a.get("kind") not in ARM_KINDS:
            problems.append(f"{tag} arm {aid} bad kind '{a.get('kind')}'")
        if a.get("kind") == "ablation" and (a.get("reference") not in arms or not a.get("changes")):
            problems.append(f"{tag} arm {aid} ablation needs an existing reference arm and non-empty changes")
    for k in BLINDING:
        if not (pre.get("blinding") or {}).get(k):
            problems.append(f"{tag} blinding missing {k}")
    ss = pre.get("sample_size") or {}
    if not isinstance(ss.get("min_pairs_per_comparison"), int) or ss["min_pairs_per_comparison"] < 1 or not isinstance(ss.get("seeds"), int):
        problems.append(f"{tag} sample_size needs integer min_pairs_per_comparison and seeds")
    an = pre.get("analysis") or {}
    for k in ANALYSIS:
        if k not in an or an[k] in ("", None):
            problems.append(f"{tag} analysis missing {k}")
    if "alpha" in an and not (isinstance(an["alpha"], (int, float)) and 0 < an["alpha"] < 1):
        problems.append(f"{tag} analysis alpha must be in (0, 1)")


def check_prompts(pre, proto: Protocol, problems):
    tuning, holdout = proto.prompt_sets(pre)
    sets = {"tuning": tuning.get("prompts", []), "holdout": holdout.get("prompts", [])}
    ids, texts = {}, {}
    for name, ps in sets.items():
        for p in ps:
            pid, text = p.get("id", "?"), p.get("text", "")
            if not str(text).strip():
                problems.append(f"PROTOCOL prompts {pid} empty text")
                continue
            if pid in ids and ids[pid] != name:
                problems.append(f"PROTOCOL prompts {pid} appears in both tuning and holdout")
            elif pid in ids:
                problems.append(f"PROTOCOL prompts duplicate id {pid}")
            ids.setdefault(pid, name)
            t = norm_text(text)
            if t in texts and texts[t][1] != name:
                problems.append(f"PROTOCOL prompts text of {texts[t][0]} and {pid} appears in both sets")
            elif t in texts:
                problems.append(f"PROTOCOL prompts duplicate text {texts[t][0]} and {pid}")
            texts.setdefault(t, (pid, name))
    total = len(sets["tuning"]) + len(sets["holdout"])
    cfg = pre.get("prompts", {})
    if total < cfg.get("min_total", 40):
        problems.append(f"PROTOCOL prompts need at least {cfg.get('min_total', 40)} prompts, have {total}")
    frac = len(sets["holdout"]) / total if total else 0
    if frac < cfg.get("min_holdout_fraction", 0.25):
        problems.append(f"PROTOCOL prompts holdout fraction {frac:.2f} below {cfg.get('min_holdout_fraction', 0.25)}")
    return sets


def check_holdout_and_leaks(pre, n, sets, proto: Protocol, problems):
    hpath = proto.dir / pre.get("prompts", {}).get("holdout", "")
    actual = sha_file(hpath)
    if pre.get("holdout_sha256") != actual:
        problems.append(f"PROTOCOL holdout sha256 {actual[:12]} does not match v{n} commitment {str(pre.get('holdout_sha256'))[:12]}")
    excluded = {hpath.resolve()} | {(proto.dir / e["file"]).resolve() for e, _ in proto.versions.values()}
    hold = [(p["id"], norm_text(p.get("text", ""))) for p in sets["holdout"] if str(p.get("text", "")).strip()]
    for tp in pre.get("tuning_paths", []):
        base = proto.root / tp
        files = [base] if base.is_file() else (sorted(f for f in base.rglob("*") if f.is_file()) if base.is_dir() else [])
        for f in files:
            if f.resolve() in excluded:
                continue
            try:
                raw = f.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            flat = norm_text(raw)
            rel = f.relative_to(proto.root).as_posix()
            for pid, text in hold:
                if re.search(r"\b" + re.escape(pid) + r"\b", raw):
                    problems.append(f"PROTOCOL leak {rel} references holdout prompt {pid}")
                elif text and text in flat:
                    problems.append(f"PROTOCOL leak {rel} contains the text of holdout prompt {pid}")


def check_human(proto: Protocol, problems):
    he = load(proto.dir / "human-evidence.json")
    studies = he.get("studies", [])
    if he.get("schema") != "midigenesis.human-evidence":
        problems.append("PROTOCOL human-evidence bad schema")
    if he.get("status") == "pending":
        if studies:
            problems.append("PROTOCOL human-evidence status pending but studies are present")
    elif he.get("status") == "collected":
        if not studies:
            problems.append("PROTOCOL human-evidence status collected without studies")
    else:
        problems.append(f"PROTOCOL human-evidence bad status '{he.get('status')}'")
    for s in studies:
        if s.get("provenance") != "owner-run":
            problems.append(f"PROTOCOL human-evidence study {s.get('id')} provenance must be owner-run, got '{s.get('provenance')}'")
        if s.get("preregistration_version") not in {n for n, (e, _) in proto.versions.items() if e.get("status") == "frozen"}:
            problems.append(f"PROTOCOL human-evidence study {s.get('id')} must cite a frozen preregistration version")
    return he


STUDY_STATUSES = {"owner-blocked", "ready", "collected"}


def check_human_study(proto: Protocol, he, problems):
    """MG-285: the human-study status record may not claim data that the human-evidence record does not hold."""
    path = proto.dir / "human-study" / "status.json"
    if not path.is_file():
        return
    st = load(path)
    status = st.get("status")
    if st.get("schema") != "midigenesis.human-study-status":
        problems.append("PROTOCOL human-study status bad schema")
    if status not in STUDY_STATUSES:
        problems.append(f"PROTOCOL human-study status bad status '{status}'")
        return
    if status != "collected":
        if st.get("participants", 0) != 0 or st.get("ratings", 0) != 0 or st.get("results"):
            problems.append(f"PROTOCOL human-study status '{status}' must report 0 participants, 0 ratings and no results")
    if status == "collected" and he.get("status") != "collected":
        problems.append("PROTOCOL human-study status 'collected' but human-evidence is not collected (owner-run studies only)")
    if he.get("status") == "pending" and status == "collected":
        problems.append("PROTOCOL human-study status contradicts pending human evidence")


def run_check(proto: Protocol):
    problems = []
    if proto.index.get("schema") != "midigenesis.protocol-index":
        problems.append("PROTOCOL index bad schema")
    if not proto.versions:
        problems.append("PROTOCOL index has no versions")
        return problems
    for n, (entry, pre) in sorted(proto.versions.items()):
        check_version(n, entry, pre, proto, problems)
    latest_n = max(proto.versions)
    pre = proto.versions[latest_n][1]
    sets = check_prompts(pre, proto, problems)
    for n, (entry, p) in sorted(proto.versions.items()):
        if entry.get("status") == "frozen" or n == latest_n:
            check_holdout_and_leaks(p, n, sets, proto, problems)
    he = check_human(proto, problems)
    check_human_study(proto, he, problems)
    return problems


def cmd_check(root: Path) -> int:
    proto = Protocol(root)
    problems = run_check(proto)
    for p in problems:
        print(p)
    if problems:
        print(f"{len(problems)} protocol problem(s)")
        return 1
    frozen = [n for n, (e, _) in proto.versions.items() if e.get("status") == "frozen"]
    tuning, holdout = proto.prompt_sets(proto.latest())
    he = load(proto.dir / "human-evidence.json")
    print(f"protocol clean ({len(proto.versions)} version(s), frozen {frozen}, {len(tuning['prompts'])} tuning + "
          f"{len(holdout['prompts'])} holdout prompts, human evidence {he.get('status')})")
    return 0


def cmd_freeze(root: Path, version: int, by: str) -> int:
    proto = Protocol(root)
    if version not in proto.versions:
        print(f"REFUSED version {version} not in index")
        return 1
    entry, _ = proto.versions[version]
    if entry.get("status") == "frozen":
        print(f"REFUSED version {version} already frozen; create a new version")
        return 1
    problems = run_check(proto)
    if problems:
        for p in problems:
            print(p)
        print(f"REFUSED version {version} fails check")
        return 1
    idx_path = proto.dir / "index.json"
    idx = load(idx_path)
    for v in idx["versions"]:
        if v["version"] == version:
            v.update(status="frozen", sha256=sha_file(proto.dir / v["file"]),
                     frozen_utc=datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"), frozen_by=by)
    idx_path.write_text(json.dumps(idx, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(f"frozen version {version}")
    return 0


def cmd_manifest(root: Path, path: Path) -> int:
    proto = Protocol(root)
    m = load(path)
    problems = []
    if m.get("schema") != "midigenesis.repro-manifest":
        problems.append("MANIFEST schema must be midigenesis.repro-manifest")
    for f in ["source_revision", "preregistration_version", "arm", "prompt_id", "seed", "engine_versions",
              "metric_registry_version", "outputs"]:
        if f not in m:
            problems.append(f"MANIFEST {f} missing")
    if "source_revision" in m and not HEX40.match(str(m["source_revision"])):
        problems.append("MANIFEST source_revision must be a 40-hex commit id")
    pv = m.get("preregistration_version")
    entry = proto.versions.get(pv)
    if "preregistration_version" in m and (not entry or entry[0].get("status") != "frozen"):
        problems.append(f"MANIFEST preregistration_version {pv} is not a frozen version")
    if entry and "arm" in m and m["arm"] not in {a.get("id") for a in entry[1].get("arms", [])}:
        problems.append(f"MANIFEST arm {m['arm']} not defined in v{pv}")
    elif not entry and "arm" in m:
        problems.append(f"MANIFEST arm {m['arm']} cannot be resolved without a frozen version")
    if "prompt_id" in m:
        tuning, holdout = proto.prompt_sets(proto.latest())
        if m["prompt_id"] not in {p["id"] for p in tuning["prompts"] + holdout["prompts"]}:
            problems.append(f"MANIFEST prompt_id {m['prompt_id']} unknown")
    if "seed" in m and (not isinstance(m["seed"], int) or isinstance(m["seed"], bool)):
        problems.append("MANIFEST seed must be an integer")
    if "engine_versions" in m and (not isinstance(m["engine_versions"], dict) or not m["engine_versions"]):
        problems.append("MANIFEST engine_versions must be a non-empty object")
    for i, o in enumerate(m.get("outputs", []) or []):
        if not o.get("path") or not HEX64.match(str(o.get("sha256", ""))):
            problems.append(f"MANIFEST outputs[{i}] needs path and a 64-hex sha256")
    for p in problems:
        print(p)
    if problems:
        return 1
    print(f"manifest valid ({path.name})")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("check", "freeze", "manifest"):
        sp = sub.add_parser(name)
        sp.add_argument("--root")
        if name == "freeze":
            sp.add_argument("version", type=int)
            sp.add_argument("--by", default="unspecified")
        if name == "manifest":
            sp.add_argument("file")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else REPO
    try:
        if a.cmd == "check":
            return cmd_check(root)
        if a.cmd == "freeze":
            return cmd_freeze(root, a.version, a.by)
        return cmd_manifest(root, Path(a.file))
    except ProtocolError as e:
        print(f"error: {e}")
        return 2
    except (KeyError, TypeError) as e:
        print(f"error: malformed protocol data: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main())
