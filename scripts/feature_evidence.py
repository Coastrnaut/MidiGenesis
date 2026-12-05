#!/usr/bin/env python3
"""Generate docs/lab/engineering/reports/feature-evidence.md from ledger/ledger.json (MG-126). Standard library only.

Usage:
  python scripts/feature_evidence.py            write docs/lab/engineering/reports/feature-evidence.md
  python scripts/feature_evidence.py --check    exit 1 if the file is out of date
  python scripts/feature_evidence.py --stdout   print instead of writing

The table lists every MG ID with its ledger state, the CTest names/patterns its gate checks ran, links to the
test sources and gate evidence manifests, and the state of any real-validation sub-gate. Nothing is inferred:
every cell comes from the ledger or from a file that exists in the repository.
"""
from __future__ import annotations

import argparse
import collections
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
LEDGER = ROOT / "ledger" / "ledger.json"
OUT = ROOT / "docs" / "lab" / "engineering" / "reports" / "feature-evidence.md"
LINK_PREFIX = "../../../../"  # from docs/lab/engineering/reports/ to the repository root
TEST_DIRS = ("tests/unit", "tests/qt", "tests/gui", "tests/oracles", "tests/scripts", "tests/cmake")


def cell(text: str) -> str:
    return " ".join(str(text).replace("|", "\\|").split())


def link(path: str, label: str | None = None) -> str:
    return f"[{cell(label or path)}]({LINK_PREFIX}{path})"


def test_tokens(feature: dict) -> list[str]:
    seen: list[str] = []
    for check in feature.get("checks", []):
        pattern = check.get("tests")
        if not pattern:
            continue
        for tok in re.split(r"[|,]", pattern):
            tok = tok.replace("\\.", ".").strip()
            if tok.endswith("."):
                tok += "*"
            if tok and tok not in seen:
                seen.append(tok)
    return seen


def _script_tests() -> dict[str, str]:
    """Maps CTest names whose command runs a script under tests/ to that script (from tests/CMakeLists.txt and the
    per-area lists tests/<area>/CMakeLists.txt it includes, MG-652; paths stay relative to tests/)."""
    lists = [ROOT / "tests" / "CMakeLists.txt", *sorted((ROOT / "tests").glob("*/CMakeLists.txt"))]
    text = "\n".join(p.read_text(encoding="utf-8") for p in lists)
    pat = re.compile(r'add_test\(NAME\s+(\S+)[^\n]*?"\$\{CMAKE_CURRENT_SOURCE_DIR\}/([^"]+\.(?:py|cmake))"')
    return {m.group(1): "tests/" + m.group(2) for m in pat.finditer(text)}


SCRIPT_TESTS = _script_tests()


def test_source(token: str) -> str | None:
    if token in SCRIPT_TESTS:
        return SCRIPT_TESTS[token]
    if token.startswith(("cli.", "studio.", "governance.", "policy.")):
        return "tests/CMakeLists.txt"
    if token == "package":
        # MG-856 (R6-281): the package check is cmake/check_package.cmake (formerly scripts/check_package.py).
        for cand in ("cmake/check_package.cmake", "scripts/check_package.py"):
            if (ROOT / cand).exists():
                return cand
        return None
    for d in TEST_DIRS:
        for ext in (".cpp", ".py", ".cmake"):
            cand = f"{d}/{token}{ext}"
            if (ROOT / cand).exists():
                return cand
    return None


def tests_cell(feature: dict) -> str:
    parts = []
    for tok in test_tokens(feature):
        src = test_source(tok)
        name = f"`{tok}`"
        parts.append(f"{name} ({link(src, pathlib.PurePosixPath(src).name)})" if src else name)
    if not parts and feature.get("checks"):
        return "full CTest suite (see manifest)"
    return "<br>".join(parts) if parts else "-"


def notes_cell(feature: dict, limit: int = 220) -> str:
    text = cell(" ".join(str(n) for n in feature.get("notes") or []))
    if feature.get("divergence"):
        text = (text + " Divergence: " + cell(feature["divergence"])).strip()
    if len(text) > limit:
        text = text[: limit - 3].rstrip() + "..."
    return text or "-"


EVIDENCE_PREFIXES = (".autonomy/evidence/", "out/evidence/")  # gate evidence: local only, never linked


def evidence_cell(feature: dict) -> str:
    paths = [p for p in feature.get("evidence", []) if p]
    out = []
    for p in paths:
        rel = p.replace("\\", "/")
        label = "/".join(rel.split("/")[-3:-1]) if rel.endswith("manifest.json") else rel.split("/")[-1]
        if rel.startswith(EVIDENCE_PREFIXES):
            out.append(f"`{cell(label)}` (local)")  # independent of what this checkout holds under out/evidence/
            continue
        out.append(link(rel, label) if (ROOT / rel).exists() else f"`{cell(rel)}` (missing)")
    return "<br>".join(out) if out else "-"


