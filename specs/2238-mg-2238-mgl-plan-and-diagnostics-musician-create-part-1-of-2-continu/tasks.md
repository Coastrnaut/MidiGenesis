# Tasks: musician-facing MGL plan recognition and diagnostics (MG-2238)

**Input**: specs/2238-mg-2238-mgl-plan-and-diagnostics-musician-create-part-1-of-2-continu/ (plan.md, spec.md, research.md,
data-model.md, contracts/cli-diagnostics.md)

**Tests**: requested by the ledger acceptance (four `backlog.cap_0597.*` tests).

**Feature CTest regex**:
`^(backlog\.cap_0597\..*|cli\.mgl_validate_quote|core\.r6_mgl_(fixits|version_corpus|diag_(registry|quality|locators))|governance\.r6_mgl_diag_registry_fresh)$`;
touched areas: `core\.mgl_.*`, `mgl\..*`, `cli\.mgl.*`, `cli\.lanes.*`, `core\.metrics_batch.*`, and
`ctest --preset agent-ninja-product` (tests/ and CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: the classifier checks the `.txt` extension before content → `ac01` case plan.txt fails (SongText).
- F2: the quote is taken from `column` counted in characters on a line with a multi-byte character before it, instead of
  `offset` → `ac02` case utf8_before fails.
- F3: the role checker compares the instrument name case-sensitively against a planted row written in another case →
  `ac03` case planted_row fails (MGL names are case-insensitive).
- F4: `applyFix` test helper compares only the range, not the bytes after it → the planted broken fix (edit end moved
  one byte) is not caught; `ac04` must fail with the fault in place.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/mgl_musician_check.cpp (mg_core, modes `recognise`, `quote`, `role`, `range`,
  prints "mgl_musician_check: OK") and tests/mgl_musician.cmake registering
  `backlog.cap_0597.ac01_recognise_mgl_plan_by_content`, `backlog.cap_0597.ac02_diagnostics_quote_offending_text`,
  `backlog.cap_0597.ac03_compile_refuses_role_incompatible_instrument`, `backlog.cap_0597.ac04_apply_fix_in_range_and_undo`
  as tests/adherence.cmake:34-41 does (PASS_REGULAR_EXPRESSION, TIMEOUT 300); include it from tests/CMakeLists.txt beside
  adherence.cmake; add the honesty entries the suite requires

## Phase 2: Foundational

- [ ] T002 Add `std::string diagnosticQuote(const Diagnostic& d, std::string_view text)` to
  include/midigenesis/mgl/diagnostic.h and src/mgl/diagnostic.cpp: token at `location.offset` (identifier/number run,
  quoted string through its closing quote, else one UTF-8 character), "end of file" when offset == size, JSON pointer
  value (compact dump) when `path` is set and the text is JSON, empty otherwise; result through `sanitizeText(q, 40)`
  ("at most 40 bytes", "..." when clipped). `formatDiagnostic` is not changed

## Phase 3: User Story 1 - recognise a plan by content (P1)

**Independent test**: `backlog.cap_0597.ac01_recognise_mgl_plan_by_content`

- [ ] T002b Make `printDiagnostics` callers that have no source text (other mgl_cli paths) pass an empty text, so their
  output is unchanged, in src/cli/mgl_cli.cpp
- [ ] T003 [US1] Add include/midigenesis/mgl/input_kind.h and src/mgl/input_kind.cpp: `enum class InputKind {Midi,
  SongText, MglText, MglJson, Unknown}` and `classifyInput(bytes, path)` in the order "MThd -> Midi; BOM, blank lines and
  // comments skipped, MGL header and a parsed COMPOSITION -> MglText; JSON accepted by fromJson -> MglJson; .txt ->
  SongText; else Unknown" (re-run `cmake --preset` for the new file)
- [ ] T004 [US1] In src/cli/lanes_cli.cpp:292 and src/analysis/metrics_batch.cpp:68 call `classifyInput` first; MglText
  or MglJson gives refusal `input.mgl_plan` ("this is an MGL plan; compile it first: midigenesis mgl compile"); every
  other kind keeps today's branch unchanged
- [ ] T005 [US1] Mode `recognise`: plan.txt and a plan with no extension → MglText; JSON plan → MglJson; BOM + comment
  before header → MglText; header that does not parse in .txt → SongText; song-text fixture → SongText; .mid fixture
  and a MIDI file containing "MGL 1" bytes → Midi

## Phase 4: User Story 2 - quote the offending text (P1)

**Independent test**: `backlog.cap_0597.ac02_diagnostics_quote_offending_text`, `cli.mgl_validate_quote`

- [ ] T006 [US2] In src/cli/mgl_cli.cpp pass the read text to `printDiagnostics(file, ds, text)` (insert ` "<quote>"`
  after `<line>:<col>` of the unchanged formatDiagnostic string, only when non-empty) and `diagnosticsJson(ds, text)`
  (optional `quote` key) for `mgl validate`, `mgl compile` and `mgl lint`
- [ ] T007 [US2] Mode `quote`: at least 10 planted diagnostics over lexer, parser, semantic, arrangement and lint codes
  (unknown instrument `pianno` at 7:15, unterminated string, bad number, unknown keyword, JSON pointer value, end of file,
  a 60-byte identifier clipped, a control character escaped, utf8_before, a song-level diagnostic with no quote)
- [ ] T008 [US2] Add tests/cli/mgl_validate_quote.cmake (`cli.mgl_validate_quote`, registered in tests/cli/CMakeLists.txt):
  `midigenesis mgl validate` text output contains `7:15 "pianno":` and `--json` has `"quote":"pianno"`, all other JSON
  keys equal a stored expected object

## Phase 5: User Story 3 - forbidden instrument for a role (P2)

**Independent test**: `backlog.cap_0597.ac03_compile_refuses_role_incompatible_instrument`

- [ ] T009 [US3] In src/mgl/arrangement.cpp add `RoleInstrumentRule {role, instrument, reason}`,
  `roleInstrumentRules()` returning an empty table ("Shipped table: 0 rows") and `checkRoleInstruments(doc, rules, sink)`
  emitting error `mgl.arr.instrument_role_forbidden` at the track's instrument location, called at line ~236 with the
  shipped table; when a rule matches, the `mgl.arr.instrument_role` warning is not also emitted; declare them in the
  arrangement header
- [ ] T010 [US3] Add the registry row in src/mgl/diagnostic_registry.cpp (`'e'`, `'s'`, template, unreachable note "needs a
  role table row; the shipped table has none (MG-2238)") and regenerate the export checked by
  `governance.r6_mgl_diag_registry_fresh`
- [ ] T011 [US3] Mode `role`: planted row (chords, choir) refuses `ROLE CHORDS; INSTRUMENT choir` naming both; shipped
  table compiles the same plan with today's outcome; every rule names a catalogue instrument
- AC-3 stays open (lead, 2026-12-23): no stored plan that compiles today may be refused, so T009 to T011 aren't built.

## Phase 6: User Story 4 - fix range (P2; core part)

**Independent test**: `backlog.cap_0597.ac04_apply_fix_in_range_and_undo`

- [ ] T012 [US4] Mode `range`: for every seed of tests/r6/mgl/fixits/fixit_seeds.h with a text fix, `applyFix` output
  equals the input outside the edit ranges (prefix, gaps, suffix byte-equal) and holds each replacement; a planted
  overlapping fix gives `fix.overlap`. The test prints "undo: studio window split (MG-2238 notes)"
  and the ledger note records that AC-4's undo half passes only with the studio window split; this id is not recorded as
  meeting AC-4 in full before then

## Phase 7: Polish

- [ ] T013 Run the MGL version corpus (`core.r6_mgl_version_corpus`) and confirm no recorded outcome changes
- [ ] T014 Run planted faults F1-F4, record and revert
- [ ] T015 Run the feature regex, touched areas and the product preset through the test token

## Dependencies

T001-T002 first; US1 (T003-T005) and US3 (T009-T011) are independent of US2; US2 (T006-T008) needs T002; US4 (T012)
needs only T001. T013-T015 last.

## Parallel

T003 and T009 touch different files; T012 can be written beside T006.

## Implementation strategy

US1 and US2 are the MVP (the musician-facing parts); US3 ships the mechanism with an empty table; US4 is a proof over the
corpus. Studio window splits (import dialog, problem list quotes, Ctrl+Z) are not tasks here.

## Phase 8: Convergence

- [ ] T016 Build the role table mechanism (`roleInstrumentRules()` with no rows, `checkRoleInstruments`, error `mgl.arr.instrument_role_forbidden`, registry row) and register `backlog.cap_0597.ac03_compile_refuses_role_incompatible_instrument` with a planted row, once the ruling in Notes allows it, per FR-005, SC-003 (missing)
- [ ] T017 Add the `quote` key to `mgl compile --json` diagnostics (src/cli/mgl_cli.cpp:820 calls `diagnosticsJson(r.diagnostics)` without the text), settle with the owner of MG-2369 whether plain `mgl validate --json` may carry it, and extend cli.mgl_validate_quote to check the `mgl compile` and `mgl validate --lint` text quotes, per FR-004 (partial)
