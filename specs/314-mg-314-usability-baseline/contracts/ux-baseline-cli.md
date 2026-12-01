# Contract: ux_baseline tool and scripts/ux_baseline.py

## ux_baseline (C++ tool)

```text
ux_baseline --plan PLAN.mgl [--runs N] [--json OUT.json] [--only J1/novice]
```

- Requires the `offscreen` platform (`QT_QPA_PLATFORM=offscreen`); otherwise exit 2 with `ERROR not offscreen`.
- Writes raw JSON (data-model.md) to OUT or stdout.
- Exit codes: 0 all plans completed or not_possible and all probes ran; 1 any script_error, network object
  found, count instability across runs, or path leak in output; 2 usage / platform.

## scripts/ux_baseline.py

```text
python -I scripts/ux_baseline.py write  --tool PATH --plan PLAN [--runs 10]
python -I scripts/ux_baseline.py check  --tool PATH --plan PLAN [--runs 3] [--json J] [--md M]
python -I scripts/ux_baseline.py verify [--json J] [--md M]     # offline: no tool run (used by negative tests)
python -I scripts/ux_baseline.py render [--json J]
```

- `check` success line: `usability baseline: 12 plans, 5 probes, N runs, 0 defects` (exit 0).
- Failure lines start with `DEFECT ` and name the plan/step/field; exit 1.
- `verify` runs every check that does not need the tool (label, freshness, inventory refs, MG-303 agreement,
  leaks, stored timing ceilings).
