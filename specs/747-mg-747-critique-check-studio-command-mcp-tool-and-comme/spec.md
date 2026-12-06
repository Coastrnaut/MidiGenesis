# Feature Specification: Critique-check studio command, MCP tool and commentary guard

**Feature Branch**: `feat/mg-747-804-critique-check`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-747 (R6-159) Critique-check studio command, MCP tool and commentary guard. Theme T27
(Critique and explanation faithfulness); informs paper reasons C04-R3, C06-R4, C06-R1 (moves no claim reason). People
and agents see which critique statements the measurements back. Basis: Jacovi and Goldberg 2020,
doi:10.18653/v1/2020.acl-main.386; Min et al. 2023 (FActScore), doi:10.18653/v1/2023.emnlp-main.741. Acceptance:
planted contradicted statements in mock commentary are marked and counted; supported ones are unchanged; the MCP tool
`evaluate_critique_support` is read-only and in no role's propose set without review; outcomes and exit codes follow
the R6-061 table. Failure that must be detectable: a contradicted statement is shown unmarked, or a supported statement
is altered. Tests: cli.r6_critique_check, mcp.r6_critique_check, core.r6_commentary_guard."

## Clarifications

### Session 2026-12-06

- Q: Are contradicted or unsupported statements removed or marked? → A: Mark; removal would hide evidence of the model's behaviour.
- Q: Does the guard block a run? → A: Never blocks a run; the mark and count are advisory.
- Q: Is the MCP tool added to the in-app role tool sets? → A: The MCP tool is available to Claude Code; adding it to in-app role subsets stays within the 20-tool cap and is a separate decision.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check a critique against measured facts from the command line (Priority: P1)

A person, an agent or an experiment script has a critique (provider commentary, an independent-critic text, a stored
critique) and the measured facts it should rest on. They run `midigenesis_ws studio critique check --critique <file>
--facts <file>` (or `--song <mgl>`, which measures the song itself) and get, per atomic statement, its support label
(supported, contradicted, unsupported, not checkable), the reason and the fact it was compared with, the counts per
label, and an outcome: `all_supported` when no statement is contradicted or unsupported, else `unsupported_present`.

**Why this priority**: this is the shipped instrument E48 and the paper's critique-faithfulness reasons use; without
it the splitter and matcher are library code only.

**Independent Test**: `cli.r6_critique_check` runs the command on planted critiques and facts.

**Acceptance Scenarios**:

1. **Given** a critique whose every checkable statement agrees with the facts, **When** `studio critique check --critique
   c.txt --facts f.json --json` runs, **Then** it exits 0 with `result.outcome` `all_supported`, the statement map and
   counts with 0 contradicted and 0 unsupported.
2. **Given** a critique with one statement whose number differs from its fact beyond the stated precision, **When**
   checked, **Then** it exits 0 with `result.outcome` `unsupported_present`, that statement labelled `contradicted`
   with reason `number`, and the contradicted count 1.
3. **Given** a critique as JSON (`{"text": ...}` or a list of findings with `text`), **When** checked, **Then** the
   result equals the check of the same text given as plain text.
4. **Given** `--song <mgl>` instead of `--facts`, **When** checked, **Then** the facts are measured from the song
   (registered metric values and the independent critic's located findings with the song's sections) and the facts
   used are listed in the result.
5. **Given** a missing critique file, **When** checked, **Then** exit 3 (io); **Given** a facts file that does not parse,
   **Then** exit 4 (parse); **Given** neither or both of `--facts` and `--song`, **Then** exit 2 (usage).
6. **Given** the same inputs twice, **When** checked, **Then** stdout is byte-identical.

---

### User Story 2 - Agents check a critique through MCP (Priority: P1)

An agent using the MidiGenesis MCP server calls the read-only tool `evaluate_critique_support` (registry name
`evaluate.critique_support`) with critique text and either a facts object or an opened project, and gets the same
statement map, counts and outcome as the studio command.

**Why this priority**: Claude Code and other MCP clients review critiques through tools, not the shell.

**Independent Test**: `mcp.r6_critique_check` calls the tool through the real MCP server.

**Acceptance Scenarios**:

1. **Given** critique text and facts, **When** the tool is called, **Then** its structured result equals the studio
   command's result fields (statements, matches, counts, outcome) for the same input.
2. **Given** the tool registry, **When** inspected, **Then** the tool is registered read-only, changes nothing, and no
   role's tool subset (the in-app role propose sets) contains it.
3. **Given** input without critique text, **When** called, **Then** a schema error is returned and nothing changes.

---

### User Story 3 - Provider commentary and critic diffs are marked, never silently removed (Priority: P1)

When the studio's critique asks an enabled provider (mock or replay in tests) for commentary over the critic's
findings, or for an MGL statement diff with `expected` claims, the commentary guard checks every statement against the
facts of that critique. Contradicted and unsupported statements are marked as such in the critique output, with their
label and reason; supported and not-checkable statements are shown unchanged; the counts per label go into the
critique record (the audit of the critique). Commentary that claims listening is still rejected as today.

**Why this priority**: a contradicted statement shown unmarked would present unsupported text as measured.

**Independent Test**: `core.r6_commentary_guard` runs the critic with planted mock commentary.

**Acceptance Scenarios**:

1. **Given** mock commentary with one planted contradicted statement and two supported ones, **When** the critique
   runs, **Then** the contradicted statement carries a visible mark naming its label and reason, the counts show 1
   contradicted and 2 supported, and the two supported statements are byte-identical to the commentary text.
