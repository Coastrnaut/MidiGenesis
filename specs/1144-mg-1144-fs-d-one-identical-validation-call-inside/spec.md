# Feature Specification: FS-D, one identical validation call inside the fullsong window loop

**Feature Branch**: `round8/specs` (spec folder `specs/1144-mg-1144-fs-d-one-identical-validation-call-inside`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1144 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "FS-D"; research
table row B5; priority P1; batch S1). Steer §6: "One identical validation call inside the existing fullsong window
loop, after every draft, in both arms. Not a GEN tool or a second route." Slices: D1 shared validator with a frozen
issue-text hash; D2 a strict P+ flag (full issue code, path and message, deterministic order, at most 20 lines); D3
negatives. Research sources (research/paper): b19-study400-design-v2.md §2.1-2.2 and §2.10 (arm P+ `plan_feedback`,
the shared feedback turn, the extended request-hash test), b9-fullsong-route-handoff.md R11-R12, b70 T07. Predecessors:
MG-1133 (FS-B study inputs: brief, form, `--tool-turns`, matched prompts) and MG-1101 (final turn without tools,
counted inside the per-attempt request bound).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What counts as a "draft" in arm T, where the model can also pass drafts to `window_check_draft`? → A: A draft is
  an answer the model gives as the window's result: the final text of a request in P and P+, the final text of the tool
  loop (or of the MG-1101 final turn) in T. A draft passed to `window_check_draft` is a tool call, not a draft, and is
  not counted in FR-010.
- Q: When does a build whose issue-text format hash differs from the frozen value refuse to run? → A: Only when the run
  pins the expected hash with a strict `--issue-text-sha256 HEX` option (the study protocol always sets it); then a
  mismatch exits 7 (refused; exit code per the lead decision below) before anything is sent. Without the option the hash is only recorded, so default runs stay
  byte-identical (FR-011).
- Q: What exact order do the issue lines follow? → A: A stable sort by code, then path, then message (byte order),
  applied after the validator returns, so the order does not depend on the validator's internal order; then cut to 20.
- Q: Does the P+ feedback turn tell the model how many issues were cut? → A: No; the turn holds the frozen sentence and
  at most 20 lines, as the check tool does, so P+ and T see the same text; the full count is recorded in `result.json`
  only.
- Q: Does `--variant offline` stay accepted? → A: Yes; it is the existing native variant (no provider, used by dry
  runs), so FR-007 lists it beside the three study arms; it has no drafts and no validation calls.
- Q: Do default runs gain the new `result.json` fields? → A: No; the `fsd` block is written only in study mode (P+ or a
  new option given), so default results stay byte-identical (FR-010, FR-011). The only default-visible change is the
  deterministic order of `window_check_draft` issue lines (FR-011 exception), because one shared formatter serves the
  route, P+ and the tool (FR-003).
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table: a malformed option value stays a usage
  error (exit 2); a pinned `--issue-text-sha256` that differs from the build's format hash is a refusal (exit 7); 1 is
  only an internal error. This replaces the earlier exit 2 for the hash mismatch. Mock runs pause in quiet windows
  under the one machine-wide convention (the marker file `.claude/worktrees/build-tokens/quiet-window` in the main
  checkout, MG-1145 and MG-1152).

### Session 2026-12-21 (lead's review of ledger criterion 2)

The criterion reads: "While repairing a window show previous answer and specific failing location, preserve unchanged notes and
base-snapshot identity, and differentiate generator output, explicit tool selections, determin". The ledger text is cut off
there; no longer copy was found on main or research/paper.

- Q: Who must see the previous answer and the location? → A: The model. It is the one that repairs the window. The person
  gets the same lines from the run record (FR-015).
- Q: Was that met? → A: The previous answer was (P+ sends the rejected draft back; T's own tool call stays in its
  transcript). The location was not. The privacy layer replaces the JSON path of every issue line with `[path]`, in both
  arms, so neither arm saw which note was wrong.
- Q: Can a musical place be sent under the unchanged privacy rule? → A: Yes. Section, track, bar and beat in words are not a
  path. The rule still replaces the track name by its alias, the same way in both arms. So each line now ends with the
  place of the note it is about (FR-014).
- Q: The issue-text hash was frozen. May it change? → A: Yes, now (reversible default). The feature is not recorded yet and no file on main or research/paper names the old hash f3e8ba12. From the first
  recorded pass on, a change is a new MG id as before.
- Q: Does the repair turn between attempts show them too? → A: No, and this feature must not change that: it is codes-only
  in every arm by design (Assumptions, FR-011), and arm P is the study's codes-only arm. See Proposed split.

## Proposed split (2026-12-21, for the lead; no id allocated)

These parts of ledger criterion 2 are not met by this feature:

