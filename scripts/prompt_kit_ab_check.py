"""MG-625: checks that the 6-brief plan-quality A/B protocol is defined before any benefit is claimed.

Reads specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md and verifies: exactly 6 fixed briefs (B1..B6,
one line each, no artist imitation wording), the two prompt arms (plan.system v1 and v2) for both providers (Claude and
local Qwen), seeds 1-3, a metric table, stop rules, the status "defined, not run", the no-claim statement, no result
rows, and that every pinned prompt hash in the protocol equals the pin in tests/core_standalone/prompt_kit_check.cpp.
`--self-test` applies mutations to an in-memory copy and requires each one to be detected.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROTOCOL = ROOT / "specs" / "625-mg-625-prompt-kit-in-the-product" / "contracts" / "ab-protocol.md"
PINS = ROOT / "tests" / "core_standalone" / "prompt_kit_check.cpp"

FORBIDDEN_CLAIMS = re.compile(r"\b(improves|improved|better plans|outperforms|benefit was shown|proved)\b", re.IGNORECASE)
IMITATION = re.compile(r"in the style of|sounds like|cover of", re.IGNORECASE)


def section(text: str, title: str) -> str:
    m = re.search(r"^## " + re.escape(title) + r"\s*$(.*?)(?=^## |\Z)", text, re.MULTILINE | re.DOTALL)
    return m.group(1) if m else ""


def table_rows(block: str) -> list[list[str]]:
    rows = []
    for line in block.splitlines():
        line = line.strip()
        if not line.startswith("|") or set(line) <= set("|-: "):
            continue
        cells = [c.strip() for c in line.strip("|").split("|")]
        rows.append(cells)
    return rows[1:] if rows else []  # drop the header


def pinned_hashes(source: str) -> dict[tuple[str, int], str]:
    return {(m.group(1), int(m.group(2))): m.group(3) for m in re.finditer(r'\{"([a-z_.]+)", (\d+), "([0-9a-f]{64}|PIN)"\}', source)}


def check(text: str, pins_source: str) -> tuple[list[str], dict]:
    defects: list[str] = []
    stats = {"briefs": 0, "arms": 0, "providers": 0, "seeds": 0, "metrics": 0, "pins": 0}

    if not re.search(r"^\*\*Status\*\*: defined, not run", text, re.MULTILINE):
        defects.append("status line 'defined, not run' missing")

    briefs = [r for r in table_rows(section(text, "Briefs")) if r and re.fullmatch(r"B[1-6]", r[0])]
    ids = [r[0] for r in briefs]
    stats["briefs"] = len(briefs)
    if ids != ["B1", "B2", "B3", "B4", "B5", "B6"]:
        defects.append(f"briefs must be B1..B6 in order, found {ids}")
    for r in briefs:
        if len(r) < 2 or len(r[1]) < 10:
            defects.append(f"brief {r[0]} has no text")
        elif IMITATION.search(r[1]):
            defects.append(f"brief {r[0]} asks for imitation")

    arms = section(text, "Arms")
    arm_hits = [a for a in ("plan.system v1", "plan.system v2") if a in arms]
    stats["arms"] = len(arm_hits)
    if len(arm_hits) != 2:
        defects.append("arms must name plan.system v1 and plan.system v2")
    providers = [p for p in ("Claude", "local Qwen") if p in arms]
    stats["providers"] = len(providers)
    if len(providers) != 2:
        defects.append("arms must cover Claude and local Qwen")

    seeds = section(text, "Seeds")
    seed_hits = [s for s in ("1", "2", "3") if re.search(r"\b" + s + r"\b", seeds)]
    stats["seeds"] = len(seed_hits) if "seed" in seeds.lower() else 0
    if stats["seeds"] != 3:
        defects.append("seeds 1, 2 and 3 must be fixed")

    metrics = [r for r in table_rows(section(text, "Metrics")) if r and r[0]]
    stats["metrics"] = len(metrics)
    if len(metrics) < 8:
        defects.append(f"at least 8 metrics needed, found {len(metrics)}")
    for r in metrics:
        if len(r) < 3 or not r[1] or not r[2]:
            defects.append(f"metric {r[0]} needs a definition and a source")

    if not section(text, "Stop rules").strip():
        defects.append("stop rules missing")
    claims = section(text, "Claims")
    if "No benefit is claimed" not in claims:
        defects.append("the no-claim statement is missing")
    if FORBIDDEN_CLAIMS.search(text):
        defects.append("the protocol states a benefit: " + FORBIDDEN_CLAIMS.search(text).group(0))
    if re.search(r"^## Results", text, re.MULTILINE):
        defects.append("a protocol defined before the run has no results section")

    pins = pinned_hashes(pins_source)
    rows = [r for r in table_rows(section(text, "Pinned prompts")) if len(r) >= 3]
    stats["pins"] = len(rows)
    needed = {("plan.system", 1), ("plan.system", 2), ("plan.repair", 1), ("plan.repair", 2)}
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
    if not needed <= seen:
        defects.append(f"pinned prompts missing: {sorted(needed - seen)}")
    return defects, stats


def self_test(text: str, pins_source: str) -> int:
    mutations = {
        "drop a brief": lambda t: re.sub(r"^\| B6 \|.*\n", "", t, flags=re.MULTILINE),
        "artist imitation": lambda t: t.replace("| B1 | ", "| B1 | in the style of a famous band, ", 1),
        "drop arm v1": lambda t: t.replace("plan.system v1", "plan.system vX"),
        "drop Qwen": lambda t: t.replace("local Qwen", "local model"),
        "drop seed 3": lambda t: section_replace(t, "Seeds", "Seeds 1 and 2 for every compile.\n"),
        "few metrics": lambda t: section_replace(t, "Metrics", "| id | definition | source |\n|---|---|---|\n| m1 | x | y |\n"),
        "no stop rules": lambda t: section_replace(t, "Stop rules", "\n"),
        "no no-claim": lambda t: t.replace("No benefit is claimed", "Benefit pending"),
        "claims benefit": lambda t: t + "\nThe kit improves plan quality.\n",
        "results added": lambda t: t + "\n## Results\n\n| brief | v1 | v2 |\n",
        "status changed": lambda t: t.replace("defined, not run", "run"),
        "hash drift": lambda t: re.sub(r"(\| `?plan\.system`? \| 2 \| `?)([0-9a-f])", lambda m: m.group(1) + ("0" if m.group(2) != "0" else "1"), t, count=1),
    }
    detected = 0
    for name, mutate in mutations.items():
        mutated = mutate(text)
        defects, _ = check(mutated, pins_source)
        if mutated != text and defects:
            detected += 1
        else:
            print(f"self-test: mutation not detected: {name}")
    print(f"self-test: {detected}/{len(mutations)} mutations detected")
    return 0 if detected == len(mutations) else 1


def section_replace(text: str, title: str, body: str) -> str:
    return re.sub(r"(^## " + re.escape(title) + r"\s*$\n)(.*?)(?=^## |\Z)", lambda m: m.group(1) + body + "\n", text, count=1,
                  flags=re.MULTILINE | re.DOTALL)


def main(argv: list[str]) -> int:
    if not PROTOCOL.exists():
        print(f"prompt kit A/B MG-625: protocol missing ({PROTOCOL.relative_to(ROOT).as_posix()})")
        return 1
    text = PROTOCOL.read_text(encoding="utf-8")
    pins_source = PINS.read_text(encoding="utf-8")
    if "--self-test" in argv:
        base_defects, _ = check(text, pins_source)
        if base_defects:
            print("self-test: the real protocol has defects: " + "; ".join(base_defects))
            return 1
        return self_test(text, pins_source)
    defects, s = check(text, pins_source)
    for d in defects:
        print("defect: " + d)
    print(f"prompt kit A/B MG-625: {s['briefs']} briefs, {s['arms']} arms, {s['providers']} providers, {s['seeds']} seeds, "
          f"{s['metrics']} metrics, {s['pins']} pinned prompts, {len(defects)} defects")
    return 0 if not defects else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
