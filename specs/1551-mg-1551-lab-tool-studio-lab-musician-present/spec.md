# Feature Specification: Studio lab presents rankings and refines honestly (MG-1551)

**Feature Branch**: `feat/g-audit-lab`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1551: studio lab presents rankings honestly. `studio lab rank --weight-profile GENRE`
ranks with a genre weight profile, names the profile, shows each weight and labels it a developer preference, not a
quality score (AC-1, AC-3 merged into AC-1); when the person changes weights (`--previous-weights` /
`--previous-profile` given beside the current ones) the report marks every candidate pair whose order reversed (AC-4);
after an A1 refine (`studio lab critique-loop --mode a1`) the report shows how many notes changed and offers to
regenerate when the count is zero (AC-5). AC-2 merged into CAP-0130 per the lead: no separate acceptance."

**Source**: CAP-0187 (R-IDEA-41031:res1 ethics review: disclose the genre weight profile; R-IDEA-30352 show the weights;
CX014-0167 rank reversals under changed weights; codex-wave-009:44 changed notes reported apart from the accepted count).
Nearest: MG-440, MG-500, MG-114, MG-1073, MG-093; builds on `studio lab rank` (MG-720, chore C28) and the A1 refinement
(MG-281).

**Out of scope**: AC-2 (brief key, tempo and metre adherence) is merged into CAP-0130 and has no acceptance here. The
studio window (Qt) is not changed; "the studio" here is the `studio` command family that the studio and agents call.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: In which direction does a profile weight rank a metric? → A: "more is better" for every weight, the same default as
  `--objectives id:weight`; a profile's target values are not turned into target objectives here (scoring with targets
  stays the composite score's job, unchanged).
- Q: What exactly does the regenerate offer name? → A: the same song compiled again at the next compile seed
  (`studio lab critique-loop --song FILE --mode a1 --compile-seed N+1 --seed S`), because the A1 refine starts from the
  compiled notes and a new compile seed regenerates them from the same plan; the message says no note changed.
- Q: How are positions written in a reversal? → A: 1-based positions in the ranker's order, previous and current, plus
  the two candidate ids, sorted by the previous position of the first candidate, then the second.
- Q: Do zero-weight profile entries appear? → A: yes in the disclosed list (with value 0) and not as objectives.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The ranking says whose preferences it uses (Priority: P1)

A musician ranks a pool of candidate songs for a funk album with the funk genre weight profile. The report names the
profile ("funk"), lists every metric weight it used, and says plainly that the profile is a developer preference, not a
quality score.

**Why this priority**: the ethics review found people would read a weighted total as an objective judgement of quality.

**Independent Test**: rank a 3-song pool with `--weight-profile funk --json`: the report has a weight_profile object with
name "funk", one entry per weight equal to the profile's weight, and the developer-preference label; the objectives used
are exactly those weights.

**Acceptance Scenarios**:

1. **Given** a pool of three songs, **When** the musician runs `studio lab rank --pool DIR --ranker composite
   --weight-profile funk --json`, **Then** the report names the profile, shows each weight (metric and value), and carries
   the label "developer preference, not a quality score" (AC-1).
2. **Given** the same pool, **When** the report is read, **Then** its summary lines give the profile name, each weight
   and the label in plain words, not only a total.
3. **Given** an unknown profile name, **When** the musician runs rank, **Then** the command refuses with a usage error
   naming the unknown profile and ranks nothing.

---

### User Story 2 - Changing a weight shows which pairs swapped (Priority: P1)

The musician raises one weight and ranks again, giving the earlier weights as the previous setting. The report lists
every pair of candidates whose order reversed between the two settings.

**Why this priority**: a re-sorted list hides how fragile the order is; the reversals are the honest answer to "did my
weight matter?".

**Independent Test**: rank a pool whose two candidates swap when one weight changes, with `--previous-weights` set to the
first weights: the report lists exactly that pair as reversed, with both positions before and after.

**Acceptance Scenarios**:

1. **Given** a pool where candidate a ranks above b under weights W1 and below b under W2, **When** the musician ranks with
   W2 and `--previous-weights W1`, **Then** `rank_reversals` lists the pair (a, b) with their previous and current
   positions (AC-4).
2. **Given** weights that change no order, **When** the musician ranks with a previous setting, **Then** the reversal list
   is empty and the report says "no pair changed order".
