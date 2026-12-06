# Research: MG-750

## R1 Which codes (ranking)

- Decision: 14 codes. Taxonomy order first (docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md, occurrences):
  `mgl.sem.duplicate_name` (7), `mgl.sem.unknown_engine` (1), `mgl.sem.unknown_param` (1),
  `mgl.arr.unknown_instrument` (1); then the scope's examples and the MG-735 registry codes of the same families:
  `mgl.sem.unknown_reference`, `mgl.parse.unclosed_block`, `mgl.sem.param_range`, `mgl.sem.range`,
  `mgl.arr.channel_conflict`, `mgl.sem.unknown_role`, `mgl.sem.unknown_scale`, `mgl.parse.missing_header`,
  `mgl.parse.duplicate_statement`, `mgl.parse.bad_enum`.
- Rationale: the taxonomy saw only 10 codes in 2871 records; the rest are not mechanically fixable
  (`mgl.parse.unexpected_token` 3, `mgl.parse.expected` 1, `mgl.arr.too_many_tracks` 1, `mgl.compile.engine_failed`
  1, `mgl.patch.overlap` 1) or are lint findings (`lint.range.role_gate` 2).
- Alternatives: rank purely by the census (every code is seeded 25 times there, so it gives no frequency).

## R2 Where fixes are computed

- Decision: after validation, from the diagnostic and the text (post-hoc fixer).
- Rationale: no emitter changes, so codes, messages, hints and order stay byte-identical (FR-005); one place to test.
- Alternatives: emit fixes at each `sink.error` site (dozens of sites, AST locations are statement-level, so the
  span still has to be found in the text).

## R3 Suggestion source

- Decision: reuse the diagnostic's own "did you mean X?" hint where it exists, else `nearestName` over the list the
  hint names or the role names.
- Rationale: fix and hint can never disagree; one distance rule in the product.

## R4 Seeded set

- Decision: structural codes from MG-735 seeds (25 variants each); nearest-name codes from deterministic misspellings
  of real names (at least 20 per code).
- Rationale: MG-735 seeds for nearest-name codes include words with no near candidate (`kazoo`, `no_such_engine`),
  which correctly get no fix and would measure the seed choice, not the fixer; FR-004 counts seeded instances that
  should be fixable. Both sets are reported.
