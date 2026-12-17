# Data model: MG-3612 · F05 independent source review

## Review row (review_slice_A.tsv, review_slice_B.tsv)
id, source (file:line; symbol), claim, claim_traced, params_and_units, dependencies, state, seed_policy, complexity,
thread_assumptions, existing_part_adapter, tests, untested_claims, disposition, notes.

Rules: one row per census ID across both slices; disposition in {confirmed, confirmed-with-notes, defect,
claim-overstated}; the review is source-only.

## Second-review row (second_review.tsv)
id, family, first_disposition, second_verdict (agree | partly | disagree | new finding), failure_kind,
reachable_from_registry, checked_source, reason.

## Defect regression (catalog_verify_tool defects)
reproducer per fixed defect → expected refusal code (generator.register, rhythm.infeasible) or a clean run with no
output-contract violation.

## Declared exception (tests/catalog/verification-exceptions.json)
id, context, kind (throws | output | skipped | source-only), reproducer. Removed only by the fix that makes it pass.
