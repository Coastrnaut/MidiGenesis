# Data model: MG-875

## Reference result (`mg.theory.reference_result/1`)
Version 1: unchanged (schema, passage_id, definitions_sha256 v1, profile, findings, not_applicable).
Version 2 adds: `definitions_version` = 2; `definitions_sha256` = 202eeebd...4760 (also in every finding);
`preprocessing` = "pre/1" (only with `--performed`); `diagnostics` (list, only when non-empty): `{"tick", "voices",
"reason": "off_grid"}` entries and findings moved there by RD-V2-7.

## Finding evidence additions (version 2)
- vl.voice_crossing: `persistence_ticks` (int).
- vl.dim_to_perfect_fifth: from, to, intervals_semitones [6, 7] (absolute), motion `similar`.
- any finding on a sep/1 line: `separation: "sep/1"`.
- severity `info` on pop: vl.spacing_upper and vl.voice_crossing on (M, C1); vl.unresolved_leading_tone on M.

## Reference version record (protocol)
version, definitions version and sha256, set hash, change-log rows (id, quoted sentence, rule, files, reason).

## Known label defect / fixture note (test file)
Per definitions version: `{passage id or pattern: text}`; label defects are excluded from scoring and each has an
adjudication row; fixture notes are scored.
