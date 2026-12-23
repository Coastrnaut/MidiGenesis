# Feature Specification: An edit isn't rejected only because the key estimate flipped

**Feature Branch**: `fix/mg-4237-key-flip`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-4237 — An edit isn't rejected only because the key estimate flipped. The brief re-check
measures the asked key with the notes-only key estimate; if the estimate leaves the asked key, the edit counts as broken and
is rejected, in the critique iteration and in the autonomous loop. The estimate names the asked key in only about half of our
finished songs. The person may have paid for that edit."

## Background

Before a revision is kept, every brief field the song met before it (tempo, metre, key, length, sections) is measured again
on the revised song (the brief re-check, MG-674). A field met before and not after breaks the re-check, and the revision is
rejected with `orch.recheck.broken`. The key field is decided by the notes-only key estimate only (MG-1054): the declared key
of the song never counts.

Research measured that estimate on 419 finished songs of one style (rp452-key-accuracy.md on research/paper, commit
5642565446, build 1996e5c352). It names the asked key in 215 of them (51%), and in 21 of 108 dorian songs. 62 of the 215
right answers lead the second key by a margin under 0.05, so a small edit can move the answer. Nobody listened to judge
whether the song or the estimate was wrong. So today a small edit that keeps the song in its key can be rejected because the
estimate's answer moved, and the person loses an edit that a provider may have been paid to write.

## Clarifications

### Session 2026-12-22

Autonomous run: each question was answered with the recommended option and recorded here as a reversible lead decision.

- Q: When the estimate leaves the asked key but the edit is kept, where does the person see the warning? → A: In the edit's
  record: the critique round's re-check record and the loop's re-check step, which `studio auto log` shows (`warning` and
  `key_check`). The `studio auto run` result itself does not change.
- Q: Is the key detail written for every edit, or only when the estimate left the asked key? → A: Only when it left the asked
  key under `scale_share_v2` (kept with a warning or rejected), so every other record stays byte-identical (FR-005, FR-009).
- Q: Does an edit that lowers the scale share while the estimate still names the asked key become a rejection? → A: No. The
  new rule only narrows rejections that `estimate_v1` makes; it never adds one (Assumptions).
- Q: How is "not lower" compared for the scale share? → A: Both shares are rounded to 6 decimals, as recorded, and the after
  value must be greater than or equal to the before value (FR-002).
- Q: Does `studio auto album` get the `--key-recheck` option in this id? → A: Yes (lead, 2026-12-22, replacing the first
  answer): `studio auto album` and `studio auto revise` take the same option as `studio auto run` (FR-007).

### Session 2026-12-22 (research's answer, agreed by the lead)

- Q: Which rule applies when no rule is named? → A: `estimate_v1`, everywhere (the three commands and every core default),
  so the recorded scripts of E29, E31 and E32 give the same results on old and new builds, unedited. The studio window and
  every new factory or song plan that uses this re-check name `scale_share_v2` (FR-001, FR-007).
- Q: How does a record say which rule was used? → A: It names the rule only when the new one is used (`key_check.rule`); a
  record without `key_check` means `estimate_v1` (FR-009, contract).
- Q: How does the person learn about the option when the old rule refuses an edit only because the estimate flipped? → A:
  The message to the person names `--key-recheck scale-share-v2` on standard error only; it is never written into a
  recorded field or into the JSON answer, which E29, E31 and E32 store and hash (FR-012; research's check, relayed by the
  lead on 2026-12-22).

### Session 2026-12-23

An independent reader found that no test fails when the studio window falls back to the old rule. Decided unattended with the
recommended defaults (reversible).

- Q: How is the studio window's rule guarded, when the window runs offline and an offline run asks no provider for a repair?
  → A: The album loop panel keeps the options of its last run for a check to read. A test starts the panel, takes those options, changes only the
  provider to the mock script whose repair flips the estimate, and asks that the repair is not refused for the key; the same
  run under `estimate_v1` must refuse it (FR-013, SC-006).
