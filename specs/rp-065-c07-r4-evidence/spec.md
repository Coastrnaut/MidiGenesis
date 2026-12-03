# Feature Specification: Evidence C07-R4 (refused proposals leave accepted state unchanged)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-065)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-065 Evidence C07-R4. Reason C07-R4 'Because a refused proposal is never applied to the
committed store (deferred-update, intentions-list or shadow-version designs), rejection leaves previously accepted
state unchanged; derivative of R1/R2' of claim C07. Priority P1; ledger baseline 2 verified, 0 direct, target >=3;
current: 4 counted (Kung-Robinson, Bernstein et al. 1987 Ch.6, SeraEdit direct, IteraSong direct) + Haerder-Reuter and
Berenson partial. No scout candidate. Keep >=3 counted, >=1 direct; verify the round-2 'accept with note' points (R4
derivative; SeraEdit measurement shared with R2; IteraSong pre-mutation); de-duplicate the contrary list (Gray 1981
listed twice); writes only lit/C07.json, lit/search-log-C07.jsonl, lit/screening-C07.csv."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2`. Baseline in `docs/lab/paper/lit/C07.json` (after f274dff4): C07-R4 status
`narrowed` (original "Because rejection preserves previous state" was judged near-tautological). Matrix rows: Kung and
Robinson 1981 (indirect, counted), Haerder and Reuter 1983 (indirect, partial, not counted), Berenson et al. 1995
(indirect, partial, not counted), Bernstein, Hadzilacos and Goodman 1987 Ch. 6 (indirect, counted: intentions lists and
shadow versions), SeraEdit (Gao 2026, direct, counted: 200 caller inputs unchanged, 183 rejected transactions kept
fingerprints), IteraSong (Lu et al. 2026, arXiv, direct, counted: 40/40 invalid requests rejected without mutation,
revision not advanced). So 4 counted, 2 direct, against a ledger baseline of 2 verified and 0 direct. The round-2
verdict was "accept with note" and the lead's pass already added the note points (R4 derivative of R1/R2; SeraEdit
measurement shared with R2; IteraSong pre-mutation). Contrary list: Gray 1981 appears twice, at TR p. 2 (side effects
outside the store) and TR pp. 9-10 ("waits are aborts"), plus SeraEdit (completion cost) and Agrawal et al. 1987
(contention cost). No scout candidate targets C07-R4.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Are the two Gray 1981 contrary entries duplicates to merge? → A: No. They differ in locator (TR p. 2 vs TR
  pp. 9-10) and finding (side effects outside the store vs "waits are aborts"), so both stay; the decision is recorded
  in the reason's note. The input's "de-duplicate" request is satisfied by checking, not by deleting.
- Q: Do Haerder and Reuter and Berenson et al. stay in the link list though uncounted? → A: Yes, as `partial` links
  (matrix verdict), not removed and not cited in the argument note.
- Q: Is the SeraEdit contrary entry (completion cost) the strongest counterevidence for R4? → A: Yes: the 34/110
  erroneous refusals and 73 vs 105 produced scores (with the non-significant -8.18 point strict-success difference
  stated for balance) are the conceded cost; Agrawal et al. and Gray pp. 9-10 support it by analogy.
- Q: Must R4 gain a new link? → A: No. It has 4 counted (target 3) and 2 direct; no new search is required.
- Q: Where are PDFs verified? → A: In the gitignored `docs/pdf/`, sha256 recomputed for each counted link.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The preservation reason meets its target honestly (Priority: P1)

The integration lead needs C07-R4 to show at least 3 counted full-text links with at least 1 direct, and to say
plainly that it is derivative of R1/R2, so that a reviewer cannot object that the same measurement is counted twice as
independent confirmation.

**Why this priority**: R4 was the weakest reason at baseline (2 verified); the dependence on R1/R2 must be visible.

**Independent Test**: Read C07-R4 and the matrix: at least 3 counted full-text links; at least 1 direct; the note and
argument note state the shared SeraEdit measurement and IteraSong's pre-mutation checks.

**Acceptance Scenarios**:

1. **Given** the 4 counted links, **When** the task is done, **Then** each still has identity, cached PDF sha256 and a
   read locator, and the counted and direct counts match the matrix.
2. **Given** Haerder and Reuter and Berenson are partial, **When** checked, **Then** they stay uncounted and the
   argument note does not rely on them.

### User Story 2 - The contrary list is clean and answered (Priority: P2)

The lead needs the contrary list to hold each distinct counterpoint once and the argument note to concede the
strongest one (refusal has a completion cost; preservation is not completion).

**Independent Test**: No contrary entry repeats both the work and the finding of another; the argument note names the
completion cost.

**Acceptance Scenarios**:

1. **Given** the two Gray 1981 entries, **When** reviewed, **Then** they are kept separate only if their locators and
   bearings differ (they do: p. 2 and pp. 9-10), otherwise merged; the decision is recorded in the reason's note.

### Edge Cases

- A search finds a further direct study of rejection without mutation in music editing: verified per the umbrella rules
  and added as revision 3, unreviewed; otherwise no padding.
- The lead's concurrent edits change C07-R4 before Phase B: re-read and re-derive the baseline first.
- The argument note already meets all reviewer points: kept and recorded as "verified, unchanged".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C07-R4 MUST keep at least 3 counted full-text links and at least 1 direct link.
- **FR-002**: The reason's note or argument note MUST state that R4 is derivative of R1/R2, that SeraEdit's
  183-fingerprint measurement is shared with R2 and that IteraSong's rejections are pre-mutation checks.
- **FR-003**: The `argument_note` MUST be 4 sentences or fewer, cite only counted works and concede the completion cost.
- **FR-004**: Contrary entries that duplicate both work and finding MUST be merged; distinct findings from one work MAY
  stay as separate entries.
- **FR-005**: Any new link MUST meet the umbrella verification rules (identity, cached OA PDF with recomputed sha256,
  locator read, revision 3, unreviewed); new queries and screening decisions MUST be logged.
- **FR-006**: Writes MUST be limited to `lit/C07.json`, `lit/search-log-C07.jsonl`, `lit/screening-C07.csv`; no git
  writes.
- **FR-007**: The feature ends "implemented, awaiting re-review".
- **FR-008**: Partial links (Haerder and Reuter, Berenson et al.) MUST stay recorded as partial and MUST NOT be cited
  in the argument note.

### Key Entities

- **Reason C07-R4**: text, revised text, status, links, contrary, note, argument note.
- **Contrary entry**: work key, title, locator, finding, bearing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C07-R4 has 3 or more counted full-text links (current 4; ledger baseline 2) and at least 1 direct
  (current 2).
- **SC-002**: 0 contrary entries duplicate both the work and the finding of another entry.
- **SC-003**: The argument note is 4 sentences or fewer and states both the derivative status and the completion cost.
- **SC-004**: 0 new links lack a verified sha256, identity check or read locator.

## Assumptions

- Umbrella definitions apply; 3 links is a target, not a cap.
- Re-review and `tools/integrate.py` are the lead's.
- Phase B waits for the lead's "proceed".
