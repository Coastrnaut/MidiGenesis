# Research: MG-1150 NE6' a, sealed order, fresh workspace, block reservation

Inputs read: spec.md; design v6.9 §11-§13 and §20 (research/paper,
`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.9.md`); MG-1079 plan and contract
(`specs/1079-mg-1079-share-cap-durable-reserve/`), MG-1079 amendment 003 draft (one durable journal, branch
round8/specs-s6); MG-1027 contract (`runBounded`); `tools/evidence/CMakeLists.txt` (mg_evidence is Qt-free and links
mg_core, which contains the `ai` unit); `src/CMakeLists.txt` (mg_core modules). MG-1127 and MG-1134 have no spec folder
yet; their surfaces below are assumptions recorded as dependencies.

## D1. Where the driver lives

- **Decision**: a new `mg_evidence ne6` command group (`ne6 check-order`, `ne6 run`) in `tools/evidence/ne6/`, Qt-free
  C++20, linked into `mg_evidence_lib`.
- **Rationale**: mg_evidence is the separate Qt-free evidence tool (owner Q2, Round 7) and already links mg_core, where
  the MG-1079 journal (src/ai, `mg_ai` unit) lives; the CLAUDE.md tooling rule puts heavy experiment logic in C++, not
  Python; the configure-time `mg_assert_qt_free(mg_evidence)` guard keeps Qt and network libraries out.
- **Alternatives**: a `real_validation` subcommand (Qt tool, mixes the driver with the provider route; rejected); a
  Python driver under scripts/experiments (owner rule: orchestration moves to C++; rejected); a new executable (more
  CMake, no benefit over a subcommand; rejected).

## D2. Who decides a block start

- **Decision**: the MG-1079 journal decides. The driver computes the block amount mU from the block kind and the run's
  parameter file, then calls the journal's block-reservation call once; that call checks
  `Cap_p - [kappa(S_p + H_p) + R_p] >= mU`, the global operating-cap sum and the §11 headroom under the journal's one
  lock held across check, append and flush (amendment 003), and returns a reservation id or the journal's refusal code.
  The driver passes the refusal code through unchanged (`ne6.block_refused` wraps it with the code as `journal_code`).
- **Rationale**: a check in the driver followed by an append in the journal is the check-then-append window that
  amendment 003 closes; only a check inside the journal's lock makes the two-driver race safe (FR-007).
- **Alternatives**: driver-side lock file around the journal call (a second locking authority, still racy with other
  journal users; rejected); per-pair reservations (contradicts design §13 and the spec clarification; rejected).
- **Dependency note**: the driver needs from MG-1079: (a) reserve an amount tagged as a block (pot, block id, kind)
  atomically with the per-pot and global checks; (b) release a block's unspent remainder at block end; (c) read the
  invariant `kappa(S + H) + R <= Cap` per pot and globally for the test oracle; (d) stable refusal codes. If amendment
  003 as applied lacks (a)-(d), the gap goes to the MG-1079 amendment window as an input; MG-1150 never adds its own
  bookkeeping to make up for it (FR-005). Implement waits until MG-1079 FR-002 (amendment 003) is reported done
  (pipelined Spec Kit, schedule rule 2).
- **T002 gap note (implement, 2026-12-10, slot-1 group S2)**: on this branch (round8/specs + fix/g-r8-1-gate2) the
  MG-1079 FR-002 change of amendment 003 exists only as the draft `specs/1079-mg-1079-share-cap-durable-reserve/
  amendments/003.md`: no journal header in src/ or include/ offers surfaces (a)-(d), and the CTest
  `core.budget_journal_faults` is not registered. MG-1127 (mock adapter, transport spy) and MG-1134 (cell record) have
  no spec folder or code here either. Following T002, the money tasks T016, T017 (journal part) and T020 stay open for
  the MG-1079 amendment window. The driver holds the seam only: `BlockJournal` and `openBlockJournal` in
  tools/evidence/ne6/ne6.h, which returns no journal until the applied surface is wired in; every non-dry `ne6 run` then
  stops before its first block with `ne6.journal_unavailable` (exit 7, no record folder, no cell), and no bookkeeping is
  added here (FR-005). Without MG-1127 the cell child reports its own `spy_sends` line (the test stub reports 0); the
  cell record form is the `mg.ne6_cell/1` line of data-model.md. The order, workspace and guard parts (US1, US2,
  FR-008/FR-009) are implemented and tested; the tamper part of `ne6.reserve_last_2u` runs in `ne6.order_resume` and the
  planted prior-cell candidate in `ne6.cell_workspace` until the race test can be registered.

## D3. The §11 key headroom input

- **Decision**: the §11 rule (verified key headroom >= mU + kappa x H_unresolved) is evaluated by the journal call from
  a headroom figure the driver reads from the run's parameter file (`verified_headroom_micros`, written by the operator
  from a logged headroom receipt). Tests plant the figure. No provider is asked (zero-send; B2 open).
- **Rationale**: the design names a verified headroom; fetching it is a provider contact and out of scope for a
  zero-send feature.
- **Alternatives**: skip the headroom term until a provider path exists (would let a block start without the §11
  rule; rejected).

## D4. Sealed order format and hash source

