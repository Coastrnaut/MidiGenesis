# Contract: `mg_evidence reproduce label` version 2 (MG-2940)

Usage unchanged: `--leg LEG.json [--track TRACK.json] --protocol PROTOCOL.tsv --out RECORD.json [--claim-origin LABEL] [--root DIR]`.

- Input schema `mg.reproduce_leg_input/1` → record `mg.reproduce_leg/1`, byte-identical to MG-1162.
- Input schema `mg.reproduce_leg_input/2` → record `mg.reproduce_leg/2` (data-model.md).
- Protocol header `leg_id<TAB>allowed_origins` or `leg_id<TAB>allowed_origins<TAB>tolerance`; any other header exit 7.
- New refusals (exit 7, code `evidence.refused.leg` unless stated): v2 input without engine_version, model_version or
  regeneration_seed; v2 input not run without not_run_reason; v2 input with a two-column protocol
  (`evidence.refused.protocol`).
- Stdout: first line unchanged (`reproduce label: <id> origin=... outcome=... conflict=...`); a v2 record adds
  `reproduce label: explanation: <sentence>`.
- Schema: `evidence-reproduce-leg-v2.schema.json` in tools/evidence/record-schemas.json.
