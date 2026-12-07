# Equivalence log: `studio mgl ablate` and `studio plan set` (MG-918)

Research equivalence-checklist section 1 (D/S/P inputs only), condition 9 and Track C byte identity. The Python is
unchanged in this branch; the oracle script below imported scripts/experiments/e02/analysis.py and e03/analysis.py
once (2026-12-07, Python 3.12.10, `python -I`) and its output is committed as
tests/fixtures/r7/plan/expected/oracle.json (texts and sha256). CTest never runs Python.

## Inputs by class

| class | inputs |
|---|---|
| D | tests/fixtures/mgl/compile/reference.mgl, harmony/mixed_meter.mgl, harmony/pickup_compound.mgl, arrangement/five_minute.mgl, format/extended.canonical.mgl (plan text only; never compiled by these commands) |
| S | tests/fixtures/r7/plan/s1_themes.mgl (THEME in IN blocks, FOLLOW HARMONY, REGISTER, drums_ PARAM velocity, DENSITY before/after IN, ramp ENERGY, multi-line track), s2_crlf.mgl (CRLF, non-ASCII comment), s3_nosection.mgl, s4_rounding.mgl (flat `:.2f` tie 0.125, looped 5/2 half-to-even) |
| P | tests/fixtures/r7/plan/p1_zero_bars.mgl (0-bar looped pick), p2_bad_energy.mgl (ENERGY 0.5.5) |

No genre fixture (registered E01/E02/E04/E07 inputs), R6-004 song, recorded plan, holdout or backup is used.

## Oracle script (scratch, run once)

```python
"""MG-918 oracle run (scratch, not committed): E02 ablation texts and E03 edit_plan texts on D/S/P plans."""
import hashlib, importlib.util, json, sys
from pathlib import Path
root = Path(sys.argv[1])
sys.path.insert(0, str(root / "scripts/experiments"))
def load(name, rel):
    spec = importlib.util.spec_from_file_location(name, root / rel)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m
e02 = load("e02", "scripts/experiments/e02/analysis.py")
e03 = load("e03", "scripts/experiments/e03/analysis.py")
PLANS = {"D": ["tests/fixtures/mgl/compile/reference.mgl", "tests/fixtures/mgl/harmony/mixed_meter.mgl",
               "tests/fixtures/mgl/harmony/pickup_compound.mgl", "tests/fixtures/mgl/arrangement/five_minute.mgl",
               "tests/fixtures/mgl/format/extended.canonical.mgl"],
         "S": ["tests/fixtures/r7/plan/s1_themes.mgl", "tests/fixtures/r7/plan/s2_crlf.mgl", "tests/fixtures/r7/plan/s3_nosection.mgl", "tests/fixtures/r7/plan/s4_rounding.mgl"],
         "P": ["tests/fixtures/r7/plan/p1_zero_bars.mgl", "tests/fixtures/r7/plan/p2_bad_energy.mgl"]}
KINDS = {"full": "full", "flat": "flat", "looped": "looped", "no-theme": "theme", "no-register": "register"}
sh = lambda t: hashlib.sha256(t.encode("utf-8")).hexdigest()
out = {"plans": [], "ablate": [], "plan_set": []}
for cls, files in PLANS.items():
    for rel in files:
        text = (root / rel).read_text(encoding="utf-8")
        out["plans"].append({"class": cls, "file": rel, "sha256": hashlib.sha256((root / rel).read_bytes()).hexdigest()})
        stmts = e02.statements(text)
        for kind, arm in KINDS.items():
            row = {"file": rel, "kind": kind}
            count = lambda ss: sum(1 for x in ss if e02.SECTION.fullmatch(x))
            try:
                before = count(stmts)
                new = e02.REWRITES[arm](stmts)
                if arm != "full" and new == stmts:
                    row.update(status="not_applicable", sha256=None, text=None)
                else:
                    t = "\n".join(new) + "\n"
                    row.update(status="ablated", sha256=sh(t), text=t)
                row["sections_before"] = before
                row["sections_after"] = count(new)
            except Exception as exc:  # the C++ command refuses these with a validation error
                row.update(status="error", error=type(exc).__name__)
            out["ablate"].append(row)
        if cls == "P":
            continue
        for param, levels in e03.PARAMS.items():
            for v in levels:
                t, probe = e03.edit_plan(text, param, v)
                out["plan_set"].append({"file": rel, "param": param, "value": repr(v), "energy": None, "sha256": sh(t), "probe": probe})
        for tv in e03.CROSS:
            for ev in e03.CROSS:
                t, probe = e03.edit_plan(text, "tension", tv, energy=ev)
                out["plan_set"].append({"file": rel, "param": "tension", "value": repr(tv), "energy": repr(ev), "sha256": sh(t), "probe": probe})
out["format_g"] = {repr(x): e03.num(x) for x in (0.0, 1.0, 0.3, 0.375, 1.5, 1e-05, 123456789.0, 0.1 + 0.2, 2.5e-7, 100000.0, 1000000.0)}
out["format_2f"] = {repr(x): f"{x:.2f}" for x in (0.125, 0.375, 0.005, 0.015, 0.625, 2 / 3, 0.545)}
print(json.dumps(out, indent=1, sort_keys=True))
```