1. **Repair turn between attempts.** It carries codes only: no previous answer, no place. This is every repair in arm P, and
   the repair after a rejected final answer in T or after N rejected drafts in P+. Proposed: one option, off by default,
   that adds the previous answer and the shared issue lines to that turn in every arm. Research must rule first, because it
   changes what arm P is.
2. **Unchanged notes.** The song and the base version are safe (every draft is checked against the same base version, and a
   rejected draft leaves nothing behind; `fullsong.fsd_record`). Nothing compares a repaired answer with the previous one,
   so a model that also changes correct notes is not noticed. Proposed: record the notes that differ between two drafts
   beyond those the issues name.
3. **Origin of the notes.** The record separates native windows from model windows (`native`). It does not separate generator
   output, explicit tool selections and the rest of the cut-off list. Proposed: restore the full criterion text, then
   record the origin per window.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who needs the tools study's arms to differ only in what the protocol says, and the
engineering lead, who runs the full-song route on mock and local providers before any paid send. Today the full-song
window loop checks each final answer once per attempt and sends only the issue codes to the next repair attempt
(`fsw:412-415`). Arm T can also call the `window_check_draft` tool, which runs the same check but returns full issue
lines, so only T gets full validator text inside an attempt. The study's primary contrast (T vs P+) needs the same
validator text available in both arms.

### User Story 1 - Every draft gets the same validation call in every arm (Priority: P1)

After every draft the model gives inside a window attempt, the route runs one validation call. It is the same check,
with the same inputs and the same issue-text format, whatever the arm.

**Why this priority**: it is the contract itself (steer §6); without it the arms are not comparable.

**Independent Test**: `fullsong.fsd_same_call_both_arms` on the mock adapter with a 2-window form: a spy on the
validator counts exactly one call per draft in each arm, and the issue text produced for the same planted draft is
byte-equal across arms; the transport spy counts 0 real sends.

**Acceptance Scenarios**:

1. **Given** a mock window where the model's first draft is invalid and the second is valid, **When** the window runs
   in arm P+ and in arm T, **Then** the validator is called once per draft in each arm (2 calls per window), and the
   issue text for the invalid draft is byte-equal in both arms.
2. **Given** arm T calls `window_check_draft` on a draft, **When** that same draft is later given as the answer,
   **Then** the tool's issue lines and the route's issue lines for it are byte-equal (same validator, same text).
3. **Given** arm P (plan_only) on the same window, **Then** the route still runs the same validation call after every
   draft; only the feedback to the model differs (codes in the repair turn, as today).

---

### User Story 2 - The P+ arm gets the full issue text as a plain turn (Priority: P1)

A new variant `plan_feedback` (arm P+) gives the model no tools. When a draft is rejected inside an attempt, the route
sends back the validator's issue lines as one plain user turn, so P+ gets the same validator text as T, at the same
per-attempt request bound.

**Why this priority**: D2; the primary contrast is T vs P+.

**Independent Test**: mock run `--variant plan_feedback` with a script that answers invalid, then valid: the second
request of the attempt carries the feedback turn with the full issue lines (code, path, message) in the frozen order;
a first draft that is accepted gives exactly one request.

**Acceptance Scenarios**:

1. **Given** a rejected draft with 25 issues, **When** the feedback turn is built, **Then** it holds the first 20 issue
   lines in the deterministic order (FR-005), each with code, path and message, inside the frozen feedback sentence.
2. **Given** the per-attempt bound N (MG-1133 `--tool-turns`, with the MG-1101 final turn counted inside N), **When**
   every draft is rejected, **Then** P+ sends at most N requests in the attempt (the Nth carries the same feedback
   sentence, whose "answer again" asks for the final answer; no extra text), and then moves to the next repair attempt as today.
3. **Given** a first draft that is accepted, **Then** it is final and no feedback turn is sent.
4. **Given** a rejected draft with a wrong pitch and an unknown track, **When** the model is asked again in P+, or reads the
   check tool's result in T, **Then** the text that is really sent names the number, section, bar and beat of each wrong
   note, and the alias of its track when the song has that track; in P+ the rejected draft stands before it.
5. **Given** `--variant` with any value other than `plan_only`, `plan_feedback` or `tool_use`, **Then** the run exits 2
   with a message naming the allowed values, before anything is read or sent.

---

### User Story 3 - The validator and its text cannot drift between arms (Priority: P1)

The issue-text format has a frozen hash, recorded in `result.json`. A changed format, or a second, arm-specific
validator, fails the check.

**Why this priority**: D1 and D3; a silent difference would bias the study.

**Independent Test**: negatives in `fullsong.fsd_same_call_both_arms`: a planted arm-specific validator, a planted
change to the issue-text format, and a planted P+ feedback sentence that differs from the frozen constant each make the
test fail.

