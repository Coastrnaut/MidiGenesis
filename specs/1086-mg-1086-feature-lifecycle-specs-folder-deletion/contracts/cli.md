# CLI contract: `mg_ledger spec-lifecycle` (MG-1086)

```
mg_ledger [--root DIR] spec-lifecycle status  --citations FILE [--rev REV]
mg_ledger [--root DIR] spec-lifecycle plan    --citations FILE --feature ID [--feature ID ...] --out FILE
mg_ledger [--root DIR] spec-lifecycle dry-run --plan FILE
mg_ledger [--root DIR] spec-lifecycle apply   --plan FILE --citations FILE --authorization FILE
```

Exit codes: 0 ok; 1 findings or blocks; 2 usage (bad arguments, not a Git repository, malformed citation or plan
file); 3 apply refused for authorization (`SPEC_DELETE_UNAUTHORIZED <reason>`).

## status
One line per feature with a spec_path, in ledger order: `<state> <id> <path>`; then
`spec lifecycle: <a> active, <c> cited, <r> retired, <b> blocked`. Exit 1 when b > 0.

## plan
Block lines (any → exit 1, no plan written):
`SPEC_NOT_ELIGIBLE <id> <reason>`, `SPEC_UNKNOWN <id> <path>`, `SPEC_DRIFT <id> <path>`, `SPEC_DIRTY <id> <path>`,
`SPEC_READER <id> <file>`. On success: one `stage <path>` line per file, then
`spec lifecycle plan: <n> files of <k> features staged`.

## dry-run
Prints `git rm` dry-run lines as `would remove <path>`; differences as `SPEC_DIFF extra <path>` /
`SPEC_DIFF missing <path>`; `SPEC_PLAN_STALE <head>` when the plan's head is not an ancestor of HEAD. Then `spec lifecycle dry-run: OK (<n> files)`
(exit 0) or `spec lifecycle dry-run: <n> findings` (exit 1). Never writes.

## apply
1. Authorization (first; exit 3 on any failure, no Git write): record given, inside the root, tracked at HEAD,
   unmodified, schema/fields valid, plan_sha256 equals the plan file, features equal.
2. Re-check plan blocks (against the citation file) and dry-run at the current HEAD (exit 1 on any finding, no Git write).
3. `git rm -q --` per file; then the staged name-status must equal the plan (all D). Prints
   `spec lifecycle apply: <n> files staged for deletion (not committed)` (exit 0), or `SPEC_STAGED_MISMATCH ...`
   (exit 1; the index is left for the person to inspect, nothing committed).

Every Git call carries `-c protocol.allow=never`.