def real_cell(feature: dict) -> str:
    rv = feature.get("real_validation") or {}
    state = rv.get("state", "not_applicable")
    if state == "not_applicable":
        return "n/a"
    bits = [f"**{state}**"]
    if rv.get("scope"):
        bits.append(cell(rv["scope"]))
    if rv.get("note"):
        bits.append(cell(rv["note"]))
    for ev in rv.get("evidence") or []:
        path = ev.get("path") if isinstance(ev, dict) else ev
        if path:
            rel = path.replace("\\", "/")
            bits.append(f"evidence `{cell(rel.split('/')[-1])}` (local)" if rel.startswith(EVIDENCE_PREFIXES)
                        else link(rel, "evidence"))
    return ": ".join(bits[:2]) + (" - " + " ".join(bits[2:]) if len(bits) > 2 else "")


def state_cell(feature: dict) -> str:
    state = feature["state"]
    if state in ("blocked", "failed") and feature.get("blocker"):
        return f"**{state}**: {cell(feature['blocker'])}"
    if state == "pending":
        return "pending"
    return state


def round_bounds(ledger: dict) -> list[tuple[int, int, int]]:
    """(round, first, last) from the ledger's round blocks: round N covers baseline_count+1..baseline_count+new_count;
    round 1 is everything before the first block."""
    blocks = sorted((int(k[5:]), b) for k, b in ledger.items() if re.fullmatch(r"round\d+", k) and isinstance(b, dict))
    out = []
    for k, (n, b) in enumerate(blocks):
        if not out and n > 1:
            out.append((1, 1, b["baseline_count"]))
        # MG-612: a round ends where the next round's baseline starts (Round 4 includes its owner amendment MG-611)
        hi = blocks[k + 1][1]["baseline_count"] if k + 1 < len(blocks) else b["baseline_count"] + b["new_count"]
        out.append((n, b["baseline_count"] + 1, hi))
    return out


def rounds_table(ledger: dict) -> list[str]:
    """MG-582: per-round counts, shown once the ledger declares Round 4 (the Round 3 index stays byte-identical)."""
    if "round4" not in ledger:
        return []
    lines = ["", "| Round | IDs | Records | Passed | States |", "|---|---|---:|---:|---|"]
    for n, lo, hi in round_bounds(ledger):
        members = [f for f in ledger["features"] if lo <= int(f["id"][3:]) <= hi]
        st = collections.Counter(f["state"] for f in members)
        lines.append(f"| {n} | MG-{lo:03d}..MG-{hi:03d} | {len(members)} | {st.get('pass', 0)} | "
                     + ", ".join(f"{k} {v}" for k, v in sorted(st.items())) + " |")
    return lines


def render(ledger: dict) -> str:
    features = ledger["features"]
    states = collections.Counter(f["state"] for f in features)
    reals = collections.Counter((f.get("real_validation") or {}).get("state", "not_applicable") for f in features)
    lines = [
        "# Feature evidence",
        "",
        "Generated by `python scripts/feature_evidence.py` from [`ledger/ledger.json`](../../../../ledger/ledger.json);"
        " do not edit by hand. Regenerate after every ledger update (`--check` fails when this file is stale).",
        "",
        f"Ledger updated {ledger.get('updated_utc', 'unknown')}; current feature {ledger.get('current', '-')}.",
        "",
        "- **State** is the ledger gate state. `pass` means native Windows build and the listed CTest checks"
        " exited 0 with hashed logs (enforced by `python scripts/ledger.py validate`).",
        "- **Tests** are the CTest names or `-R` patterns the gate ran; run one with"
        " `ctest --preset windows-msvc-release -R <name>`.",
        "- **Ledger notes** are the gate's own notes (truncated); the full text is in the ledger.",
        "- **Evidence** names the gate run (feature/run id). Its manifest and logs are local only (out/evidence/, never"
        " committed); the ledger keeps each check's command, exit code and log SHA-256.",
        "- **Real validation** is a separate sub-gate for claims that need real hardware, real models, a DAW or"
        " a human. A feature can pass its automated gate while this stays pending or blocked; such claims are"
        " not made anywhere in the docs.",
        "",
        "| Summary | Count |",
        "|---|---|",
    ]
    for key in ("pass", "pending", "blocked", "failed"):
        if states.get(key):
            lines.append(f"| features {key} | {states[key]} |")
    for key in ("pass", "pending", "blocked"):
        if reals.get(key):
            lines.append(f"| real-validation sub-gates {key} | {reals[key]} |")
    lines += rounds_table(ledger)
    lines += ["", "| ID | Feature | State | Tests | Evidence | Real validation | Ledger notes |", "|---|---|---|---|---|---|---|"]
    for f in features:
        spec = f.get("spec_path")
        name = cell(f["name"])
        if spec and (ROOT / spec).exists():
            name = link(spec, f["name"])
        lines.append(f"| {f['id']} | {name} | {state_cell(f)} | {tests_cell(f)} | {evidence_cell(f)} | {real_cell(f)} | {notes_cell(f)} |")
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--stdout", action="store_true")
    args = ap.parse_args()
    text = render(json.loads(LEDGER.read_text(encoding="utf-8")))
    if args.stdout:
        sys.stdout.write(text)
        return 0
    if args.check:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != text:
            print(f"{OUT.relative_to(ROOT)} is out of date; run python scripts/feature_evidence.py", file=sys.stderr)
            return 1
        return 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)} ({len(text.splitlines())} lines)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
