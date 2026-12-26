# Feature Specification: A cap never changes what is sent before the cap point (MG-1350)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1350-mg-1350-privacy-provider-experiment-runner-mg-evidence-system-guard`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1350 (CAP-0064; units R-IDEA-42631:res1, R-IDEA-42720:res1), experiment runner (mg_evidence), actor
system, capability guard, class privacy-provider-consent-spend, started under owner decisions 311 and 323. AC-1 "check
capped run equal uncapped prefix": the requests of a capped run equal the uncapped run's requests up to the cap. Test
`backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref` [fail: a cap changing prompts before the cap point].

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the check know the two runs are the same cell? → A: From the `settings` line each fullsong checkpoint
  starts with: every field must be equal except the cap-only fields `song_cap_usd` and `budget_profile_sha256`; there is
  no option to declare a cell by hand (conservative: an unreadable identity refuses, never passes).
- Q: Which recorded runs can the check read? → A: Fullsong checkpoints only (the command whose checkpoint has a settings
  line and window keys); a checkpoint of another command is refused with `evidence.cap_prefix.unsupported`.
- Q: Which record holds the cap point, the checkpoint or the wire log? → A: The checkpoint alone (decided while
  planning, after reading the client): each request has a `dispatch` line (key, request digest) followed by an `answer`
  or a `failed` line (code, sent-or-not); the cap point is the 1-based dispatch position of the first `failed` line that
  was not sent and carries a cap code. The compared requests are the dispatch lines before it; the refused request's
  own dispatch line is not compared. The wire log is not read. A paused or resumed run (a `paused` line, more than one
  settings line, or one key dispatched twice) is refused with `evidence.cap_prefix.resumed`.
- Q: May the uncapped run carry a cap of its own? → A: Yes, if its own cap point (if any) lies after the capped run's
  prefix; otherwise it is not long enough and the check fails with `evidence.cap_prefix.longer`.
- Q: What are the exit codes and output forms? → A: The evidence tool's usual ones: 0 pass, 5 fail, 7 refused, 3
  unreadable file, 2 usage; a text report, or `--json` with schema `mg.evidence.cap_prefix/1`.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6). The answers write down what is built at c4f3744e99; each is a
reversible lead decision (no one asked).

- Q: Which refusal code does the per-song cap give, so that it counts as a cap point? → A: It has no code of its own in
  this check. The check counts exactly four kinds of code as a cap: every `budget.*` code, every `keyring.*` code,
  `real.prompt_over_price_limit` and `gen.cap_exceeded`; a per-song cap counts only through the code its refusal carries,
  which must be one of these. Any other code is not a cap point.
- Q: How is "a reader can tell from the report alone" measured? → A: In every case of SC-001 the report itself states pass
  or fail, the cap point, the cap code and the prefix length, and on a fail the first differing position with both sides'
  key and digest; a reader needs no other file to tell whether the cap changed anything before it stopped the run.

## Background

Paid experiment runs are given a spend cap. A cap must only decide *when* a run stops; it must never change *what* the
run sends before it stops. If a capped run wrote a different prompt, granted a smaller output limit or reordered its
windows because it "knew" money was short, the songs made under a cap would no longer be comparable with the songs made
without one, and a study arm with a tighter cap would be a different treatment, not a shorter run of the same one.

Every run of the paid-run client already writes a checkpoint with one dispatch line per request (the request's window
key and the audit digest of the request: model, output limit, schema, system text and turns), followed by its answer
or a failure line with the refusal code and whether anything was sent (a request the cap stopped was not sent). Nothing today compares
a capped run with an uncapped run of the same cell. This feature adds that comparison as a read-only check of the
evidence tool.

**Who runs what**: the paid runs that produce real records are owner- or operator-run only, under their consented
lanes, and never by an agent. This feature delivers only the check and its tests: the check reads two recorded runs
(made in mock mode for the tests, with planted records) and never starts a run, a provider, a model or a network
connection.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prove a capped run is a prefix of the uncapped run (Priority: P1)

A researcher has two recorded runs of the same cell (same brief, seed, settings and order): one under a cap that
stopped it, one without a cap (or with a cap it never reached). The check reads both runs' checkpoints in order, finds the cap point (the first request the cap refused), and confirms that every request
the capped run sent before that point is identical, in the same position, to the uncapped run's request.

