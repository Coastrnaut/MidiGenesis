# Quickstart: MG-3578 (written, not run)

Compile through the build token: `--target mg_core candidate_record_core_check`.
At the pinned gate: `ctest -R "core\.candidate_records"`, expecting `candidate_record_check: OK`: keep and read back,
equal hashes, edit child, discard rules, approve once, second approve refused, sibling refused, stale refused, altered
(adopted with a changed result) refused, undo exact, undo after a later edit refused.
