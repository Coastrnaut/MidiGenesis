# Tasks: Documentation count and link checks (MG-1053)

**Input**: `specs/1053-mg-1053-documentation-count-link-checks/` (plan, spec, research, data-model, contracts/docs-count.md, quickstart)

**Tests**: requested (SC-001..SC-006). Self-test cases are written before each behaviour. Builds and tests only
through the token wrappers from the slot root; targeted tests only (`^governance\.r8_docs_`, `^(governance|docs)\.`).
The check is never run on the live tree.

## Phase 1: Setup

- [X] T001 Create `tools/repo_check/checks/docs_count.cpp` with the header comment (usage per contracts/docs-count.md), `run`, `selfTest` stubs and `MG_REPO_CHECK(docs_count, "docs-count", ...)`
- [X] T002 Create `tests/repo_check/parity/r8-g12.json` (batch `R8-G12`, mg `MG-1053`, note new check only, one entry `docs-count` with test `governance.r8_docs_count_selftest`, `replaces: []`, `cases: []`) so `governance.r6_repo_check_batch_parity` stays green; then create `tests/repo_check/batches/r8-g12.cmake` registering `governance.r8_docs_count_selftest` (`mg_add_repo_check(... CHECK docs-count ARGS --self-test PASS_REGULAR_EXPRESSION "docs-count self-test: OK")`); re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [X] T003 Implement the tree walk in `docs_count.cpp`: from `--files` when given, else a walk of `--root` pruning `.git`, `build`, `out` (top level), `.claude/worktrees` and any `r6-holdout*` folder; `.claude`/`.specify` otherwise included
- [X] T004 Implement the rules reader: TSV `<pattern>\t<kind>\t<reason>`, kinds `tool-config`/`data`, glob `*` within a segment and `**` across segments; refuse (exit 2) empty reason, unknown kind, pattern `*`, `**`, `**/*` or `<top>/**`

## Phase 3: US1 - Exact count, no loophole (P1)

- [X] T005 [US1] Self-test cases: 39 documents spread over docs/, root and src/ pass with the sorted list; 40 fail with `docs-count: 40 documents exceed max 39`; 39 in docs/ + 1 at root fail; 20 + 20 split fail; empty tree passes with 0; `--max` 0 and non-numeric `--max` (exit 2)
- [X] T006 [US1] Implement classification (FR-002 extension list and well-known names in any folder) and the count/limit/list output

## Phase 4: US2 - Moved prose (P1)

- [X] T007 [US2] Self-test cases: guide moved to `tests/fixtures/guide.md` counted; `data/notes.dat` with `# Title` first non-blank line → `UNKNOWN` and fail; the same file named by a `data` rule → exempt; no folder exemption
- [X] T008 [US2] Implement the unknown rule (UTF-8 text, first non-blank line `# ` + text, not a document, no rule)

## Phase 5: US3 - Tool config exception (P1)

- [X] T009 [US3] Self-test cases: `.specify/templates/spec-template.md` and `.claude/skills/x/SKILL.md` exempt by `tool-config` rules (printed with rule); `.claude/guide.md` with no rule counted; rules with empty reason, `docs/**` or `**` refused (exit 2)
- [X] T010 [US3] Wire rules into classification and `EXEMPT` output

## Phase 6: US4 - Links offline (P2)

- [X] T011 [US4] Self-test cases: missing anchor, missing file, `https://github.com/o/r/blob/abc123/x.md` (short id), a 40-hex id not in `--commits` → defects with file:line; valid 40-hex in the list passes; `https://example.org` listed `EXTERNAL ... (not checked)`
- [X] T012 [US4] Implement link checks via `brokenLinks` plus the source-commit rule and EXTERNAL lines (no network)

## Phase 7: US5 - Spec absence and citations (P2)

- [X] T013 [US5] Self-test cases: `--require-no-specs` with `specs/001-x/spec.md` present fails; absent passes; citations with malformed id or path still present fail; clean citation passes; unreadable citations file exit 2
- [X] T014 [US5] Implement `--require-no-specs` and `--citations`
- [X] T015 [US5] Create `tests/governance/r8/docs_spec_absence.cmake`: disposable git repo under the build tree, commit `specs/001-x/spec.md`, remove it in a second commit, write citations with the first commit and a made-up id; assert `git cat-file -e <id>:specs/001-x/spec.md` succeeds for the real id and fails for the made-up one, and `docs-count --require-no-specs --citations` passes on the clean tree; register `governance.r8_docs_spec_absence_fixture` in r8-g12.cmake (TIMEOUT 300, LABELS governance, skip when git is absent)

## Phase 8: US6 - Native independence (P2)

- [X] T016 [US6] Self-test cases: reads.tsv with product reader `midigenesis_studio` reading `docs/guide.md` (counted) fails; clean reads pass; product reader `not traced` fails; reads without `--product-reader` exit 2; output folder is the only written path (tree listing before and after equal outside it)
- [X] T017 [US6] Implement `--reads`/`--product-reader` and `--out DIR/counted.txt`

## Phase 9: Polish

- [X] T018 Build `mg_repo_check` through the build token; run `-R "^governance\.r8_docs_"` then `-R "^(governance|docs)\."` through the test token; fix failures
- [X] T019 Tick tasks, commit `MG-1053 implement: ...`, push

## Dependencies

T001-T004 → stories (T002's parity record must land with the registration). US1 → US2 → US3 (shared classification). US4, US5, US6 depend only on US1. T015 depends on T014.

## Parallel examples

T015 (CMake script) can be written beside T011-T012; all checks share one source file, so code edits are serial.

## Strategy

MVP = US1-US3 (the count itself); then links, spec absence, native independence.

## Phase 10: Convergence

- [X] T020 Register a gate-scope test that runs the docs-count planted cases (`governance.r8_docs_count_selftest`, `mg_repo_check docs-count --self-test`) so FR-001..FR-009 and SC-001..SC-003, SC-005 are proven in the gate, not only in the `full` helper shards per FR-010 / SC-006 (missing) (2026-12-24: registered in tests/repo_check/batches/r8-g12.cmake and the gate list, 1642e1bceb; passed, group-logs/g9/test-2.log)
- [X] T021 Register `governance.r8_docs_spec_absence_fixture` for tests/governance/repo_structure/docs_spec_absence.cmake, or record its move to MG-1099 per amendment 001, and reconcile tests/governance/dispositions.json and tests/repo_check/parity/r8-g12.json with what is registered per FR-007 / SC-004 (partial) (2026-12-24: registered, 1642e1bceb; passed in test-2.log; the r8_docs_count_live row and r8-g12.json now say the live count is retired)

## Gate 4c review (2026-12-25)

- Checklist 'measurable outcomes' stays open (reader WW's verdict): SC-004's unreachable-commit case is not built (MG-1099), and governance.r6_repo_check_helpers and its shards are not in gate 4c's product run.