- **Decision**: a UTF-8 text file `mg.ne6_order/1`: first line `# mg.ne6_order/1 stream=<pilot|dev|core|extension|verification>`,
  then one line per pair `<pair_no> <brief_id> <orientation>` (pair_no 1..n, consecutive; orientation `AB` or `BA`;
  single spaces; LF endings). The sealed sha256 is the sha256 of the file bytes and comes only from
  `--sealed-sha256 HEX` (copied by the operator from the protocol or freeze record; spec clarification 2). The driver
  never reads a hash file beside the order. Any byte change, swap, insertion or removal changes the hash; the driver
  also re-checks consecutive pair numbers so a resealed but malformed file is refused as `ne6.order_invalid`.
- **Rationale**: one hash over the bytes covers all three tamper kinds of SC-001; the format is simple enough to read
  without regex knowledge (CLAUDE.md readability rule).
- **Alternatives**: JSON order file (heavier for a list); per-line hashes (no extra protection over one file hash).

## D5. Block sizes and amounts per kind

| Kind | Pairs per block | m (amount reserved) |
|---|---|---|
| core | 10 | 20U |
| extension | 10 | 20U |
| pilot | 8 (one block) | 16U |
| dev round | s = 8 | 2sU_dev = 16U_dev |
| verification | 0 (4 probes, design §13.3) | V |

U, U_dev, s, V come from the parameter file (`mg.ne6_params/1`); the driver multiplies in integer micro-USD with an
overflow check (`ne6.amount_overflow`). For the verification kind this feature only proves the block-start amount; the
probe dispatch belongs to the route features.

## D6. Cell isolation

- **Decision**: per cell, the driver creates `<record>/cells/<cell_id>/ws` new (refuses if it exists, is non-empty or
  cannot be created), hashes its empty listing (sha256 of the canonical listing text, empty string for an empty
  folder), copies the cell's pinned inputs (the brief file) into it and logs each with its sha256 in the cell log's
  `reads` list, runs the cell child with the workspace as its working folder and its cache folder set to `ws/.cache`
  through `runBounded` (MG-1027), and adds the child-reported reads (MG-1134 cell record) to `reads`. At cell end the
  workspace is made read-only and moved to `<record>/closed/<cell_id>/` before the next cell starts.
- **Rationale**: the next cell's only file root is its own new workspace; the prior candidate's old path no longer
  exists and its hash never appears in any later `reads` list, which is what the spec's clarification 3 tests.
- **Limitation (stated, not claimed away)**: this is path confinement plus closing, not an OS sandbox; a malicious
  child could still open an absolute path under `<record>/closed/`. The route children are project code; the cell log
  and the test show isolation for them. An OS-level sandbox is out of scope (the DAW sandbox is MG-1156, a different
  surface).

## D7. Zero-send and B2

- **Decision**: `ne6 run` accepts only `--adapter mock` while B2 is open; any other value is refused as
  `ne6.real_send_blocked` before journal or workspace work. The tests use the MG-1127 mock adapter and transport spy
  (assumed surface: a spy count readable from the cell record, required to be 0). No key file is opened; the driver has
  no key option.
- **Rationale**: steer §9; FR-008.

## D8. Quiet windows and protected paths

- **Decision** (lead decision 2026-12-10, reversible; the one convention shared with MG-1145 and MG-1152): the driver
  refuses to start (`ne6.quiet_window`) while the machine-wide marker file `.claude/worktrees/build-tokens/quiet-window`
  exists in the main checkout (the parent of `git rev-parse --git-common-dir`), and refuses (`ne6.protected_path`)
  when the record folder, journal path, order file or parameter file lies under any root listed one absolute path per
  line in that marker file or in the sibling `protected-roots.txt` (the operator's list names the frozen bin-root,
  freeze worktree, reserve-build binaries and MidiGenesis-out run folders). `--quiet-flag FILE` and
  `--protected-roots FILE` are optional test overrides that replace the marker path and the roots file; no machine
  path is compiled in (constitution I: no personal absolute paths; the default is relative to the checkout).
  The CTest cases are registered with label `ne6` and only use temporary folders; the lead does not schedule them in a
  quiet window (CLAUDE.md freeze rules).
- **Alternatives**: compiled-in protected paths (machine-specific; rejected); no check (FR-009 unenforced; rejected);
  required operator options per run (first draft; replaced by the shared machine-wide convention).

## D9. "No second journal" evidence

- **Decision**: CTest `ne6.no_second_journal`, a C++ check (in the mg_repo_check style, no regex needed by readers) over
  `tools/evidence/ne6/` sources: no file write call outside the cell log, record and workspace helpers, no identifier
  holding a micro-USD running total, and every call into budget code goes through the MG-1079 journal header. Plus the
  link fact: the ne6 sources include only `midigenesis/ai/<1079 journal header>` for money.
- **Rationale**: spec US3 scenario 2 asks for a source and link check.

## D10. Race test design

- **Decision**: `ne6.reserve_last_2u` starts two `mg_evidence ne6 run` processes through `runBounded` on one temporary
  journal whose headroom is exactly one block's mU, 20 repetitions; expects exactly one `block_started` and one
  `ne6.block_refused` per repetition, spy 0 sends, the invariant holding after each repetition. It also carries the
  drafted acceptance items: the three order tampers and the planted prior-cell candidate. `ne6.block_kinds` covers the
  five kinds (exact mU starts, one micro-USD short refused).