- Q: What does the acceptance "an edit isn't rejected only because the estimate flipped" mean on the command line? → A: It
  holds with `--key-recheck scale-share-v2` and in the studio window. Without the option the three commands still refuse such
  an edit, as before, and name the option on standard error (FR-001, FR-012; research and lead, 2026-12-22).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A small edit that keeps the key is kept, with a warning (Priority: P1)

A person runs the autonomous loop (`studio auto run`) or the critique iteration with a brief that asks for C major. A repair
changes a few bars. The song still declares C major, and as much of its note time lies in the C major scale as before, but
the notes-only estimate now names another key (for example A minor). Today the repair is rejected as "breaks brief.key". With
this feature, with the new rule named (`--key-recheck scale-share-v2`, or the studio window, which names it), the repair is
not rejected for that reason: the re-check keeps the key field and records a warning that names both estimates. Without the
option the old rule still applies, and the person is told the option that would keep such a repair.

**Why this priority**: this is the case that loses work and money today.

**Independent Test**: a mock-script run of `studio auto run --key-recheck scale-share-v2` whose repair keeps `KEY C_MAJOR` and every note inside C major
while the estimate leaves C major; `studio auto log` shows the re-check step kept with a warning, not `orch.recheck.broken`.

**Acceptance Scenarios**:

1. **Given** a brief asking for C major, a song that declares C major and that the estimate reads as C major, and the rule
   `scale_share_v2` named, **When** an edit
   keeps the declared key, does not lower the share of note time inside the C major scale and makes the estimate read another
   key, **Then** the key field is not broken, the edit is not rejected for the key, and a warning names both estimates.
2. **Given** the same edit, **When** the re-check runs under the old rule (estimate_v1, named or because no rule is named),
   **Then** the key field is broken as today (the planted fault: today's rule must fail the acceptance of scenario 1), the
   record is today's, and the message to the person names `--key-recheck scale-share-v2`.

---

### User Story 2 - An edit that really leaves the key is still rejected (Priority: P1)

A person's brief asks for C major. A repair moves notes out of the C major scale (the share of note time inside the scale
falls), or changes the declared key when nobody asked for that, and the estimate leaves C major. The repair is still
rejected, naming the key field, as today.

**Why this priority**: the re-check must keep protecting the asked key; the fix must not open a hole.

**Independent Test**: core re-check on the same song with (a) every note moved up 5 semitones, declared key unchanged, and
(b) the declared key changed to G major with the notes of story 1; both are rejected naming key.

**Acceptance Scenarios**:

1. **Given** a song meeting the asked key, **When** an edit lowers the share of note time inside the asked scale and the
   estimate leaves the asked key, **Then** the key field is broken and the edit is rejected.
2. **Given** a song meeting the asked key, **When** an edit changes the declared key to a key the brief did not ask for and
   the estimate leaves the asked key, **Then** the key field is broken and the edit is rejected.

---

### User Story 3 - The record says what the estimate did (Priority: P2)

