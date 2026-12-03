"""MG-628: checks that the plan-quality A/B of the songwriter guide prompt is defined before any benefit is claimed.

Reads specs/628-mg-628-songwriter-guide-in-role-prompts/contracts/ab-protocol.md and verifies: the status "defined, not
run"; exactly 6 fixed briefs (B1..B6, one line each, no imitation wording); the two arms (plan.system v2 control and
plan.system v3 guide) for both providers (Claude and local Qwen); seeds 1-3; at least 12 metrics with definition and
source, including the guide guards; stop rules; the no-claim statement; no results section and no benefit wording; an
"Owner-capped real runs" section whose every row names a provider, a request count, a cap need and the status "not
approved" (at least one Claude row needing a cap); and that every pinned prompt hash equals the pin in
tests/core_standalone/prompt_kit_check.cpp or tests/core_standalone/songwriter_guide_check.cpp.
`--self-test` applies mutations to an in-memory copy and requires each one to be detected.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROTOCOL = ROOT / "specs" / "628-mg-628-songwriter-guide-in-role-prompts" / "contracts" / "ab-protocol.md"
PIN_FILES = [ROOT / "tests" / "core_standalone" / "prompt_kit_check.cpp", ROOT / "tests" / "core_standalone" / "songwriter_guide_check.cpp"]

FORBIDDEN_CLAIMS = re.compile(r"\b(improves|improved|better plans|outperforms|benefit was shown|proved)\b", re.IGNORECASE)
IMITATION = re.compile(r"in the style of|sounds like|cover of", re.IGNORECASE)
GUIDE_METRICS = {"theme_loop_match", "avoided_engines", "bass_floor", "step_share", "strong_beat_chord_tones", "chorus_peak"}
NEEDED_PINS = {("plan.system", 2), ("plan.system", 3), ("plan.repair", 2), ("songwriter.guide", 1), ("mgl.reference.songwriting", 1),
               ("composed.plan.system", 2), ("composed.plan.system", 3)}


def section(text: str, title: str) -> str:
    m = re.search(r"^## " + re.escape(title) + r"\s*$(.*?)(?=^## |\Z)", text, re.MULTILINE | re.DOTALL)
    return m.group(1) if m else ""


def table_rows(block: str) -> list[list[str]]:
    rows = []
    for line in block.splitlines():
        line = line.strip()
        if not line.startswith("|") or set(line) <= set("|-: "):
            continue
        rows.append([c.strip() for c in line.strip("|").split("|")])
    return rows[1:] if rows else []


def pinned_hashes(sources: list[str]) -> dict[tuple[str, int], str]:
    pins: dict[tuple[str, int], str] = {}
    for source in sources:
        for m in re.finditer(r'\{"([a-z_.]+)", (\d+), "([0-9a-f]{64}|PIN)"\}', source):
            pins[(m.group(1), int(m.group(2)))] = m.group(3)
    return pins


def check(text: str, pin_sources: list[str]) -> tuple[list[str], dict]:
    defects: list[str] = []
    stats = {"briefs": 0, "arms": 0, "providers": 0, "seeds": 0, "metrics": 0, "pins": 0, "capped": 0}

    if not re.search(r"^\*\*Status\*\*: defined, not run", text, re.MULTILINE):
        defects.append("status line 'defined, not run' missing")

    briefs = [r for r in table_rows(section(text, "Briefs")) if r and re.fullmatch(r"B[1-6]", r[0])]
    stats["briefs"] = len(briefs)
    if [r[0] for r in briefs] != ["B1", "B2", "B3", "B4", "B5", "B6"]:
        defects.append(f"briefs must be B1..B6 in order, found {[r[0] for r in briefs]}")
    for r in briefs:
        if len(r) < 2 or len(r[1]) < 10:
            defects.append(f"brief {r[0]} has no text")
        elif IMITATION.search(r[1]):
            defects.append(f"brief {r[0]} asks for imitation")

    arms = section(text, "Arms")
    stats["arms"] = sum(1 for a in ("plan.system v2", "plan.system v3") if a in arms)
    if stats["arms"] != 2:
        defects.append("arms must name plan.system v2 (control) and plan.system v3 (guide)")
    stats["providers"] = sum(1 for p in ("Claude", "local Qwen") if p in arms)
    if stats["providers"] != 2:
        defects.append("arms must cover Claude and local Qwen")

    seeds = section(text, "Seeds")
    hits = [s for s in ("1", "2", "3") if re.search(r"\b" + s + r"\b", seeds)]
    stats["seeds"] = len(hits) if "seed" in seeds.lower() else 0
    if stats["seeds"] != 3:
        defects.append("seeds 1, 2 and 3 must be fixed")

    metrics = [r for r in table_rows(section(text, "Metrics")) if r and r[0]]
    stats["metrics"] = len(metrics)
    if len(metrics) < 12:
        defects.append(f"at least 12 metrics needed, found {len(metrics)}")
    for r in metrics:
        if len(r) < 3 or not r[1] or not r[2]:
            defects.append(f"metric {r[0]} needs a definition and a source")
    missing_guards = GUIDE_METRICS - {r[0] for r in metrics}
    if missing_guards:
        defects.append(f"guide guard metrics missing: {sorted(missing_guards)}")

    if not section(text, "Stop rules").strip():
        defects.append("stop rules missing")
    if "No benefit is claimed" not in section(text, "Claims"):
        defects.append("the no-claim statement is missing")
    claim = FORBIDDEN_CLAIMS.search(text)
    if claim:
        defects.append("the protocol states a benefit: " + claim.group(0))
    if re.search(r"^## Results", text, re.MULTILINE):
        defects.append("a protocol defined before the run has no results section")

    capped_block = section(text, "Owner-capped real runs")
    capped = [r for r in table_rows(capped_block) if r and re.fullmatch(r"R\d+", r[0])]
    stats["capped"] = len(capped)
    if not capped:
        defects.append("owner-capped real runs must be listed in their own section")
    claude_capped = False
    for r in capped:
        if len(r) < 7:
            defects.append(f"capped run {r[0]} needs provider, requests, token bounds, cap and status")
            continue
        if r[6].lower() != "not approved":
            defects.append(f"capped run {r[0]} must stay 'not approved' until the owner approves a cap")
        if r[1] == "Claude" and r[5].lower().startswith("yes"):
            claude_capped = True
    if capped and not claude_capped:
        defects.append("the Claude arm must be listed as needing an owner cap")

    pins = pinned_hashes(pin_sources)
    rows = [r for r in table_rows(section(text, "Pinned prompts")) if len(r) >= 3]
    stats["pins"] = len(rows)
    seen = set()
    for r in rows:
        try:
            key = (r[0].strip("`"), int(r[1]))
        except ValueError:
            defects.append(f"bad pinned prompt row {r}")
            continue
        seen.add(key)
        value = r[2].strip("`")
        if not re.fullmatch(r"[0-9a-f]{64}", value):
            defects.append(f"pinned hash of {key[0]} v{key[1]} is not a SHA-256 hex value")
        elif pins.get(key) != value:
            defects.append(f"pinned hash of {key[0]} v{key[1]} differs from the test pin")
    if not NEEDED_PINS <= seen:
        defects.append(f"pinned prompts missing: {sorted(NEEDED_PINS - seen)}")
    return defects, stats


def self_test(text: str, pin_sources: list[str]) -> int:
    mutations = {
        "drop a brief": lambda t: re.sub(r"^\| B6 \|.*\n", "", t, flags=re.MULTILINE),
        "artist imitation": lambda t: t.replace("| B1 | ", "| B1 | in the style of a famous band, ", 1),
        "drop arm B": lambda t: t.replace("plan.system v3", "plan.system v9"),
        "drop Qwen": lambda t: t.replace("local Qwen", "a local model"),
        "drop seed 3": lambda t: t.replace("Seeds 1, 2 and 3", "Seeds 1 and 2"),
        "drop a guide metric": lambda t: re.sub(r"^\| theme_loop_match \|.*\n", "", t, flags=re.MULTILINE),
        "status run": lambda t: t.replace("**Status**: defined, not run", "**Status**: run"),
        "benefit claim": lambda t: t.replace("## Analysis", "## Analysis\n\nThe guide improves plans.", 1),
        "results section": lambda t: t + "\n## Results\n\n| B1 | 1 |\n",
        "no-claim removed": lambda t: t.replace("No benefit is claimed", "Benefit is expected"),
        "capped section removed": lambda t: t.replace("## Owner-capped real runs", "## Later runs"),
        "capped run approved": lambda t: t.replace("| not approved |", "| approved |", 1),
        "Claude cap need removed": lambda t: re.sub(r"(\| R\d+ \| Claude \|(?:[^|]*\|){3}) yes[^|]*\|", r"\1 no |", t),
        "pin changed": lambda t: re.sub(r"`[0-9a-f]{64}`", "`" + "0" * 64 + "`", t, count=1),
        "pin row removed": lambda t: re.sub(r"^\| songwriter.guide \| 1 \|.*\n", "", t, flags=re.MULTILINE),
        "stop rules removed": lambda t: re.sub(r"## Stop rules\n(.*?)(?=^## )", "## Stop rules\n\n", t, flags=re.MULTILINE | re.DOTALL),
    }
    detected = 0
    for name, mutate in mutations.items():
        mutated = mutate(text)
        defects, _ = check(mutated, pin_sources)
        if mutated != text and defects:
            detected += 1
        else:
            print(f"self-test: mutation not detected: {name}")
    print(f"self-test: {detected}/{len(mutations)} mutations detected")
    return 0 if detected == len(mutations) else 1


def main() -> int:
    text = PROTOCOL.read_text(encoding="utf-8")
    pin_sources = [p.read_text(encoding="utf-8") for p in PIN_FILES]
    if "--self-test" in sys.argv[1:]:
        base, _ = check(text, pin_sources)
        if base:
            print("self-test: the protocol itself has defects: " + "; ".join(base))
            return 1
        return self_test(text, pin_sources)
    defects, s = check(text, pin_sources)
    for d in defects:
        print("defect: " + d)
    print(f"songwriter guide A/B MG-628: {s['briefs']} briefs, {s['arms']} arms, {s['providers']} providers, {s['seeds']} seeds, "
          f"{s['metrics']} metrics, {s['pins']} pinned prompts, {s['capped']} capped runs, {len(defects)} defects")
    return 1 if defects else 0


if __name__ == "__main__":
    sys.exit(main())