**Why this priority**: AC-1; it is the whole capability.

**Independent Test**: two planted mock run folders whose dispatch digests agree up to the cap point; the check passes
and names the cap point. A copy whose digest differs at position 2 (before the cap point 4) fails and names position 2.

**Acceptance Scenarios**:

1. **Given** a capped run with 3 dispatched requests and a cap refusal on the 4th, and an uncapped run with 7 dispatched
   requests whose first 3 keys and digests are the capped run's, **When** the check runs, **Then** it passes (exit 0),
   reports cap point 4, prefix length 3 and the refusal code.
2. **Given** the same pair but the capped run's 2nd request digest differs (a prompt or output limit changed by the cap),
   **When** the check runs, **Then** it fails (exit 5, `evidence.cap_prefix.differs`), naming position 2, the key, and
   which side has which digest, and nothing else is written.
3. **Given** the same pair but the capped run's 2nd request has a different window key (windows reordered), **When** the
   check runs, **Then** it fails with `evidence.cap_prefix.differs` naming position 2 and both keys.
4. **Given** a capped run with more dispatched requests than the uncapped run, **When** the check runs, **Then** it fails
   with `evidence.cap_prefix.longer`.

---

### User Story 2 - Refuse a pair that cannot prove anything (Priority: P1)

The check must not pass on a pair that is not a capped/uncapped pair of one cell: a "capped" run that never hit its cap,
a pair from different cells, an uncapped run that was itself cut short before the cap point, or records that are
damaged.

**Why this priority**: a check that passes on the wrong input would be a false proof.

**Independent Test**: planted pairs for each refusal below.

**Acceptance Scenarios**:

1. **Given** a "capped" run whose checkpoint has no unsent cap refusal, **When** the check runs, **Then** it refuses (exit 7,
   `evidence.cap_prefix.no_cap_point`) and says the run did not stop on its cap.
2. **Given** checkpoints whose settings lines differ in a field other than the cap-only fields (for example the seed), **When** the check runs, **Then** it refuses
   with `evidence.cap_prefix.cell_mismatch`.
3. **Given** an uncapped run with fewer dispatched requests than the capped run's prefix, **When** the check runs,
   **Then** it fails with `evidence.cap_prefix.longer` (the uncapped run is not long enough to compare).
4. **Given** a dispatch line that is not valid JSON, lacks a key or digest, or a file that does not end with a line
   break, **When** the check runs, **Then** it refuses with `evidence.cap_prefix.damaged` naming the file and line.
5. **Given** a path under the sealed holdout, **When** the check runs, **Then** it refuses before opening anything
   (`evidence.refused.*`, the existing registered-input refusal).
6. **Given** a capped checkpoint with a `paused` line (or two settings lines, or one key dispatched twice), **When** the
   check runs, **Then** it refuses with `evidence.cap_prefix.resumed`.
7. **Given** a checkpoint with no settings line, of another command, or of a tool-loop run, **When** the check runs,
   **Then** it refuses with `evidence.cap_prefix.unsupported`.

### Edge Cases

- A cap point at the first request (nothing sent under the cap): prefix length 0, the check passes trivially and says so
  (`prefix 0`), so a reader sees there was nothing to compare.
- A request the capped run dispatched but has no answer or failed line for (uncertain: the run ended while it was in
  flight) can only be the run's last line, since the client stops after it; such a run has no cap point after it and
  is refused with `evidence.cap_prefix.no_cap_point`. Nothing this check does resends or starts anything.
- A paused or resumed run (a `paused` line, more than one settings line, or one key dispatched twice) is refused with
  `evidence.cap_prefix.resumed`: only single uninterrupted runs are compared.
- Mock records are labelled mock in the report; a mock pair proves the rule for the code path only and is never counted
  as a real model's evidence.
- Which refusal codes count as a cap: exactly the budget refusals (`budget.*`), the key-ring limits (`keyring.*`), the
  price limit refusal (`real.prompt_over_price_limit`) and the tools-study cap (`gen.cap_exceeded`). The per-song cap has
  no code of its own here: it counts only when its refusal carries one of these codes (Clarification 2026-12-25). Any other
  stop (a provider error, a content refusal, a record write failure) is not a cap point.
- A tool-loop run (its checkpoint holds `loop_dispatch` lines, one CLI or tool loop per unit) has no per-request digest
  and is refused as `evidence.cap_prefix.unsupported`; a loop-level comparison would need a new id.
