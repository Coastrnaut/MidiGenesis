# Tasks: MG-300 Documentation and sample compositions

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/docs-check-cli.md](contracts/docs-check-cli.md)
**Tests**: required (constitution V, test-first; red log in `.autonomy/evidence/MG-300/`).

## Phase 1: Setup

- [X] T001 Build Release tools (`midigenesis`, `midigenesis_mcp`, `metric_tool`) with `cmake --build --preset windows-msvc-release` and record count sources (strategies, presets, metrics, MGL constructs, MCP tools) in data-model.md

## Phase 2: Foundational (test first)

- [X] T002 Write the negative self-test `tests/scripts/test_docs_check.py` covering classes DRIFT, EXIT, FOREIGN, COUNT, COUNT-KIND, GENERATED, MODEL, LINK, ANCHOR, SAMPLE plus a clean tree that must pass; removed-model terms taken from `scripts/scope_check.py` `TERMS`, never written literally
- [X] T003 Register CTest `docs.check_negative` and `docs.check` in `tests/CMakeLists.txt` (Python3 block, tools via `$<TARGET_FILE:...>`, PASS_REGULAR_EXPRESSION on the summary lines, `docs.check` RUN_SERIAL not needed: scratch dirs are unique)
- [X] T004 Run the self-test before the checker exists; save `.autonomy/evidence/MG-300/red-phase.log`

## Phase 3: User Story 1 - verified examples (P1)

- [X] T005 [US1] Implement block extraction, POSIX argument split, tool allowlist (`midigenesis`, `midigenesis_mcp`), scratch dir with copies of `examples/` and `docs/samples/`, ordered subsequence matching with `...`, `[exit N]`, 120 s timeout in `scripts/docs_check.py`
- [X] T006 [US1] Exit 2 when `--midigenesis` is missing or not a file in `scripts/docs_check.py`

## Phase 4: User Story 2 - counts and generated pages (P1)

- [X] T007 [US2] Implement count sources (catalog last line, `mgl coverage` rows, `metric_tool write-docs` registered count, preset count, MCP `tools/list` over stdio) and `<!--count:KIND-->N` marker check in `scripts/docs_check.py`
- [X] T008 [US2] Compare `docs/mgl/model-reference.md`, `docs/mgl/coverage-matrix.md`, `docs/mgl/mgl-1.schema.json` with `midigenesis mgl examples|coverage|schema` output in `scripts/docs_check.py`

## Phase 5: User Story 3 - removed models (P1)

- [X] T009 [US3] Scan the documentation set for `scope_check.TERMS` without removal context words in `scripts/docs_check.py`

## Phase 6: User Story 4 - links (P2)

- [X] T010 [US4] Resolve relative links and GitHub anchors (skip fenced code, `http(s):`, `mailto:`) in `scripts/docs_check.py`

## Phase 7: User Story 5 - samples (P2)

- [X] T011 [US5] Write the MGL plan `docs/samples/morning_canon.mgl` (original material) and the manifest `docs/samples/samples.json` (4 samples, `{out}` placeholder)
- [X] T012 [US5] Implement sample regeneration/hash check and `--write-samples` in `scripts/docs_check.py`; generate `docs/samples/*.mid` with `--write-samples`
- [X] T013 [US5] Write `docs/samples/README.md` with verified generation blocks and per-sample notes (no listening claims)

## Phase 8: User Story 6 - refreshed guides (P2)

- [X] T014 [P] [US6] Refresh `README.md` (status, not-done table, quick start as a verified block, documentation table, count markers)
- [X] T015 [P] [US6] Refresh `docs/guides/engines.md` (current catalog counts, genre profiles, providers, MCP, instrument preview) with verified blocks
- [X] T016 [P] [US6] Refresh `docs/guides/tutorial.md` CLI part into verified blocks (scratch-relative paths)
- [X] T017 [P] [US6] New `docs/guides/api-mcp-setup.md`: Claude/local-LLM provider setup pointer, stdio MCP server options, host configuration example, what is pending (MG-198..201)
- [X] T018 [P] [US6] New `docs/mgl/README.md` (MGL reference index with verified validate/format/compile/inspect examples), `docs/catalog/README.md` and `docs/metrics/README.md` (catalog indexes with count markers)

## Phase 9: Polish

- [X] T019 Run `docs.check`, `docs.check_negative`, `governance.active_scope`, `policy.repo_hygiene`, Debug build and the Qt-free core build + targeted core tests; save logs to `.autonomy/evidence/MG-300/`
- [X] T020 Commit in scoped commits (spec artifacts; checker + tests; samples + docs)

## Dependencies

T001 → T002 → T003 → T004 → T005..T013 (same file `scripts/docs_check.py`, sequential) → T014..T018 (parallel, different files) → T019 → T020.

## Implementation strategy

MVP = US1 (verified examples) with the self-test; then counts, model rule, links, samples, then guide refresh.

## Phase 10: Convergence

- [X] T021 Record the `midigenesis presets` command (src/cli/main.cpp, CTest cli.presets, cli.presets_rejects_arguments) as a plan touch-point in specs/300-mg-300-documentation-and-sample-compositions/plan.md per plan: project structure (unrequested)