3. **Given** `--previous-profile GENRE` instead of explicit weights, **When** ranking, **Then** the previous setting is that
   profile's weights.

---

### User Story 3 - A refine that changed nothing says so (Priority: P2)

After an A1 refinement the report shows the number of notes that differ between the song before and the refined song.
When that number is zero, the report says the refine changed no note and offers to regenerate instead.

**Why this priority**: accepted proposals can cancel out or touch nothing audible; showing "accepted: 3" alone reads as a
success when the music did not change.

**Independent Test**: run `studio lab critique-loop --mode a1` on a song where the refinement accepts nothing: the report
shows changed_notes 0 and a regenerate offer; on a song where it changes notes, the count equals the note difference.

**Acceptance Scenarios**:

1. **Given** a refine that changes some notes, **When** the report is shown, **Then** it gives the count of added, removed
   and changed notes and their total, and no regenerate offer.
2. **Given** a refine that changes no note, **When** the report is shown, **Then** changed_notes is 0 and the report offers
   to regenerate (a next-step suggestion naming the regenerate command), never a success message without a count (AC-5).

### Edge Cases

- A profile weight of 0: shown in the list, not used as an objective (it ranks nothing), so the list still shows it.
- A profile metric the songs do not report: shown, and listed in missing_objectives as today.
- `--weight-profile` together with `--objectives`: refused (one source of weights).
- A previous setting naming metrics the current one lacks: allowed; reversals compare the two orders only.
- A pool with one candidate: no pair exists; the reversal list is empty.
- Ties: the ranker's order is total (its own tie-breaks end in the candidate id), so every pair is either in the same
  order or swapped; only a swap is a reversal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lab rank` MUST accept `--weight-profile NAME` (a genre weight profile known to the scoring module)
  and use its weights as the ranking objectives (each metric "more is better", weight as given; weights of 0 are disclosed but not used).
- **FR-002**: When a profile is used the report MUST include `weight_profile`: name, version when known, every weight
  (metric and value, sorted by metric), and the label "developer preference, not a quality score".
- **FR-003**: The report MUST carry plain-language `summary` lines (one per line of text, readable without JSON
  tools) naming the profile, the label and one line per weight; the studio prints the report with or without --json.
- **FR-004**: `--weight-profile` with `--objectives`, or an unknown profile name, MUST be a usage error (exit 2) that ranks
  nothing.
- **FR-005**: `studio lab rank` MUST accept a previous setting, `--previous-weights SPEC` (the `--objectives` form) or
  `--previous-profile NAME`, rank the same pool under it, and report `rank_reversals`: every pair (a, b) with a strictly
  before b in the previous order and strictly after b in the current order, with both positions.
- **FR-006**: With a previous setting the report MUST also give the previous order and, when there is no reversal, say "no
  pair changed order". Without one, no reversal section is added and the report is unchanged.
- **FR-007**: `studio lab critique-loop --mode a1` MUST report `changed_notes` (added, removed, changed, total) between the
  song before and the refined song.
- **FR-008**: When total changed notes is 0, the report MUST add `regenerate_offer` with a plain message and the regenerate
  command, and a summary line MUST say the refine changed no note.
- **FR-009**: Existing outputs keep every current field and meaning (the additions are new fields only).

### Key Entities

- **Weight profile disclosure**: name, version, weights, label.
- **Rank reversal**: pair (a, b), previous positions, current positions.
- **Changed-note count**: added, removed, changed, total; regenerate offer when total is 0.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every catalogued genre weight profile tried in the test (funk and one other), the report shows 100% of
  the profile's weights and the label.
- **SC-002**: In the planted two-weight pool, the reversed pair is reported and no non-reversed pair is.
- **SC-003**: A zero-change refine is never reported without a count; a regenerate offer appears exactly when the count is 0.
- **SC-004**: Tests backlog.cap_0187.ac01_weight_profile_named_and_shown, backlog.cap_0187.ac04_rank_reversals_marked and
  backlog.cap_0187.ac05_zero_change_refine_reported pass, each with a planted negative.

## Assumptions

- Genre weight profiles are the existing scoring profiles (authored, catalogued preset and extra profiles); no new profile
  is added and no weight is changed.
- The ranking itself (pareto, composite, chebyshev, sweep) is unchanged; only its inputs and report gain fields.
- The note difference uses the existing before/after note diff, so its counts agree with the studio's diff view.
- Offline, deterministic, no provider; the commands stay read-only on the input songs.