**Acceptance Scenarios**:

1. **Given** the issue-text format of this build, **When** the run starts, **Then** `result.json` records the
   issue-text hash, and a run pinned with `--issue-text-sha256` to a different value exits 7 with nothing sent.
2. **Given** a planted validator that differs for one arm, **When** the test runs, **Then** it fails naming the arm.
3. **Given** the extended request-hash test (b19 C7), **When** the `tools` list, the T-only sentence and the P+ feedback
   turns are removed, **Then** the first request of every attempt is byte-equal across P, P+ and T.

---

### User Story 4 - The metric part of the check tool can be turned off (Priority: P2)

A strict option turns off the metric measurement of `window_check_draft`, so in the study the tool returns only the
validation result, the same information P+ gets.

**Why this priority**: b19 §2.10 lists it under FS-D; without it T gets extra metric information.

**Independent Test**: mock T run with `--check-draft-metric no`: the tool output has no metric fields; `maybe` exits 2.

**Acceptance Scenarios**:

1. **Given** `--check-draft-metric no`, **When** T calls `window_check_draft`, **Then** the result has the accepted
   flag, outcome and issue lines only, and its issue lines equal the route's for that draft.
2. **Given** the option is absent, **Then** the tool behaves as today (byte-identical outputs on the mock run).

### Edge Cases

- A draft that is not valid JSON: the issue line is the existing `ingest.json` line, the same text in every arm.
- A draft with no issues but a scope violation detected later by the batch: out of scope; the validator call is the
  same per-draft check only.
- The MG-1101 final turn returns an invalid draft: it is validated once like any other draft; no further turn.
- A budget refusal or uncertain request in the middle of an attempt: the validator is not called for a draft that was
  never received; the window outcome follows MG-1079/MG-1134.
- Windows not sent to the provider (native fill): no draft, no call.
- Default run with no new options: requests, results and recorded fixtures are byte-identical to the build before this
  feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The full-song window loop MUST run exactly one validation call after every draft received inside a window
  attempt, in every arm (plan_only, plan_feedback, tool_use).
- **FR-002**: The call MUST be the same check in every arm, with the same song version, window scope and draft as
  inputs; no arm-specific validator, and no second route or GEN tool performs it. A validator override may exist only
  as a test seam for the planted negative (SC-003) and MUST NOT be reachable from any CLI option.
- **FR-003**: The issue text MUST come from one shared formatter used by the route, the P+ feedback turn and the
  `window_check_draft` tool, so the same draft gives byte-equal issue lines everywhere.
- **FR-004**: The issue-text format MUST have a frozen hash (D1): the lower-case SHA-256 of the shared formatter's
  output for a fixed built-in canonical issue set, recorded in the `fsd` block of `result.json` (FR-010); when the run
  pins the expected hash with the strict `--issue-text-sha256 HEX` option (64 lower-case hex digits, else exit 2) and
  the build's format hash differs, the run MUST exit 7 (refused) before anything is sent.
- **FR-005**: Each issue line MUST carry the full code, path and message, and the place of FR-014 when there is one; lines MUST be in a deterministic order (a stable
  byte-order sort by code, then path, then message, applied after the validator returns) and MUST be cut to the first
  20; the full issue count is recorded in `result.json` only.
- **FR-006**: A new strict variant `plan_feedback` (P+) MUST send no tools; after a rejected draft it MUST send one
  plain user turn holding the frozen feedback sentence with the issue lines, up to the per-attempt request bound N
  (MG-1133). The same N bounds arm T, where the MG-1101 final turn without tools is counted inside N; P+ has no final
  turn of its own.
- **FR-007**: `--variant` MUST accept only `plan_only`, `plan_feedback`, `tool_use` and the existing native `offline`;
  any other value MUST exit 2 with a message naming the allowed values before anything is read or sent.
- **FR-008**: A strict `--check-draft-metric yes|no` option (default yes, today's behaviour) MUST turn off the metric
  part of `window_check_draft` when `no`; any other value exits 2 with a message before anything is read or sent. All
  three strict options (`--variant`, `--issue-text-sha256`, `--check-draft-metric`) are validated first, then the
  pinned hash is compared, all before the output folder, inputs, key file or provider are touched.
- **FR-009**: The three prompt constants MUST be quoted in `result.json`: the shared check sentence and the T-only
  sentence as fixed by MG-1133's matched prompts, and the P+ feedback sentence defined here verbatim (b19 §2.2): "The
  draft was checked and has these issues: <issue lines>. Fix them and answer again.", where `<issue lines>` is the issue
  lines joined with a newline; and the extended request-hash test MUST show the first request of every attempt byte-equal across the
  three arms once those differences are removed.
- **FR-010**: `result.json` MUST record per window and arm the number of validation calls and drafts, which must be
  equal. A draft is an answer given as the window's result (the final text of a request in P and P+, of the tool loop
  or the MG-1101 final turn in T); drafts passed to `window_check_draft` are tool calls and are not counted. These
  fields, the checks (FR-015), the issue-text hash (FR-004), the full issue counts (FR-005) and the quoted constants (FR-009) form one new
  `fsd` block written only in study mode: when the variant is `plan_feedback` or any of `--issue-text-sha256` and
  `--check-draft-metric` is given.
