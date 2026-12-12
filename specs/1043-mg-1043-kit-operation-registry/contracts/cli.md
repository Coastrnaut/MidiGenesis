# CLI contract: mg_evidence kit (MG-1043)

Envelope `mg.evidence.cli/1`; exits 0, 2 usage, 3 io, 5 validation, 7 refused. Every command accepts
`--trace-opens FILE` (MG-1042).

- `kit operations --out FILE` → `mg.kit.operations/1` (sorted by id, version).
- `kit plan --definition FILE --operations FILE --brief-sets FILE --briefs FILE --master-seed N --out FILE` →
  `mg.kit.plan/1`. Refusals: MG-1042 codes, `brief_set_hash`, `range`.
- `kit run --plan FILE --run-dir DIR [--environment FILE] [--studio EXE] [--resume]` → `mg.kit.result/1` (also
  written to `DIR/result.json`). Refusals before any operation: `plan_tampered` (7), `authorization_missing` (7),
  `operation_unknown` (5), `run_dir_not_empty` (7); environment mismatch is not a refusal: exit 0, every attempt
  `not_run`, status `not_run`.
- `kit parity --kit FILE --old FILE --approved FILE` → pass/fail list of differences (exit 5 on an unapproved one,
  code `evidence.kit.parity`).
- `kit overhead --kit FILE --old FILE` → counts side by side; exit 5 (`evidence.kit.evidence_fewer`) if the kit has
  fewer attempts, artifacts or checks.

`mg.kit.order/1` (normative): s = master_seed XOR (brief_index * 0x9E3779B97F4A7C15) mod 2^64; next(): s += 0x9E3779B97F4A7C15;
z = s; z = (z XOR (z >> 30)) * 0xBF58476D1CE4E5B9; z = (z XOR (z >> 27)) * 0x94D049BB133111EB; return z XOR (z >> 31).
Order: list arms in definition order, for i from n-1 down to 1: j = next() mod (i+1), swap(i, j). Brief seed for
definition seed d: one more next() XOR d.
