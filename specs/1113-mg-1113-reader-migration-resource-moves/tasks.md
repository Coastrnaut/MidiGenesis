# Tasks: MG-1113 Reader migration and resource moves (F43-B)

**Input**: specs/1113-mg-1113-reader-migration-resource-moves/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end; predecessors MG-1099, MG-1018, MG-1053, MG-1086, MG-1087 recorded.

## Phase 1: Setup

- [ ] T001 Confirm the start condition and the five predecessors recorded; record the implementation base SHA in specs/1113-mg-1113-reader-migration-resource-moves/waves/README-base.txt _[base SHA recorded in waves/README-base.txt; the five predecessors are not recorded (not a blocker)]_
- [ ] T002 Build the wave inventory from specs/1099-mg-1099-documentation-consolidation-below-40-docs/disposition-list.tsv rows R16, R17a, R17b, R18 (non-protected), re-checked on the base; find readers by `git grep` plus the MG-1018 `reads.tsv`; write one table per wave in specs/1113-mg-1113-reader-migration-resource-moves/waves/<wave>.tsv (columns `old_path new_path kind readers base_sha256 new_sha256`, "`kind` (`resource` | `extract` | `no-reader`)"); estimate each wave and split any over 3 h _[W1 only; W2-W5 parked]_

## Phase 2: Foundational

- [x] T003 Tests first: add `moved-paths-unread` in tools/repo_check/checks/moved_paths_unread.cpp (per row: old path absent, new path present, sha256 equal to `git show <base>:<old>` or to the named extract, no hit in src, include, tools, tests, cmake, scripts, .github except listed `link` lines, no dynamic read in the read trace), registered as CTest `governance.r8_moved_paths_unread` in tests/governance/CMakeLists.txt, with planted pass/fail fixtures under tests/repo_check/moved_paths/
- [ ] T004 Write the `no-reader` rows (FR-001a) to specs/1113-mg-1113-reader-migration-resource-moves/waves/no-reader.tsv for MG-1125 _[parked with W2-W5]_

## Phase 3: User Story 1 - Machine resources leave docs/ (P1)

