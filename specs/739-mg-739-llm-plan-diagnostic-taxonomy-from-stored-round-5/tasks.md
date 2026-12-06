# Tasks: LLM-plan diagnostic taxonomy from stored Round 5 attempts (MG-739)

**Input**: spec.md, plan.md, data-model.md, contracts/taxonomy-cli.md, research.md, quickstart.md
**Tests**: required (test-first): `governance.r6_mgl_mine_diagnostics`, `governance.r6_mgl_mine_diagnostics_redaction`

## Phase 1: Setup

- [X] T001 Create folder tests/r6/mgl/taxonomy/ with fixture builder tests/r6/mgl/taxonomy/fixture.py: a planted root (sources file, MG-286-shaped run with a failed cell carrying a compiler-form error after 1 repair and an accepted cell, an MG-642-shaped song with `S1.turn1.refused.json` (two lint-form reasons, one registered and one unregistered code), accepted `S1.json`, a `revised.reason` stage, an MGL-text stage (unreadable), a wire log, a client session), a small registry file and a P1-shaped RESULTS.md with one refused and one ok row
- [X] T002 Register both tests in tests/governance/CMakeLists.txt (python -I, LABELS governance, TIMEOUT 300, exit code decides, no PASS_REGULAR_EXPRESSION) next to the MG-664 corpus tests

## Phase 2: Foundational

- [X] T003 Add a pin rule for `tests/r6/mgl/taxonomy/*.json` (class input: provenance hashes of the planted fixture) in tests/fixtures/pins-manifest.json and regenerate with `cmake -DCLASS=pins -DREASON=... -P cmake/goldens_update.cmake` once taxonomy.json exists

## Phase 3: User Story 1 - Count the diagnostics recorded LLM plans actually hit (P1)

**Independent test**: governance.r6_mgl_mine_diagnostics

- [X] T004 [US1] Write tests/r6/mgl/taxonomy/test_mine_diagnostics.py (fails before T006): class counts 2 with / 1+ without / 1 unreadable summing to the loader total (US1-1); turn kinds and removed / no-next-turn dispositions, removal rate removed/(removed+kept) and null at n = 0 (US1-2); registry stage, production and family on registered codes (US1-3); unregistered code listed with no stage/production/severity/family (US1-4); two runs byte-identical and equal to the committed tests/r6/mgl/taxonomy/taxonomy.json (US1-5); missing listed source path refused exit 2 with nothing written (US1-6); `--check` exit 0 equal and 1 on a planted difference
- [X] T005 [US1] Diagnostic line parser in scripts/experiments/corpus.py: lint form `^<code> \| <line>:<col> \|`, compiler form `<line>:<col>: (error|warning|note) <code>:`, structured objects, P1 backtick codes with `×N` and `(lines a-b)`; bracketed tags and wrapper prefixes are never codes
- [X] T006 [US1] `taxonomy` command in scripts/experiments/corpus.py: attempts from `Corpus` records (raw rows for cells and calls, stage files for stages, sessions without diagnostic fields), P1 rows, turn and next-turn rules of plan Design 4, registry join (family = code up to its last dot), JSON schema `midigenesis.r6.mgl_error_taxonomy.v1` per data-model.md ("by_class sums to total"; "unregistered entries have no stage, production, severity or family"), Markdown render, `--json/--md/--check`, exit codes 0/1/2 per contracts/taxonomy-cli.md
- [X] T007 [US1] Generate and commit tests/r6/mgl/taxonomy/taxonomy.json from the fixture run

## Phase 4: User Story 2 - The miner never copies unredacted content (P1)

**Independent test**: governance.r6_mgl_mine_diagnostics_redaction

- [X] T008 [US2] Write tests/r6/mgl/taxonomy/test_mine_diagnostics_redaction.py (fails before T009): canary in a stage reason, a cell error and a P1 row each refuse with exit 2, name record and field, write no file and keep the canary out of stdout/stderr (US2-1); free message text of a planted line absent from the outputs (US2-2); the committed docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md and results JSON hold no canary, no line starting with an MGL keyword (`MGL`, `TRACK`, `SECTION`, `THEME`, `HARMONY`) and no message text (US2-3); corpus.py imports no network module (socket, urllib, http, ssl) (SC-005)
- [X] T009 [US2] Canary guard (`CANARIES`) over every string read, refusal before any output is written, in scripts/experiments/corpus.py

## Phase 5: Polish & evidence

- [X] T010 Real-data run on a local copy of the listed sources whose census `sources` block equals docs/lab/engineering/rounds/round6/results/corpus-census.json; write docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md and docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json; rerun with `--check` (equal)
- [X] T011 Update the corpus.py module docstring usage lines and scripts/experiments/README.md (one line for the taxonomy command)
- [X] T012 Reconfigure (`cmake --preset windows-msvc-ninja`), test-count check `ctest --preset agent-ninja-release -N -R "^(governance\.r6_mgl_mine_diagnostics|governance\.r6_mgl_mine_diagnostics_redaction)$"` lists 2, run them, run `ctest -R "^(governance|docs)\."` (no core build: research/governance-only kind)
- [X] T013 Write evidence under .autonomy/evidence/MG-739/ (command, exit code, log sha256, revision); checklist count 0; final report

## Dependencies

T001 → T002 → T004 → T005 → T006 → T007 → T003; T008 → T009 (after T006); T010 after T009; T011-T013 last.

## Parallel examples

T004 and T008 touch different files and can be written together after T001.

## Implementation strategy

MVP = US1 (counts and taxonomy); US2 adds the guard and the committed-report scan; then the real-data report.
