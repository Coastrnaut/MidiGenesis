# Research: One labelled history area

Measured read-only on `c034e1d7c`.

## R1 - Move rule

- Stay: `rounds/round6/claim-table-rules.md` (registration path; pinned by `scripts/experiments/frozen.json`).
- Stay: any file whose path appears with its sha256 or blob hash in a committed record (search each file's blob hash
  and sha256 across tracked files, holdout paths pruned). These are `hash-pinned`.
- Move: every other file, to `docs/lab/engineering/history/<path below rounds/>`.
- Decision rationale: a citation by path alone is resolved through the path map, so it does not pin a file; a hash
  bound to a path would break if the path moved.
- Alternatives considered: RP-237's stricter rule (any spec or ledger citation pins the file). Rejected for
  engineering: 647 of 685 files would stay and the history area would be nearly empty.

## R2 - Readers

- Reader search: every tracked file outside `rounds/`, `specs/`, `.autonomy/` and the history folder that contains a
  moved old path (plain text search per path, holdout pruned). Kinds: `code` (src, tools), `test` (tests), `script`
  (scripts), `build` (cmake, CMakeLists.txt), `living-doc` (docs).
- Code readers known now: `tools/ledger/ledger.cpp` (archive plans, Round 6 id map, Round 8 plan), `tools/ledger/bind.cpp`
  (named dated-plan list from MG-1191).
- Repoint: replace the old path with the new path text; nothing else in the line changes.

## R3 - Dangling-reader check

- Today: `docs.links` (MG-1053) and the docs-read trace (MG-1006, `governance.r8_read_trace_fixture`).
- Change: when a missing path is cited inside a frozen record (`specs/`, `.autonomy/`, the history folder), look it up
  in `engineering-path-map.tsv` (and research's path map when present); resolved means "not dangling".
- New planted test `governance.history_dangling_reader_planted`: a fixture tree with one live reader of a missing
  `docs/lab` path; the check must fail and name it (the test passes when it sees that failure).

## R4 - Research-path readers (B26)

- The 64 engineering files naming `docs/lab/round*` research paths are listed in `evidence/research-readers.tsv` now.
- Each is repointed in the same gated change as the research rename that moves its target (RP-234 first, then RP-237
  waves), from research's rename table; never before, never by renaming a research file.

## R5 - Research ruling §165 (2026-12-11)

- Source: `docs/lab/research-review-audit/rulings-2026-12-10.md` §165 on `research/paper` (`1f1cf7887`). Accepts R1's
  looser rule on five required conditions.
- a: stay set widened to registration, `frozen.json`, hash-pinned (any manifest, frozen, preregistration or
  ledger-evidence record), run-of-record inputs and outputs, paper pin records, gate-pinned shells, and `specs/`.
  Undecided files stay.
- b: a separate map `engineering-history-map.tsv` with sha256 before and after. Alternative rejected: adding two
  columns to the shared `engineering-path-map.tsv` (would alter MG-1186's rows and format).
- c: `governance.history_path_map` checks the map and every citation in frozen or gated records (specs, both ledgers,
  history folder, deviations, rulings, closeouts), with a planted-failure fixture.
- d: two commits in one gated change; map-aware readers first (premerge, frozen-spec check, docs tests, tools), then
  the moves.
- e: no holdout walk; no research/paper moves by engineering; the 4 gate-pinned shells stay until filled.