2. **Given** faithful mock commentary, **When** the critique runs, **Then** no statement is marked and the marked text
   equals the commentary.
3. **Given** commentary with a statement naming an unknown metric, **When** the critique runs, **Then** it is marked
   unsupported, never removed.
4. **Given** commentary that claims listening, **When** the critique runs, **Then** it is rejected as before and no
   guard result is attached.
5. **Given** a critic diff whose `expected` text states a claim, **When** the diff is checked, **Then** each change
   carries the label of its expected claim; nothing is applied.
6. **Given** a `studio critique run --critic role` with mock commentary, **When** recorded, **Then** the record holds
   the guard counts.

### Edge Cases

- Empty critique text: no statements, outcome `all_supported`, counts all 0.
- Only taste or advice statements: every statement `not_checkable`, outcome `all_supported` (no claim is unsupported).
- Several located facts of the same metric in different sections: a located statement is compared with the located
  fact in the section it names (or whose bars contain its bar span); only when none matches is the first located fact
  used (then `contradicted/locator`).
- A critique file larger than 1 MiB: refused as usage (exit 2), nothing read further.
- A `--song` that does not parse or validate: exit 4 or 5 per the R6-061 table.
- The guard never blocks a run: a guard failure leaves the commentary unmarked with the guard state `unchecked`, never
  drops it silently.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws studio critique check` MUST take `--critique <file>` (plain text, or JSON: a string, an
  object with `text`, or an array of objects with `text` joined in order) and exactly one of `--facts <file>` (the
  MG-701 per-song facts shape `{facts: [...], sections: [...]}`) or `--song <mgl>`; output the studio envelope with
  `result` holding `schema` (`mg.critique.check/1`), `statements`, `matches`, `counts` (supported, contradicted,
  unsupported, not_checkable, total), `outcome` (`all_supported` | `unsupported_present`), `facts_source` (`file` |
  `song`) and, for `--song`, the facts used.
- **FR-002**: Exit codes follow the R6-061 table only: a completed check exits 0 whatever its outcome; usage errors 2
  (`studio.usage.*`), unreadable files 3, unparsable JSON or MGL 4, an invalid song 5. No new numeric code.
- **FR-003**: The check is batchable through `studio run --script` (it is a registered read-only studio command).
- **FR-004**: The MCP tool `evaluate.critique_support` (shown to clients as `evaluate_critique_support`) MUST be
  read-only, take `critique` (string, required) and either `facts` (object) or an opened project/candidate target, and
  return the same `statements`, `matches`, `counts` and `outcome` as FR-001; it serialises the core guard only.
- **FR-005**: The MCP tool MUST NOT be added to any in-app role's tool subset; a test checks that no role subset holds
  it (adding it later is a separate reviewed decision within the 20-tool cap).
- **FR-006**: The commentary guard MUST check provider commentary and critic-diff `expected` claims against the facts
  of the critique (registered metric values of the score, the critic's findings as located facts with the score's
  sections) and attach per statement its label, reason and fact; contradicted and unsupported statements are marked in
  a marked copy of the commentary (`[contradicted: <reason>]` or `[unsupported: <reason>]` after the statement); the
  commentary as received is kept unchanged beside it; nothing is removed.
- **FR-007**: The critique record of `studio critique run` (the workspace event) MUST carry the guard counts when a
  commentary was checked.
- **FR-008**: Listening claims stay rejected exactly as before; the guard runs only on accepted commentary.
- **FR-009**: The guard is advisory and never blocks or fails a run; a guard error leaves state `unchecked`.
- **FR-010**: Offline only: zero outbound connections, 0 USD; the guard and both front ends contact no provider; mock
  and replay providers in tests are labelled mock and never counted as real models. The core stays Qt-free (configure
  link check and `governance.qt_free_core`).
- **FR-011**: Output MUST be byte-identical across runs for the same input (sorted keys, no clock or path).
- **FR-012**: Evidence: the logs of `cli.r6_critique_check`, `mcp.r6_critique_check` and `core.r6_commentary_guard`,
  and the golden result `tests/r6/critique/check/golden-check.json` compared by `cli.r6_critique_check`.

### Key Entities

- **Check result**: schema, statements (splitter output), matches (matcher output), counts, outcome, facts source,
  facts used.
- **Commentary guard result**: state (`checked` | `unchecked`), statements, matches, counts, marked text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted mock commentary every contradicted or unsupported statement is marked (0 unmarked) and
  every supported statement is byte-identical to its source text (0 altered).
- **SC-002**: The studio command and the MCP tool give equal results on every planted input.
- **SC-003**: A completed check exits 0 in 100% of planted cases; each bad-input class exits with its table code.
- **SC-004**: Two runs give byte-identical output.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(cli\.r6_critique_check|mcp\.r6_critique_check|core\.r6_commentary_guard)"`
  passes (3 tests).

## Assumptions

- MG-723 (splitter) and MG-741 (matcher) are merged into this branch (from feat/mg-721-741-stats-critique) but not yet
  recorded on main; the feature builds on them with a divergence note.
- MG-731 (`studio critique run|list|show`) is on main; this feature adds the `check` verb in its own file.
- The facts of `--song` mode are product facts (registered metrics and critic findings); E48 uses `--facts` with the
  MG-701 facts file.
