# Feature Specification: Thin experiment.py and morph_stdio.py into step scripts

**Feature Branch**: `feat/mg-3696-thin-experiment`

**Created**: 2026-12-18

**Status**: Draft (scoping; stopped at specify for the lead's slice decision)

**Input**: Ledger MG-3696 (MG-3618 follow-up; MG-3629 T007 moved here by amendment 003). Make
`scripts/experiments/review/experiment.py` (1226 lines) and `morph_stdio.py` (426 lines) plain step scripts of about
50-120 lines that call studio commands. Move their logic into Qt-free C++. Ledger acceptance:
- AC-1: each script is a plain step script within the readable-Python limit.
- AC-2: mcp.chart_cli_parity and the experiment tests pass unchanged, and outputs are byte-identical on planted inputs.
- AC-3: no Music-lane number moves.

## Scoping findings (read before planning)

- **Size.** The two scripts depend on four more review modules that do the real work:
  - morph.py, 658 lines;
  - catalog_review.py, 323 lines;
  - deliver_review.py, 342 lines;
  - chart_review.py, 1330 lines.

  morph_stdio.py is mostly an MCP stdio router over those modules. Thinning it alone moves little logic.
- **Tests reach inside.** Twelve review test files and arm.py import about 30 names from experiment.py. Among them:
  - run, expand, conditions, record, audibility_guard and keymap_report;
  - conditional_limit, wait_for_capacity, capacity_block and reprove;
  - observed, low_notes, link_records, group_results, check_groups and chart_notes;
  - scaffold, normalized, entry, bundle_fields and acceptance;
  - the constants STOPS, MAX_WAIT and GUARDS_NOT_RUN.

  The tests also replace `ex.subprocess` and `ex.q` with test doubles. So "tests pass unchanged" means each of these names has to stay importable from experiment.py and behave the same, including the replaced modules.
- **Music's lane.** Music runs morphs and experiments through these scripts every night. Any output byte change can move a Music number (AC-3).
- **Estimate.** Moving all of this with side-by-side equivalence proofs is several days of work. Cycle-time rule 7 splits features over 3 h, and the lead's brief splits past about 4 h. The work is therefore delivered in slices (US1-US4). Each slice is its own MG id, proven byte-identical before its Python goes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scaffold and the read-only helpers move first (Priority: P1)

The experiment scaffold (`experiment scaffold`) and the helpers that calculate without starting anything move behind a studio command. Python keeps the old names as one-line calls. Examples: observed, conditions, choose, account, check_groups, group_results, record, link_records, category, term_values, term_points, edit_fields and bundle_fields.

**Why this priority**: These parts have no processes, no clock and no pressure checks, so byte-identity is easy to show on planted inputs, and they are about a third of experiment.py.

**Independent Test**: Run each planted input through the old Python and the new command, and compare the two outputs byte for byte. Record both outputs side by side. The scaffold and test_experiment tests pass with no edits.

**Acceptance Scenarios**:

1. **Given** the planted scaffold inputs of scaffold_test, **When** the old and new paths run, **Then** the written files are byte-identical.
2. **Given** each moved helper's planted rows, **When** the old and new paths run, **Then** the JSON answers are byte-identical, and every test that imports the name passes unchanged.

### User Story 2 - The runner loop moves (Priority: P2)

`run()` moves into the C++ experiment command. This includes the worker pool, deadlines, checkpoints, cancel, capacity waits, reprove and quarantine. experiment.py keeps argument parsing and one call.

**Why this priority**: This is the largest block. Its behaviour depends on processes and clocks, so it needs its own proof design (planted pressure, cancel and timeout cases).

**Independent Test**: runner_fixes, atomic_bundles, coverage, arm and differential tests pass unchanged. On planted plans, result.json and the row files are byte-identical to the old runner's, apart from fields that record time. Those fields are listed by name.

**Acceptance Scenarios**:

1. **Given** a planted plan, **When** the old and new runners run with the same seed and a fixed clock, **Then** every output file is byte-identical apart from the listed time fields.
2. **Given** a test that replaces `ex.subprocess` or `ex.q`, **When** it runs against the new path, **Then** it either passes unchanged or that path stays in Python and is listed (FR-006).

### User Story 3 - morph_stdio becomes a step router (Priority: P3)

The MCP schemas and the inline argument checks move to the studio side, and morph_stdio.py keeps the stdio loop. The schemas are PARAMS, CATALOG_TOOL and SUGGEST. The inline checks are invoke, suggest_inline and the experiment_call argument checks. Its calls into morph, catalog_review and deliver_review stay until those modules move (US4).

**Independent Test**: mcp.chart_cli_parity and review_stdio_test pass unchanged. On planted requests, tools/list and every tools/call answer are byte-identical.

### User Story 4 - The review modules behind morph_stdio (Priority: P4)

morph.py, catalog_review.py, deliver_review.py and chart_review.py move under the same rule. This story only records them; each one is planned as its own later slice.

### Edge Cases

- A test replaces a module-level object, such as `ex.subprocess`, `ex.q` or `Pressure.busy`, that the new C++ path never calls. That path stays in Python and is listed under FR-006 rather than editing the test.
- An output carries a time or path field that differs between runs. The comparison drops only fields listed by name; every other byte must match.
- A floating-point value prints differently. Python's `json.dumps` and the C++ writer must agree on the shortest round-trip form. If they cannot be shown to agree, the helper stays in Python.
- The QUIET file or memory pressure appears in the middle of a run. The new runner behaves the same way: the same stop reason and the same files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each slice MUST keep every CLI flag of `midigenesis experiment` and of experiment.py. That covers the plan argument, `--workspace`, `--workers`, `--seconds`, `--deep`, `--top`, `--max-wait`, `--keymap`, `--silent-report-only`, `--status`, `--cancel` and the `arm` and `scaffold` subcommands. The exit codes 0, 2 and 3 MUST keep their meaning.
- **FR-002**: Each moved path MUST produce byte-identical output to the old Python on planted dev inputs. Old and new outputs are recorded side by side in the slice's evidence folder before the old Python is removed.
- **FR-003**: Every name that tests or arm.py import from experiment.py MUST stay importable and keep the same behaviour.
- **FR-004**: The MCP stdio lifecycle MUST stay unchanged. This covers initialize, ping, tools/list, tools/call and the error codes -32600 and -32601. The tool names, schemas and answer shapes of morph_stdio.py MUST also stay the same.
- **FR-005**: The moved logic MUST live in the Qt-free core or the CLI and MUST NOT link Qt.
- **FR-006**: Any path whose equivalence cannot be shown stays in Python. It is listed in this spec's "Kept in Python" table with the reason.
- **FR-007**: When the work is finished, experiment.py and morph_stdio.py are each a plain step script of about 50-120 lines. The final slice measures this.
- **FR-008**: No Music-lane number moves: acceptance, morph and score-batch results, census and re-prove. A slice that would change any of these bytes stops and goes back to the lead.

### Key Entities

- **Slice**: a group of functions moved together, with its own MG id, planted inputs, side-by-side evidence and kept-in-Python list.
- **Planted input**: a dev or synthetic fixture under tests/. No private MidiGenesis-tmp or MidiGenesis-out data is used.

### Kept in Python (filled per slice)

| Path | Reason | Slice |
|------|--------|-------|
| (none yet) | | |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each slice, 100% of its planted inputs give byte-identical outputs on the old and new paths. Time fields are excepted only where listed by name.
- **SC-002**: mcp.chart_cli_parity and every core.experiment_* and review test pass with zero test edits.
- **SC-003**: After the final slice, experiment.py and morph_stdio.py are each within the readable-Python limit, measured as non-blank lines of 120 or fewer.
- **SC-004**: Music's nightly morph and experiment runs give the same output bytes before and after each slice on a planted dev song.

## Assumptions

- The lead allocates the slice ids (US1-US4) by splitting the MG-3696 ledger row. This agent does not allocate ids.
- Byte-identity covers files and stdout JSON. Stderr wording is not compared unless a test reads it.
- Owner amendment 2026-12-06 (CLAUDE.md, "add more c++ code to simplify the python scripting") governs. It requires each move to be proven equivalent on dev, synthetic and planted inputs before the old Python goes.
