# Contract: `mg_evidence ne6` (MG-1150)

Qt-free, no network. Exit codes (MG-1023 table): 0 done, 7 refused (a `ne6.*` code printed as `error <code>: <message>`), 2 usage,
1 internal error only.

## `mg_evidence ne6 check-order --order FILE --sealed-sha256 HEX`

Checks the hash and the format; prints `order ok stream=<kind> pairs=<n> blocks=<b>` and the pair list in file order.
Refusals: `ne6.sealed_order_changed` (message "sealed order changed"), `ne6.order_invalid` (line number).

## `mg_evidence ne6 run`

```text
mg_evidence ne6 run --order FILE --sealed-sha256 HEX --params FILE --record DIR
                    --adapter mock --cell-command PROGRAM [ARGS...]
                    [--quiet-flag FILE] [--protected-roots FILE] [--dry-run] [--resume]
```

Order of checks, each before any later step (nothing is reserved or created when a check refuses):

1. `--adapter` not `mock` -> `ne6.real_send_blocked` (B2 open).
2. quiet-window marker exists (`.claude/worktrees/build-tokens/quiet-window` in the main checkout, or the
   `--quiet-flag` test override) -> `ne6.quiet_window`.
3. order, params, record or journal path under a protected root (listed one absolute path per line in the marker file
   or the sibling `protected-roots.txt`, or in the `--protected-roots` test override file) -> `ne6.protected_path`.
4. order hash / format -> `ne6.sealed_order_changed` / `ne6.order_invalid`; params -> `ne6.params_invalid`.
5. `--resume` with a `run.json` of another order -> `ne6.sealed_order_changed`.
6. Per block: amount mU (`ne6.amount_overflow` on overflow) -> MG-1079 journal block reservation; refusal ->
   `ne6.block_refused` with `journal_code=<code>`; no cell of that block starts and the run stops (no later block of
   any kind starts).
7. Per cell: workspace exists or non-empty -> `ne6.workspace_not_empty`; cannot create -> `ne6.workspace_create_failed`;
   both before any request, with no journal movement.
8. Cell child via `runBounded` (cwd = workspace, cache folder in the workspace); the child leaves the route's
   `result.json` in the workspace and the driver logs its `transport_spy.transport_attempts` (MG-1078/MG-1127) as
   `spy_sends` (no spy record: -1 and cell code `ne6.cell_spy_missing`; an input named `result.json` is
   `ne6.workspace_create_failed`); then close (read-only, moved under `<record>/closed/`).
9. Block end: journal releases the unspent remainder.

`--dry-run`: steps 1-5 and prints the pair and block plan in file order; no journal call, no workspace.

Output records: `<record>/run.json`, `<record>/blocks.jsonl`, `<record>/cells.jsonl` (data-model.md).

## Journal calls (MG-1079 FR-002, amendment 003; the only money path)

Needed surface (names fixed by MG-1079): reserve a block amount for a pot with block id and kind, under the journal lock,
checking per-pot `Cap_p - [kappa(S_p + H_p) + R_p] >= mU`, the global operating-cap sum and the §11 headroom
(`verified_headroom_micros >= mU + kappa x H_unresolved`); release a block's remainder; read the invariant. Driver
holds no money state of its own.

## CTest

| Test | Checks |
|---|---|
| `ne6.reserve_last_2u` | two concurrent drivers on one block's mU: exactly 1 start, 1 `ne6.block_refused`, 20 repetitions, spy 0, invariant holds; 3 order tampers refused before any cell; in every repetition the planted prior-cell candidate is absent from every later `reads` list and its old path is not openable by the next cell |
| `ne6.block_kinds` | 5 kinds: exact mU starts, one micro-USD short refused; each check used that kind's m |
| `ne6.cell_workspace` | new empty workspace logged with path and empty-listing hash; non-empty and uncreatable workspace refused before any request with no journal movement |
| `ne6.order_resume` | dry run lists pairs in file order; resume continues at the next unstarted pair; short order reports short_count |
| `ne6.guards` | non-mock adapter, quiet flag, protected-root and amount-overflow cases refused before any journal or workspace work; a log scan finds no key, secret or Q field |
| `ne6.no_second_journal` | source and link check over tools/evidence/ne6 (research D9) |

All with label `ne6`, temporary folders only, mock adapter, no key file.
