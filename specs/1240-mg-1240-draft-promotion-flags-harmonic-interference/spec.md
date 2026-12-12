# Feature Specification: Draft promotion flags harmonic interference (MG-1240)

**Feature Branch**: `feat/mg-1237-1276-parallel-roles`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1240 Draft promotion flags harmonic interference. Promoting a draft branch onto a main the person edited meanwhile flags harmonic interference (bass written against chords that changed on main) for review."

Ledger acceptance (verbatim):
- AC-1: Draft writes bass against chords C-F; main changes those bars to Am-Dm; promote reports harmonic interference on those bars. [pass: planted draft and main / fail: promotion that merges because items are disjoint]
- AC-2: Draft bass on bars whose chords did not change on main promotes with no finding. [pass: planted / fail: flag every promotion]

## Clarifications

### Session 2026-12-12

- Q: Should a promotion with harmonic interference be refused until the person approves it, or only reported? → A: Reported only (advisory, FR-006): existing promote flows keep working; the finding is listed on the staged promotion for review.
- Q: Is interference flagged only for bass, or for every pitched part? → A: Every pitched, non-percussion part the draft wrote against changed chords (bass is the AC example). FR-003, FR-004.
- Q: How are chords compared per bar? → A: By the ordered list of chord symbols whose span intersects the bar's ticks on the song's meter map; any difference is a change. FR-002, Assumptions.
- Q: Which version gives "the chords the draft was written against"? → A: The common ancestor (merge base) of draft and main; the draft's own chords must equal it in that bar. FR-002.
- Q: How is the planted failure expressed? → A: A staging option that skips the interference check (default off = check runs); the test stages AC-1 with the check skipped and asserts 0 findings. US1 scenario 2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person sees that a draft part was written against old chords (Priority: P1)

An assistant writes a bass line on a draft branch against the chords C and F in bars 3-4. Meanwhile the person changes
those bars on main to Am and Dm. When the person stages the promotion of the draft onto main (MG-388), the three-way
merge sees disjoint items (new notes on the draft, changed chords on main) and today stages a clean merge. With this
feature the staged promotion carries a harmonic-interference finding naming the bass track, bars 3 and 4, the chords
the draft was written against (C, F) and the chords now on main (Am, Dm), so the person reviews it before accepting.

**Why this priority**: it is the feature; the merge alone cannot see that the bass now sounds against other chords.

**Independent Test**: planted draft and main (CTest `core.promotion_harmonic_interference`, case `ac1`).

**Acceptance Scenarios**:

1. **Given** main with chords C (bar 3) and F (bar 4) and a Bass track, a draft branched from it that adds bass notes
   in bars 3-4, and main then changed to Am, Dm in bars 3-4, **When** the person stages the promotion, **Then** the
   staged promotion lists one harmonic-interference finding for the Bass track with bars 3, 4, draft chords "C", "F"
   and main chords "Am", "Dm", while the merge itself is clean (no conflict rows).
2. **Given** the planted failure (the finding check skipped, i.e. today's item-only staging), **When** the same
   promotion is staged, **Then** there is no finding; the test asserts this to prove the check is what catches AC-1.

---

### User Story 2 - Unaffected drafts promote without noise (Priority: P1)

**Why this priority**: flagging every promotion would hide real findings (AC-2 fail condition).

**Independent Test**: `core.promotion_harmonic_interference`, case `ac2`.

**Acceptance Scenarios**:

1. **Given** the draft adds bass notes only in bars 1-2 and main changes only the chords of bars 3-4, **When** the
   promotion is staged, **Then** it has no finding.
2. **Given** main changed nothing, **When** the draft is staged, **Then** it has no finding.
3. **Given** the draft itself changed the chords of bars 3-4 to the same chords as main, **When** staged, **Then**
   no finding (the draft was written against the current chords).

### Edge Cases

- Percussion-channel tracks are never flagged.
- A draft note that only got removed is not "written against" chords and is not flagged.
- A draft note spanning two bars counts for every bar it sounds in.
- Bars where main removed the chord or added one where there was none count as a chord change.
- Findings are advisory: the promotion can still be accepted; nothing is written while staging.
- The merge base cannot be read (damaged or missing content): staging fails with the same store/blob/envelope error
  family as MG-384 staging; no partial finding list is returned.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Staging a promotion (MG-388) computes harmonic-interference findings from the common ancestor (base),
  the target version (main) and the draft version.
- **FR-002**: A bar has a main-side chord change when the chord symbols sounding in that bar on the target differ from
  those on the base, and the draft's chord symbols in that bar equal the base's.
- **FR-003**: A draft-written note is a note on a pitched (non-percussion-channel) track of the draft that is new or
  changed relative to the base.
- **FR-004**: There is one finding per draft track that has draft-written notes sounding in at least one bar with a
  main-side chord change; it names the track (id and name), the sorted bars (1-based) and, per bar, the draft chords and
  the main chords.
- **FR-005**: Findings are listed on the staged promotion, sorted by track id, and have a stable JSON form
  (`kind: "harmonic_interference"`).
- **FR-006**: Findings are advisory: staging writes nothing and accepting the promotion is unchanged.
- **FR-007**: No provider is contacted; the check reads only stored versions.
- **FR-008**: Only notes this promotion takes from the draft count: tracks and bars left out of the merge, and changes
  held back by a lock or a conflict, are not listed.
- **FR-009**: The studio's accept prompt shows one plain line naming the tracks and bars when there are findings. It
  names at most 5 tracks and 6 bar ranges per track and counts the rest; its words can be translated.

### Key Entities

- **Harmonic-interference finding**: track id, track name, bars, per-bar draft chords and main chords, stable key.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted AC-1 promotion exactly one finding names the Bass track with bars 3 and 4.
- **SC-002**: In the three planted AC-2 promotions 0 findings are reported.
- **SC-003**: The planted failure (check skipped) shows 0 findings for AC-1, proving the test detects the old staging.
- **SC-004**: Existing promotion and merge checks keep passing unchanged.

## Assumptions

- "Chords sounding in a bar" are the chord events whose span intersects the bar's tick range on the song's meter map.
- The common ancestor is the merge base the MG-384 staging already finds.
- The check is shown for review, not enforced (no new refusal), so existing promote flows keep working.
