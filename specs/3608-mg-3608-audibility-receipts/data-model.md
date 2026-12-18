# Data Model: Audibility receipts (MG-3608)

The field lists are in [contracts/audibility.md](contracts/audibility.md); this file records relations and states.

- **Cell** (`mg.audibility.cell/1`): identity = sha256 of canonical JSON; one per (template, title mix, track, key,
  trigger, velocity, gate, controller context, keyswitch). Synthetic probes allowed.
- **Cell list** (`mg.audibility.cells/1`): duplicates collapse; written by `check --cells` or `probe-cells`.
- **Setup** (`mg.audibility.setup/1`): template, title, mix sha, per-lane shift and keyswitches; maps written key to trigger.
- **Permit** (`mg.audibility.permit/1`): operator-minted; binds cell list sha, count, template sha; expires within 2 h.
- **Plan** (`mg.audibility.plan/1`) and jobs: one job folder per cell id in the working root.
- **Measurement** (`mg.audibility.measurement/1`): written by the REAPER script, beside `probe.wav` and `fx-state.tsv`;
  or `recorded` evidence for historical readings.
- **Rule** (`mg.audibility.rule/2`): thresholds and window parameters.
- **Receipt** (`mg.audibility.receipt/1`, schema_version 2): cell, setup, pins, source, levels, verdict, reasons.

Verdict states: `pass` | `fail` | `unavailable` (any unmeasurable condition). Check outcome per note: `proven` (a passing
`wav` receipt of the exact cell, no contrary receipt) or `refused` (with reason); candidate outcome `ok` only when every
new low note is proven.