## Verdicts

| check | cases | verdict |
|---|---|---|
| ablate status (ablated / not_applicable = E02 not_ablatable), section counts, text bytes | 11 plans x 5 kinds = 55 (35 ablated, 15 not applicable, 5 refusals where E02 raised: ramp or non-number ENERGY in flat/looped, 0-bar looped pick) | identical (core.r7_mgl_ablate, cli.r7_mgl_ablate on both hosts) |
| plan set text with --probe vs edit_plan text; probe_track vs edit_plan flag | 9 D/S plans x (5 params x 11 levels + 9 TENSION x ENERGY) = 576, 165 of them with a probe track | identical (core.r7_plan_set; cli.r7_plan_set on the core host for all, ws host for the first plan) |
| plan set without --probe | the probe text minus its last line, or the same text | as specified |
| `:g` formatting | 11 values incl. 1e-05, 1e+06, 1.23457e+08 | identical |

## Known differences

- Names: kinds no-theme / no-register (E02 theme / register); status not_applicable (E02 not_ablatable).
- E02 raised ValueError or ZeroDivisionError on a ramp or non-number ENERGY in flat/looped and on a 0-bar looped
  pick; the command refuses with a validation error (exit 5) and writes nothing.
- The probe track is opt-in (`--probe`); MG-938 passes it.
- E03 wrote edit_plan's text with `write_text` (CRLF on Windows); the command writes LF. Equivalence is on the text
  edit_plan returns; MG-938 decides whether the stored plan bytes matter.
- Patterns match ASCII whitespace and word characters (Python `re` on str also matches Unicode ones); every input
  here, including the non-ASCII comment of s2, gives identical text.

## Condition 9

tests/fixtures/r7/plan/real/outputs.json holds 12 results of the real studio on development plans (all five kinds,
four params with --probe, the interaction arm and --section); cli.r7_mgl_ablate and cli.r7_plan_set regenerate them
(R1) and fail when a key MG-930 or MG-938 reads (status, kind, sections_before, sections_after, out, sha256;
probe_track, changed, out, sha256) is missing (K1).

## Path-map row proposals

| old path | new command | tests |
|---|---|---|
| scripts/experiments/e02/analysis.py statements, clauses, track, sections, flat, looped, no_theme, no_register, REWRITES and the plan write of the ablation step | `studio mgl ablate --kind full|flat|looped|no-theme|no-register` | core.r7_mgl_ablate, cli.r7_mgl_ablate |
| scripts/experiments/e03/analysis.py num, set_section_item, first_item, edit_plan, SWING_PROBE, DRUM_PROBE | `studio plan set --param ... --value ... [--energy] --probe` | core.r7_plan_set, cli.r7_plan_set |
