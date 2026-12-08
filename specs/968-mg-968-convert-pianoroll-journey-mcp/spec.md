# Feature Specification: Convert the piano-roll and journey oracles and the MCP checks to C++/CTest

**Feature Branch**: `feat/mg-966-969-harness-base` (group HA; spec directory `specs/968-mg-968-convert-pianoroll-journey-mcp`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-968 (Round 7 group HA): Convert tests/scripts/pianoroll_drums_oracle.py, pianoroll_keyboard_oracle.py, round5_cli_journey.py, round5_journey_oracles.py, mcp_end_to_end.py, mcp_interactive_check.py and mcp_adversarial_fixture.py (877 lines). The oracles use hand-written expected geometry and journey records, never the product scene or workspace code. Same CTest names and properties; T1, T2, T4, OK-line rule, removal with proof; pinned fixtures byte-unchanged. Predecessor MG-966. No provider calls; mocks only; inputs D/S/P; never the holdout."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, MG-968 entry and acceptance item (h); research
acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6. Base: MG-966 (same branch).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Which guard do the journey checker tests get once they no longer need Python? → A: None beyond their current file (tests/round5_journeys.cmake): the program runs on the Qt-free runner present in every preset, and the core-only presets keep excluding `docs.*` by their filter; old guard `Python3_FOUND` and new guard `none` go on the map's `guard:` line.
- Q: How do the piano-roll oracles take planted dumps for the mutation run? → A: A test-only `--dump-file <path>` option reads a dump file instead of running the product check; CTest keeps the current arguments, and only mutation cases use the option.
- Q: Does the process journey keep its oracle regeneration mode? → A: Yes, `--write-oracles DIR` stays as a developer mode that CTest never runs; regenerated output must equal the committed oracle byte for byte.
- Q: What reply timeout do the MCP checks use? → A: The old values: 15 s per reply for the interactive check, and the end-to-end check's 30 s per reply; both are hand-written constants recorded in the assertion map.
- Q: Where is the new freshness CTest registered and with which properties? → A: In tests/mcp/CMakeLists.txt beside the other MCP fixture tests, as `mcp.adversarial_fixture_fresh` (cmake -P), TIMEOUT 60, no RUN_SERIAL, pass line `adversarial fixture fresh: OK lines=<n>`.

## User Scenarios & Testing *(mandatory)*

Users: maintainers of the piano roll, the Round 5 journeys and the MCP server, the gating lead (unchanged regexes) and
the research reviewer (conversion evidence).

### User Story 1 - The piano-roll oracles recompute labels without the product code (Priority: P1)

The drum-lane and keyboard oracles run the product check's `--dump` and compare every value with a reference built in
the test from hand-written data: the General MIDI Level 1 percussion names (47 sounds on notes 35..81, every other note
"Note N", channel 10 percussion) and the MIDI note-number definition (12 pitch classes from C, sharps spelling, five
black pitch classes, octave label `p // 12 + (m - 5)` for middle-C conventions 3, 4 and 5).

**Why this priority**: they are named T1 oracles; their value is that the reference shares nothing with the scene code.

**Independent Test**: `core.pianoroll_drums_oracle` prints `drums oracle: 384 values compared, 0 mismatches` and
`core.pianoroll_keyboard_oracle` prints `keyboard oracle: 768 values compared, 0 mismatches`.

**Acceptance Scenarios**:

1. **Given** the converted oracles, **When** they run, **Then** they compare exactly 384 and 768 values and report 0
   mismatches; their sources include no piano-roll header and link no product library.
2. **Given** a planted dump with one wrong lane label or one wrong black-key flag, **When** the oracle runs on it,
   **Then** it reports the mismatch and does not print the pass line.

---

### User Story 2 - The journey oracles and the process journey keep their records (Priority: P1)

The build-independent checker of the committed Round 5 journey oracles keeps every rule (6 journeys, scripted-mock
labels, step numbering, stages, provider mocks, refused codes, privacy, equal album export files, canonical form) and its
self-test that plants one defect per class. The process journey drives the real `midigenesis_ws` through the album steps
and compares its record with `oracles/cli_album_process.json`, keeping its `--write-oracles` regeneration mode.

**Why this priority**: the journey oracles are named T1 oracles and guard the "mocks never count as real" rule.

**Independent Test**: `docs.round5_journey_oracles`, `docs.round5_journey_oracles_negative` and
`workspace.round5_cli_journey` pass with their current pass lines.

**Acceptance Scenarios**:

1. **Given** the committed oracles (byte-unchanged), **When** the checker runs, **Then** it prints
   `round5 journey oracles: OK journeys=6 stages=8`.
2. **Given** `--self-test`, **When** it runs, **Then** every defect class of the old self-test is planted once and
   detected, and it prints `round5 journey oracles selftest: all <n> defects detected` with the same n as the old one.
3. **Given** the process journey, **When** it runs, **Then** its record equals the committed oracle and it prints
   `round5_cli_journey: OK steps=<n>` with the same n.

---

### User Story 3 - The MCP checks drive the real server as an MCP host would (Priority: P1)

The interactive check sends initialize and tools/list while stdin stays open and requires each reply within the
timeout; the end-to-end check runs the scripted composing session in both protocol eras (legacy 2025-11-25 and modern
2026-07-28), checks the exported MIDI header and SHA-256, closes stdin and requires a prompt exit 0. The adversarial
fixture generator becomes a script whose output is byte-identical to the committed fixture.

**Why this priority**: these are the only tests that prove the server answers interactively and completes a session.

**Independent Test**: `mcp.stdio_interactive` prints `mcp_interactive: OK`, `mcp.end_to_end` prints
`mcp_end_to_end: OK (...)`, and regenerating the adversarial fixture reproduces tests/fixtures/mcp/fuzz/adversarial.jsonl
byte for byte.

**Acceptance Scenarios**:

1. **Given** the converted interactive check, **When** the server answers only after stdin closes (a planted stand-in
   that buffers until EOF), **Then** the check fails on the timeout.
2. **Given** the converted end-to-end check, **When** a step's reply is an error or the exported file lacks `MThd`,
   **Then** it fails naming the step.
3. **Given** the new fixture generator, **When** it writes to a work folder, **Then** the output equals the committed
   fixture byte for byte and the old generator's output.

### Edge Cases

- Canonical JSON form in the journey checker means Python's `json.dumps(sort_keys=True, indent=2)` plus a trailing
  newline, with `ensure_ascii` escaping; the C++ checker must reproduce that text exactly, including `\uXXXX` escapes
  and number spelling, or the canonical-form rule would change.
- The process journey's record never contains identifiers, tokens, times or paths; the C++ version must redact the
  same fields.
- The MCP end-to-end check optionally writes a transcript (second argument); the converted check keeps the option.
- `mcp_adversarial_fixture.py` has no CTest today (a developer generator). The conversion adds a freshness check, so the
  generator is exercised; the committed fixture stays byte-unchanged.
- Server start failures under load (0xC0000142) are retried by the harness only when nothing was printed (MG-966).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each file MUST be converted as below, keeping CTest name, labels, RUN_SERIAL, TIMEOUT, working directory,
  ENVIRONMENT keys, skip condition and pass condition equal to main at implement time:

| Old file (lines, provisional assertion floor) | CTest name and pass condition on main | Subject | New form |
|---|---|---|---|
| pianoroll_drums_oracle.py (72, 8) | core.pianoroll_drums_oracle, `drums oracle: 384 values compared, 0 mismatches`, TIMEOUT 300 | pianoroll_drums_check `--dump` (piano-roll drum lanes) | C++ program, hand-written GM1 table |
| pianoroll_keyboard_oracle.py (64, 7) | core.pianoroll_keyboard_oracle, `keyboard oracle: 768 values compared, 0 mismatches`, TIMEOUT 300 | pianoroll_keyboard_check `--dump` (keyboard labels and colours) | C++ program, note-number formula |
| round5_journey_oracles.py (230, 12) | docs.round5_journey_oracles, `round5 journey oracles: OK journeys=6 stages=8`, TIMEOUT 120; docs.round5_journey_oracles_negative (`--self-test`), `round5 journey oracles selftest: all [0-9]+ defects detected`, TIMEOUT 120 | committed oracles under tests/fixtures/round5_journeys/oracles | C++ program |
| round5_cli_journey.py (205, 8) | workspace.round5_cli_journey, `round5_cli_journey: OK`, RUN_SERIAL, TIMEOUT 300, ENVIRONMENT PATH/QT_PLUGIN_PATH | midigenesis_ws album verbs | C++ program (drives the executable) |
| mcp_end_to_end.py (199, 6) | mcp.end_to_end, `mcp_end_to_end: OK`, TIMEOUT 300 | midigenesis_mcp | C++ program (interactive session) |
| mcp_interactive_check.py (51, 4) | mcp.stdio_interactive, `mcp_interactive: OK` | midigenesis_mcp | C++ program (interactive session) |
| mcp_adversarial_fixture.py (56, generator) | none today | tests/fixtures/mcp/fuzz/adversarial.jsonl | cmake -P generator plus a new freshness CTest |

- **FR-002**: Each converted test MUST register through `mg_r7_converted_test` with its subject and allow-lists and
  pass `governance.r7_test_oracle_allowlist` and `governance.r7_tests_no_holdout_names`; no source includes a
  piano-roll, workspace, MCP or composer header or links a product library.
- **FR-003**: Expected values MUST come only from hand-written constants (GM1 names, note-name table, journey stage and
  surface names, the scripted MCP session's expected tool names) or sha256-pinned fixtures (the committed journey
  oracles, the adversarial fixture), never from product code; every hash a converted test computes (the exported MIDI's
  SHA-256, fixture hashes) uses the test-only sha256 of MG-966.
- **FR-004**: Each file MUST have an exact assertion map and a mutation case file (baseline, every planted case of the
  old harness: the journey self-test's defect classes, planted dumps for the piano-roll oracles, a buffering stand-in
  for the interactive check, a failing step for the end-to-end check; one inverted condition per assertion group) with
  a mutation log where old and new both fail every mutation case.
- **FR-005**: The journey checker MUST reproduce Python's canonical text exactly (sorted keys, 2-space indent, `", "`
  and `": "` separators as `json.dumps(indent=2)` writes them, ASCII escapes, trailing LF) and MUST refuse a number
  spelling that Python would write differently.
