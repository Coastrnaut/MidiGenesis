# Data model: MG-874

## Change-log entry
`{id C1..C13, source (finding and feature), section V1..V13, fixtures [ids], implementation (pending | n/a)}`.

## Label version 2 (`mg.theory.fixture_label/2`)
Version 1 label fields plus `definitions_version: 2`, `base_label_sha256`, optional `case_v2`, `changes` [C ids applied], `base_files` (version 1 notes, SMF and MGL paths; `files` names the
version 2 notes only); new passages add `scored_rules`;
`definitions_sha256` (top level and per finding) = version 2 sha256. Invariant: `expected` rules and `expected_absent`
disjoint; worked examples and hard negatives have at least one of them non-empty.

## Notes version 2
Unchanged schema `mg.theory.notes/1` (same format as version 1, readable by every existing loader).

## Manifest version 2 (`mg.theory.fixture_manifest/2`)
`{schema, definitions {v1 {path, sha256}, v2 {path, sha256}}, base_manifest_sha256, files {path: sha256}, set_sha256,
generator {path, action}, counts {labels, notes, relabelled, notes_corrected, new_passages}}`.