When the estimate leaves the asked key during an edit, the record of the edit (the re-check result of the critique round, and
the re-check step of the loop's decision log read with `studio auto log`) holds the estimate before and after, the margin of
each, the share of note time inside the asked scale before and after, the declared key before and after, the rule used and
the outcome (warning or rejected).

**Why this priority**: the person and research can see why an edit was kept or rejected and judge the estimate later.

**Independent Test**: read the re-check record of the edits of stories 1 and 2 and check each named value.

**Acceptance Scenarios**:

1. **Given** the edit of story 1, **When** its record is read, **Then** it holds both estimates, both margins and both shares,
   and the outcome "warning".
2. **Given** the edit of story 2, **When** its record is read, **Then** it holds the same values and the outcome "rejected".

---

### User Story 4 - What was not affected is judged as today (Priority: P2)

A song without a declared key (for example a MIDI file without a key signature), a brief without a key, an edit after which
the estimate still names the asked key, and any run under the old rule are all judged exactly as today, and their records do
not change, with one exception: when the estimate leaves the asked key in a song without a declared key under
`scale_share_v2`, the edit is rejected as today and its record gains the key detail (FR-005). Recorded experiment results are not changed, and research paths can keep the old rule by naming its version.

**Why this priority**: the estimate, the metrics and the recorded experiments are frozen.

**Independent Test**: core re-check of these cases compared with the old rule: same statuses, same broken list, and the same
record text (but for the key detail in the one exception).

**Acceptance Scenarios**:

1. **Given** a song that does not declare its key, **When** an edit flips the estimate, **Then** the key field is broken as
   today.
2. **Given** a run that names the old rule version (estimate_v1), **When** any edit is re-checked, **Then** the result and its
   record are the same as before this feature.

### Edge Cases

- The estimate after the edit is tied or ambiguous (it names no single key): this counts as leaving the asked key, the same
  as today's rule, so the new rule decides.
- The estimate cannot be computed before or after (no pitched note, or all twelve pitch classes equally long): the key field is "not stated" as today; no warning.
- The estimate did not name the asked key before the edit: the field was not met before and is not protected, as today.
- The asked scale is a mode the theory library does not know: the share cannot be measured, so the edit is judged by the
  old rule.
- The song has no pitched note time after the edit: the share is not measurable and the edit is judged by the old rule.
- The edit changes the declared key to exactly the asked key: that counts as asked, not as an unasked change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The brief re-check MUST have two named rule versions for the key field: `estimate_v1` (today's rule, unchanged)
  and `scale_share_v2` (this feature). `estimate_v1` MUST be the rule wherever none is named (every command and core
  default). The studio window (the album loop panel) and every new factory or song plan that uses this re-check MUST name
  `scale_share_v2`.
- **FR-002**: Under `scale_share_v2`, when the key field would break under `estimate_v1` (the estimate named the asked key
  before the edit and not after), the field MUST NOT break when all of these hold: the song declares its key before and after
  the edit; the declared key after the edit equals the declared key before it, or equals the asked key; and the share of note
  time inside the asked scale after the edit, rounded to 6 decimals, is not lower than before it.
- **FR-003**: When FR-002 keeps the field, the re-check MUST give the field the status `kept_estimate_flipped` and MUST add a
  warning naming both estimates, both shares and the declared key, ending in "the edit is kept".
- **FR-004**: When the estimate leaves the asked key and any condition of FR-002 fails, the field MUST break as today, and the
  edit MUST be rejected with `orch.recheck.broken` naming key.
- **FR-005**: Whenever the estimate leaves the asked key during an edit under `scale_share_v2`, the re-check record MUST hold
  a key detail with: the rule, the estimate before and after, the margin of each (null when the estimate gives none), the
  share of note time inside the asked scale before and after (null when it cannot be measured), the declared key before and after, and the outcome (`warning` or
  `rejected`) with its reason.
- **FR-006**: The autonomous loop's re-check step MUST use the configured rule, record the key detail of FR-005 as
  `key_check` and the warning as `warning` in the step, keep the step's reason `kept` when nothing broke, and continue to
  selection.
- **FR-007**: `studio auto run`, `studio auto album` and `studio auto revise` MUST accept
  `--key-recheck estimate-v1|scale-share-v2` (absent: `estimate-v1`); any other value MUST be refused with exit 2 and the
  code `studio.usage.key_recheck` before anything is written. The album passes the rule to every track loop; revise to the
  re-check of every round.
- **FR-008**: The critique iteration MUST use the configured rule (default `estimate_v1`) and record the key detail and the
  warning in the round's re-check record.
- **FR-009**: Under `estimate_v1` (named or by default), and under `scale_share_v2` for every edit in which the estimate does
  not leave the asked key, the re-check result and its record MUST be byte-identical to today's. A run without the option
  MUST be byte-identical to the same run with `--key-recheck estimate-v1`. A record names the rule only when the new one is
  used; a missing `key_check` means `estimate_v1`.
- **FR-010**: The key estimate, the adherence instrument's values, the loop's own check values and any recorded experiment
  result MUST NOT change.
- **FR-011**: A song that does not declare its key (before or after the edit) MUST be judged by `estimate_v1`.
- **FR-012**: When `estimate_v1` refuses an edit only because of the key field (no other brief field or loop check broke)
  and `scale_share_v2` would have kept it, the message to the person MUST name `--key-recheck scale-share-v2`, once per
  refused edit, on standard error only. It MUST NOT appear in the command's JSON answer (not in `warnings` either) or in
  any recorded field (the re-check record, the loop step, the arm record or the album record): under the old rule the
  answer of `studio auto run`, `auto revise` and `auto album` is byte for byte what the code before MG-4237 gives. Under
  `scale_share_v2` the kept edit's warning stays in the answer and the record as FR-003/FR-006 say.
- **FR-013**: The studio window's album loop MUST run with `scale_share_v2`, and an automatic test MUST fail when it runs
  with any rule that refuses a repair only because the estimate flipped.

### Key Entities

- **Key rule version**: `estimate_v1` or `scale_share_v2`; chosen per run; recorded in the key detail.
- **Scale share**: the note time (duration) of pitched notes (all tracks except drums and percussion) whose pitch class is in
  the asked scale, divided by the note time of all pitched notes; rounded to 6 decimals.
- **Key detail**: the record of FR-005, present only when the estimate left the asked key under `scale_share_v2`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test song of story 1, 1 of 1 edits that keep the declared key and the scale share and flip the estimate
  is kept with a warning; under `estimate_v1` the same edit is rejected (the planted fault fails the acceptance).
- **SC-002**: In the test songs of story 2, 2 of 2 edits (share lowered; declared key changed without being asked) are
  rejected naming key.
- **SC-003**: Every record of stories 1 and 2 holds the 8 named values of FR-005 (rule, two estimates, two margins, two
  shares, outcome) and the two declared keys.
- **SC-004**: For the cases of story 4 except that one, 0 differences between the result and record under `scale_share_v2`, under
  `estimate_v1` and with no rule named; for the flip edit, 0 differences between `estimate_v1` named and no rule named.
- **SC-005**: Through `studio auto run` and `studio auto log`, the mock-script run of story 1 with
  `--key-recheck scale-share-v2` shows a re-check step with reason `kept`, no `orch.recheck.broken` and a warning; with
  `--key-recheck estimate-v1` the same run shows `orch.recheck.broken` naming brief.key. For each of `auto run`,
  `auto revise` and `auto album`, in a case where an edit is refused only because the estimate flipped, the answer without
  the option equals the answer with `estimate-v1` and the answer of a binary built before MG-4237, byte for byte, and
  standard error names the option (a planted answer with the hint in `warnings` fails); a bad value is refused with exit 2
  by all three commands.
- **SC-006**: With the options the studio window gives a run, 0 repairs of the key-flip fixture are refused only for the
  flipped estimate; with the same options under `estimate_v1` at least 1 is; with the window's rule taken out (planted) the
  test fails.

## Assumptions

- "Without being asked" means: the declared key after the edit is neither the declared key before it nor the asked key.
  The declared key "equals the asked key" when it has the asked tonic and the same scale pitch-class set (so a C ionian
  declaration equals an asked C major).
- The rule changes only the case that `estimate_v1` would reject; an edit kept by `estimate_v1` stays kept. Widening the
  re-check (for example rejecting a lowered share when the estimate did not move) is out of scope.
- Note time is the notes' duration in ticks; the bass is not weighted twice (the estimate's own bass weight stays inside the
  estimate). Drums and percussion tracks are left out.
- **Known limit** (lead, 2026-12-22): the loop's selection still compares the loop's own checks, whose `brief.key` check is
  the estimate (frozen by FR-010). An edit the re-check keeps under `scale_share_v2` can therefore still lose the selection
  to the song before it. This id does not change that.
- Research paths: `studio lab critique-loop` gives the critique iteration no brief, so it has no re-check (E56's A4
  re-derivation is not affected). E29 runs `studio auto run`; E31/E32 run `studio auto album`. Without the option both use
  `estimate_v1`, so their scripts (E29's is hash-pinned and not edited) give today's results; their recorded results are
  files and do not change.
- The revision arms (`studio auto revise`) call the same re-check and take the rule from the option (lead, 2026-12-22:
  revision_arms.cpp has no running owner now).