- **FR-006**: The new fixture generator MUST write output byte-identical to the committed adversarial.jsonl and to the
  old generator's output; a new CTest `mcp.adversarial_fixture_fresh` MUST regenerate into its work folder and compare
  bytes, printing `adversarial fixture fresh: OK lines=<n>` only on equality (registered in tests/mcp/CMakeLists.txt, TIMEOUT 60) (with a planted one-byte change detected).
- **FR-007**: The pinned fixtures (tests/fixtures/round5_journeys/oracles/*, tests/fixtures/mcp/fuzz/adversarial.jsonl,
  tests/fixtures/pianoroll/*) MUST stay byte-unchanged.
- **FR-008**: Every converted test MUST print its pass line only after a successful verdict, with a planted failing case
  in its mutation set.
- **FR-009**: Each old harness MUST be deleted only in the commit that adds its replacement and evidence, with its line
  removed from the pending list of `governance.r6_no_python_tooling`.
- **FR-010**: No provider call, network connection (the MCP server runs over stdio only), registered input or holdout
  access; mg_core stays Qt-free.
- **FR-011**: The piano-roll oracles MUST accept a test-only `--dump-file <path>` input for planted dumps, and the process
  journey MUST keep its `--write-oracles DIR` developer mode; neither is used by the CTest command lines.

### Key Entities

- **Converted file record**: old file, CTest name(s), subject, new form, guard, evidence files.
- **Planted inputs**: planted dumps, the buffering stand-in program, mutated journey records (built at run time from
  the committed oracles, never committed as modified copies).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(core\.pianoroll_drums_oracle|core\.pianoroll_keyboard_oracle|workspace\.round5_cli_journey|docs\.round5_journey_oracles|docs\.round5_journey_oracles_negative|mcp\.end_to_end|mcp\.stdio_interactive|mcp\.adversarial_fixture_fresh)$"` passes.
- **SC-002**: The property comparison against main shows 0 differences for the seven existing names (guards recorded on
  each map's `guard:` line) and one added name.
- **SC-003**: The value counts stay 384 and 768, the journey counts 6 and 8, and the self-test defect count equals the
  old one.
- **SC-004**: 7 Python files removed, each with its evidence in the same commit.

## Assumptions

- MG-966's harness (including the interactive Session helper) and mutation driver are on the branch before T004 of this
  feature's tasks (T001-T003 need nothing from MG-966).
- Property snapshots come from main after the group's last `git merge main` (chore C31 baseline).
- Python stays available for the old side of each mutation run until that file's removal commit.
