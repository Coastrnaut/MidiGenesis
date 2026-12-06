# Contract: MG-727 checks

## core.r6_mgl_version_corpus
`mg_core_tests r6_mgl_versions corpus <tests/r6/mgl/versions>`; prints `r6_mgl_version_corpus: OK entries=N
revisions=1..R planted=P` and exits 0; each mismatch prints `MISMATCH <id> <field>: recorded <a> current <b>`.
Planted (in memory): changed smf_sha256, changed migrations, changed refusal code, changed file bytes, missing current
revision -> each detected.

## core.r6_mgl_migration_registry
`mg_core_tests r6_mgl_versions registry <dir> <docs/mgl/grammar/versioning.md>`; prints
`r6_mgl_migration_registry: OK steps=S migrated=M planted=P`. Checks chain 0..kMglVersion, unique names, names in the
contract document, every migrated entry's applied steps = recorded, count = version distance, notes recorded.
Planted: silent migrated entry, registry gap (mgl.migrate.no_path), newer version (mgl.migrate.newer_version).

## governance.r6_mgl_grammar_diff
`mg_repo_check mgl-grammar-diff [--manifest P] [--grammar P]` -> `mgl grammar diff: OK revisions=R structural=0
editorial=E`; defects as `DEFECT <file>:<line> <text>`. `mg_repo_check mgl-grammar-diff --old A --new B` prints
`<class> <where>: <what>` per change and `classification: <none|editorial|additive|breaking>`.
Self-test cases (run by governance.r6_repo_check_helpers and `--self-test`): removed enum value -> breaking, added
production -> additive, note change -> editorial, structural change without bump -> defect, missing snapshot ->
defect, wrong recorded classification -> defect.