- [x] T005 [US1] Wave W1 (research register, one sub-wave per sub-folder): `git mv` docs/lab/engineering/research/** rows to tools/repo_check/data/research/ and repoint the checks in tools/repo_check/checks/ (research_register, research_review, song_craft_register, quality_gate, provider_privacy, evaluation_protocol, onboarding_research, human_factors_notes, active_scope) and any real run-time reader in src/analysis/metric_registry.cpp or src/generators/genre_profiles.cpp in the same commit
- [ ] T006 [US1] Wave W2 (engineering rounds data): `git mv` docs/lab/engineering/rounds/** machine-read rows to their reader's tests/fixtures/ or tools/<tool>/data/ folder and repoint readers _[parked]_
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB1.md, sha256 3330585a8f, block 2, read at cd0451833d; box left open for a re-read): Wave W2 is MG-3459.
- [ ] T007 [US1] Wave W4 (songs, cycles, tool data): `git mv` docs/lab/songs*/midi, docs/lab/ep-pilot/midi, docs/lab/cycles/**, docs/lab/eng-support/tools/** rows to tests/fixtures/<area>/ and repoint readers _[parked]_
- [ ] T008 [US1] After each wave: `governance.r8_moved_paths_unread` and the touched area tests pass; record the recount (`mg_repo_check docs-count`, after = before - moved) in the wave table footer _[run deferred to the final test run]_

## Phase 4: User Story 2 - Code-read prose split (P1)

- [ ] T009 [US2] Wave W3 (lab reference and catalogs, docs/lab/reference/**): per file choose `resource` (whole file read) or `extract` (named heading or line range copied unchanged); repoint readers; queue the full text in specs/1113-mg-1113-reader-migration-resource-moves/manual-queue.tsv (`source_path commit target_volume`) _[parked]_
- [ ] T010 [US2] Wave W5 (public docs/cli, docs/mgl, docs/mcp): machine-read parts to tests/resources/public/; full pages queued for the MG-1100 reference volume in manual-queue.tsv; no public page deleted here _[parked]_
- [ ] T011 [US2] Check manual-queue.tsv lists every extract-treated and public file exactly once with path and commit _[parked]_

## Phase 5: User Story 3 - Waves gated, outputs byte-identical (P2)

- [ ] T012 [US3] For each wave branch: targeted tests (feature tests, `^(governance|docs)\.`, touched area suites) then hand to the lead for one batch gate; confirm no golden changed _[run deferred to the final test run]_
- [ ] T013 [US3] If a wave's gate fails twice: revert the wave as one commit (FR-011), re-cut, and re-run T012 _[no wave gate: no gates until the final test run]_

## Phase 6: Polish

- [ ] T014 Confirm no protected row (registration, frozen, paper, ledger-cited, pinned, legal) and no `out/`, holdout, frozen bin-root or freeze-worktree path appears in any wave's diff _[checked for W1 by git diff; W2-W5 parked]_
- [ ] T015 Hand-back note: research told of any `scripts/experiments/` repoint; MG-1100 told of manual-queue.tsv; MG-1125 told of no-reader.tsv _[in the hand-back report to the lead]_

## Dependencies

T001 -> T002 -> T003/T004 -> waves (T005-T007, T009-T010) each followed by T008 and T012; T011 after T009-T010; T013 on failure; T014-T015 last.
Parallel: waves touch disjoint folders and readers and may run on separate branches; each is gated alone.

## Implementation strategy

MVP: T003 plus the first W1 sub-wave through its gate; then the remaining W1 sub-waves, W2, W3, W4, W5 (largest first).

## Implementation notes (slot-7, 2026-12-12)

- Wave W1 done (commit 4c293f35f plus the check commit): 1130 rows, docs count 3384 -> 2254 after MG-1112.
- Parked: T002/T004 inventory and W2-W5 (T006, T007, T009-T011). The wave inventory reads MG-1099's disposition
  list, and MG-1099 is X06-gated and pending; W3/W4 touch research-owned docs/lab folders whose map is MG-1121 D0
  (also X06-gated). They need a research decision or X06 before they start. docs/lab/cycles and promoted.json already
  moved under MG-1112.
- T012-T015 are the lead's batch gate and the hand-back: research must write new register entries under
  tools/repo_check/data/research/register (the old path is gone).
- W2 review (2026-12-12): MG-1099's list names 138 machine-read engineering rounds files; 121 are still in the tree. 84 are
  Markdown pages, which docs-count counts as documents wherever they live, so relocating them does not lower the count:
  they need retirement or a merge into the manual (MG-1100, MG-1125), not a move. The other 37 (SVG, PNG and JSON, mainly
  round3/ux) are not documents. They are interlinked with the round3 pages and the generated UX inventory, so W2 should be
  its own feature. round6/results, round6/evidence-release and the other recorded files are not moved.
- W2 pages (2026-12-12, branch feat/b1000-docs-w2, lead instruction): `w2-pages.tsv` lists the 85 Markdown pages (the 84
  above plus one found on the merged tree) with contents, readers, action and where each fact goes. 7 pages are merged into
  2 existing pages, 3 are retired, 75 stay with a reason. This is FR-003 treatment by owner aim (fewer pages), not a
  resource move, so there is no wave table and T006 stays open for the 37 non-document files and the open rows.

- Second reader fix (2026-12-12): in `waves/W1.tsv` the 474 feature-map files and excluded.json are `resource` rows again
  (their bytes never changed); `living` stays for the sources, header.json and source-register.md. The rows of S883.json
  and source-register.md have new hashes: base from 7895997f7 (the merge base with integ/build-1000), new from this branch.
- 2026-12-12: the register became two files: spec, plan and tasks in [amendments/001.md](amendments/001.md).