- Older checkpoints without a settings line, or another command's checkpoint: refused with
  `evidence.cap_prefix.unsupported`; the check never declares or guesses an identity.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence tool MUST offer a read-only check that takes a capped run and an uncapped run (each its
  checkpoint) and decides whether the capped run's dispatched requests are, in order, equal to the uncapped
  run's first requests up to the cap point.
- **FR-002**: The cap point MUST be the 1-based position, among the capped run's checkpoint dispatch lines, of the request
  whose `failed` line is the first one marked not sent with a cap code (Edge Cases list); the compared requests are the
  dispatch lines before that position; a capped run with no such line MUST be refused (`evidence.cap_prefix.no_cap_point`).
- **FR-003**: Two requests are equal when both their window key and their request digest are equal; the digest is the
  one the run recorded (it covers model, output limit, schema, system text and turns), never recomputed from content.
- **FR-004**: The check MUST fail (exit 5) on the first differing position (`evidence.cap_prefix.differs`) or when the
  capped prefix is longer than the uncapped run or the uncapped run's own cap point is at or before the end of that
  prefix (`evidence.cap_prefix.longer`), naming the position, the keys and the
  digests, and pass (exit 0) otherwise, reporting the cap point, the prefix length, the cap refusal code and the mock
  label.
- **FR-005**: The check MUST refuse (exit 7) a pair of different cells (`evidence.cap_prefix.cell_mismatch`: settings
  lines differ outside `song_cap_usd` and `budget_profile_sha256`), a resumed run (`evidence.cap_prefix.resumed`), a
  checkpoint without a settings line or of another command (`evidence.cap_prefix.unsupported`) and damaged records
  (`evidence.cap_prefix.damaged`), and every path the registered-input refusals refuse, before reading it.
- **FR-006**: The check MUST be read-only: it writes nothing except its report to standard output (text, or `--json`
  with schema `mg.evidence.cap_prefix/1`; exit 0 pass, 5 fail, 7 refused, 3 unreadable, 2 usage),
  starts no program, reads no environment variable or credential, and makes no network connection.
- **FR-007**: The report MUST hold keys, digests, positions and codes only: no prompt, response, request id, key
  label, account or absolute path.
- **FR-008**: Records without the fields this check needs MUST take the old route: the check refuses them with a code
  that says what is missing; it never guesses a cap point or an identity.
- **FR-009**: Tests MUST use planted run folders and mock-made records only, with zero outbound connections; mock
  records never count as a real model's evidence.

### Key Entities

- **Run record pair**: the capped run and the uncapped run of one cell, each a checkpoint (one settings line; per request a
  dispatch line with key and request digest, then an answer line or a failed line with code and sent-or-not).
- **Cap point**: the 1-based position of the first request the cap refused in the capped run.
- **Prefix verdict**: pass or fail, the cap point, the prefix length, the first differing position (if any) with both
  sides' key and digest, and the mock label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted equal pair the check passes; on each of 3 planted defects before the cap point (changed
  digest, changed key, longer capped run) it fails and names the right position, 3 of 3.
- **SC-002**: On each of 6 planted invalid pairs (no cap point, cell mismatch, damaged line, sealed path, paused run,
  checkpoint without settings) it refuses with the right code, 6 of 6, and nothing is written.
- **SC-003**: The test run makes 0 outbound connections and starts 0 provider processes.
- **SC-004**: A reader can tell from the report alone whether the cap altered anything before it stopped the run: in 100%
  of the SC-001 cases the report states pass or fail, the cap point, the cap code and the prefix length, and on a fail the
  first differing position with both sides' key and digest.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, SC-001. Fail case "a cap changing prompts before the cap point" → acceptance
  scenario 1.2 and SC-001. Input validity → User Story 2, FR-005, FR-008, SC-002. Privacy and offline → FR-006, FR-007,
  FR-009, SC-003.

## Assumptions

- The paid-run client's checkpoint lines are the record of what was sent; this
  feature reads them and changes neither the client nor its records.
- Making the real capped/uncapped pairs is operator work on consented lanes (owner- or operator-run, never an agent);
  how many pairs a study needs is research's call.
- A cell's identity is the fullsong checkpoint's settings line (brief id and digest, seed, variant, model, windows and
  the other recorded settings), minus the cap-only fields.
