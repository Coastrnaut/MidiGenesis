# Full review standard (Codex 11.7.147, accepted 2026-12-12 08:57)

Add these columns to your TSV after `reason` (empty where not applicable):

1. **entry_point**: the actor's real entry point, e.g. CLI command, studio action or API.
2. **start_state**: the starting state the behaviour needs.
3. **observable**: the observable output or state change.
4. **oracle**: what tells the passing fixture from the planted wrong behaviour.
5. **test_ref**: the existing test body and caller file:line, or `proposed: <intended assertion>`.
6. **evidence_type**: `documentary`, `static` or `observed_run`.
7. **would_fail_on_plant**: `yes`, `no` or `unknown`. For passed or covered items, does an existing executable assertion fail on the planted behaviour?
8. **residual**: for partial verdicts, the exact uncovered behaviour. Keep the source alias in item_id.
9. **allocated** / **acceptance_reviewed** / **implemented** / **tested**: `y` or `n` each.

**Notes:**
- Rows that are pcps (privacy, provider, consent or spend) now get a FULL review by you, not just a tag. Keep `domain=pcps`, or use verdict plus a pcps note.
- Existing Codex receipts may be reused: cite them (steer.md 11.7.N or the receipt file) in test_ref or evidence.
- Rows you have already written: backfill the new columns in your next commit.