- **FR-011**: Runs without the new options and with variant `plan_only`, `tool_use` or `offline` MUST be byte-identical
  to the build before this feature (requests, results, recorded fixtures), with one stated exception: the
  `window_check_draft` tool (only offered with `--rich-tools yes`) returns its issue lines in the shared deterministic
  order of FR-005 instead of the validator's order, with the place of FR-014. No recorded fixture holds those lines.
- **FR-012**: All tests MUST use the mock adapter and the transport spy (0 real sends); no test reads a key file.
- **FR-013**: Issue lines and recorded `fsd` fields MUST contain only fixed validator text, codes, paths, numbers, the
  song's own track names, hashes and the quoted constants, never model text. A track name the draft invents is not
  repeated. The song's track names are already in the window keys of the record, and the privacy layer withholds them
  from what is sent.
- **FR-014**: An issue line about one added, removed or changed note, or one finding, MUST end with its musical place:
  ` (added note 2: section 0, track Piano, bar 3 beat 2 tick 120)`. The section number is the one in the window request; bar,
  beat and entry number count from 1; the tick is given only off the beat; parts that are not known are left out. The
  privacy rule MUST NOT change, and the text the model sees after it MUST be the same in P+ and in T's check tool.
- **FR-015**: The `fsd` record MUST hold, per window and draft in order, the outcome (accepted, summarized or quarantined) and
  the issue lines of its validation call, so a person can read why a draft was refused, also when it was not JSON.

### Key Entities

- **Draft**: one model answer given as the window's result inside an attempt (before acceptance); not a draft passed
  to the check tool.
- **Validation call**: one run of the shared check on a draft, giving an accepted flag, an outcome and issue lines.
- **Issue line**: code, path, message and musical place of one issue, in the frozen text format.
- **Feedback turn (P+)**: the plain user turn with the frozen sentence and up to 20 issue lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

SC-001 to SC-005 are measured by the `fullsong.fsd_*` tests (quickstart.md names the test per case); SC-006 by the existing
fullsong tests; SC-007 by `fullsong.fsd_location`; SC-008 by `fullsong.fsd_record`.

- **SC-001**: In the mock test, validation calls equal drafts in every arm (3 of 3 arms), with 0 real sends.
- **SC-002**: For every planted draft, issue text is byte-equal across route, P+ feedback turn and check tool.
- **SC-003**: 3 of 3 planted negatives fail the test with a named signal: the arm-specific validator by the arm whose
  issue text differs, the changed format by the issue-text hash mismatch, the changed feedback sentence by the constant
  mismatch.
- **SC-004**: The extended request-hash test passes for P, P+ and T on the 2-window mock form.
- **SC-005**: Invalid `--variant` and `--check-draft-metric` values exit 2 with 0 sends (2 of 2 cases).
- **SC-006**: Existing fullsong tests and recorded fixtures pass unchanged with no new options (FR-011, with its one
  stated exception).
- **SC-007**: For the two planted wrong notes, the request really sent in P+ and the check tool's result as sent in T both
  hold the exact place of each (2 of 2 notes, 2 of 2 arms), and P+ holds the rejected draft.
- **SC-008**: The record of the rejected draft and of the draft that is not JSON is byte-equal in all 3 arms, and the final
  song hash is the same with and without the rejected drafts (3 of 3 arms).

## Assumptions

- The mock adapter (MG-1127), the brief/form/turn-bound inputs and matched prompts (MG-1133) and the final turn
  (MG-1101) exist before implement; this feature builds on them and adds no second mechanism.
- The repair turn between attempts keeps today's codes-only text in every arm; FS-D changes only what happens inside an
  attempt.
- The fixed per-arm tool subset and the removal of `metrics_catalog` from the offered list belong to MG-1133 (fixed
  subset) and the GEN census (MG-1145); FS-D only makes the check tool's validation part identical and its metric part
  switchable.
- The frozen issue-text hash is fixed in this feature's tests; once this feature is recorded as passed, a format change is
  a new MG id, never an edit.
- Execution of mock runs pauses during quiet windows and never touches the frozen bin-root (steer §3).
