"""MG-820 helpers for the claim-table tests: a planted root (synthetic experiments file, result files, inventory, the
repository's frozen claim-table rules and a frozen.json with their hash), a runner for `evidence.py claims ...`, an
independent reference Holm and the shared rule scenario."""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
SCRIPTS = REPO / "scripts" / "experiments"
EVIDENCE = SCRIPTS / "evidence.py"
RULES = "docs/lab/engineering/rounds/round6/claim-table-rules.md"
RESULTS = "docs/lab/engineering/rounds/round6/results"
sys.path.insert(0, str(SCRIPTS))
import freeze  # noqa: E402

RULE = "holm_p < 0.05 and hl_shift(a - b) > 0"
# synthetic inventory: claims C01 (R1-R4) and C02 (R1-R2), column (e) the gap type
INVENTORY = {"C01": ["both", "experiment-missing", "software-missing", "both"], "C02": ["none", "literature-only"]}


def ref_holm(ps):
    """Reference Holm step-down (Holm 1979), written independently of stats.holm."""
    m = len(ps)
    order = sorted(range(m), key=lambda i: (ps[i], i))
    adj, best = [0.0] * m, 0.0
    for rank, i in enumerate(order):
        best = max(best, min(1.0, (m - rank) * ps[i]))
        adj[i] = best
    return adj


def plant(root: Path, specs, results, rules_text=None):
    """specs: (n, weight, family or 'none', moves list, rule or None); results: {n: (outcome, p_raw or None, extra)}."""
    exp = root / freeze.EXPERIMENTS
    exp.parent.mkdir(parents=True, exist_ok=True)
    blocks = []
    for n, weight, family, moves, rule in specs:
        lines = [f"## E{n:02d}", "", f"**Planted entry {n}**", "", f"- **Evidence weight**: {weight}",
                 f"- **Claim family (Holm)**: {family}", f"- **Claim reasons it may move**: {', '.join(moves) or 'none'}"]
        if rule:
            lines.append(f"- **Support predicate**: {rule}")
        blocks.append("\n".join(lines))
    exp.write_text("# Experiments\n\n" + "\n\n".join(blocks) + "\n", encoding="utf-8", newline="\n")
    inv = ["# Inventory", ""]
    for claim, types in INVENTORY.items():
        inv += [f"### {claim} - Planted claim {claim}", "", "| Reason | (a) | (b) | (c) | (d) | (e) Type | (f) |",
                "|---|---|---|---|---|---|---|"]
        inv += [f"| R{i} | says | does `a\\|b` | gap | open | {t} | - |" for i, t in enumerate(types, 1)]
        inv.append("")
    (root / "docs/lab/round6/inventory.md").write_text("\n".join(inv), encoding="utf-8", newline="\n")
    rules = root / RULES
    rules.parent.mkdir(parents=True, exist_ok=True)
    rules.write_bytes((rules_text or freeze.read_text_lf(REPO / RULES)).encode("utf-8"))
    freeze_rules(root)
    entries, _ = freeze.load(root)
    for n, (outcome, p, extra) in results.items():
        e = entries[f"E{n:02d}"]
        folder = root / RESULTS / f"E-{e.number}"
        folder.mkdir(parents=True, exist_ok=True)
        res = {"entry": e.id, "entry_sha256": e.sha256, "weight": e.weight, "family": e.family, "outcome": outcome,
               "primary": {"p_raw": p}, **(extra or {})}
        (folder / "result.json").write_text(json.dumps(res), encoding="utf-8")
        (folder / "manifest.json").write_text(json.dumps({"outcome": outcome}), encoding="utf-8")
    return root


def freeze_rules(root: Path):
    f = root / "scripts/experiments/frozen.json"
    f.parent.mkdir(parents=True, exist_ok=True)
    f.write_text(json.dumps({"claim_table_rules": {"path": RULES, "sha256": freeze.rules_sha256(root)}}), encoding="utf-8")


def result_hashes(root: Path) -> dict:
    return {p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted((root / RESULTS).rglob("*")) if p.is_file()}


def run(*args):
    r = subprocess.run([sys.executable, "-I", str(EVIDENCE), "claims", *map(str, args)], capture_output=True,
                       text=True, timeout=120)
    try:
        r.doc = json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        r.doc = None
    return r


def write_both(root: Path, out: Path):
    a = run("holm", "--root", root, "--out", out)
    b = run("table", "--root", root, "--out", out)
    if a.returncode or b.returncode:
        raise AssertionError(f"claims failed: {a.stderr}{b.stderr}")
    return json.loads((out / "family-table.json").read_text(encoding="utf-8")), \
        json.loads((out / "claim-table.json").read_text(encoding="utf-8"))


def rules_scenario(root: Path):
    """C01-R1 newly backed, C01-R2 contrary beside a holding support, C01-R3 all null, C01-R4 support failing after
    Holm, C02-R1 not_run only, plus an entry whose moves name C09-R9 (not in the inventory)."""
    specs = [(1, "contrast", "C01-R1", ["C01-R1"], RULE),
             (2, "contrast", "C01-R2", ["C01-R2"], RULE), (3, "contrast", "C01-R2", ["C01-R2"], RULE),
             (4, "contrast", "C01-R3", ["C01-R3"], RULE), (5, "contrast", "C01-R3", ["C01-R3"], RULE),
             (6, "contrast", "C01-R4", ["C01-R4"], RULE), (7, "contrast", "C01-R4", ["C01-R4"], RULE),
             (8, "contrast", "C02-R1", ["C02-R1"], RULE), (9, "contrast", "C02-R1", ["C02-R1"], RULE),
             (10, "census", "none", ["C09-R9"], None)]
    results = {1: ("support", 0.001, None), 2: ("support", 0.001, None), 3: ("contrary", 0.01, None),
               4: ("null", 0.4, None), 5: ("null", 0.7, None), 6: ("support", 0.04, None), 7: ("null", 0.5, None),
               8: ("not_run", None, {"reason": "freeze_mismatch"}),
               9: ("not_estimable", None, {"reason": "no paired units"}), 10: ("support", None, None)}
    return plant(root, specs, results)


def fresh(tmp: Path, name: str) -> Path:
    d = tmp / name
    if d.exists():
        shutil.rmtree(d)
    d.mkdir(parents=True)
    return d


def report(name, fails):
    for f in fails:
        print(f"FAIL {f}")
    if fails:
        print(f"r6_{name}: {len(fails)} failure(s)")
        return 1
    print(f"r6_{name}: OK")
    return 0
