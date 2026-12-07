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

Umbrella: `specs/rp-001-evidence-round2`. Baseline in `docs/lab/paper/evidence/literature/C07.json` (after 560379dd): C07-R4 status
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

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q (checklist review 2026-12-03): How do the ledger baseline (2 verified, 0 direct) and the context (4 counted, 2
  direct) differ? → A: The ledger baseline predates evidence round 2 (`6d3568b1`) and its re-review (`3560f14d`),
  which added Bernstein et al. Ch. 6 and counted SeraEdit and IteraSong as direct; the context is the state after
  560379dd.
- Q (checklist review 2026-12-03): Are SeraEdit and IteraSong "independent" if R4 is derivative? → A: Yes; the two
  statements are about different things. The groups and systems are independent of each other (independent
  replication of the property), while the reason is derivative of R1/R2 in logic (rejection preserves state because
  of deferred update and atomic commit) and SeraEdit's figure is the same measurement already counted for R2.
- Q (checklist review 2026-12-03): How are SC-002 and SC-003 checked? → A: SC-002: no two `contrary` entries share
  both `work_key` and `locator` (a shared work with different locators and findings is distinct). SC-003: the note or
  argument note contains "derivative of R1/R2" (or "consequence of the R1/R2 mechanisms") and the figure 34/110 for
  the completion cost.
- Q (checklist review 2026-12-03): How is the "already compliant" outcome recorded? → A: As a `file` line in
  `lit/search-log-C07.jsonl` with notes starting "C07-R4 RP-065: argument note kept", plus the dated Gray decision in
  the reason's `note`.
- Q (checklist review 2026-12-03): What happened to this reason later? → A: The RP-144 red team (verdict concede)
  showed the former R4 to be a corollary of R2. The RP-065 reconcile merged it into C07-R2 (Kung and Robinson and
  Bernstein et al. moved as R2 links) and preserved the former R4 whole (text, links with Haerder and Reuter and
  Berenson et al. kept, both Gray contrary entries, note, argument note) in `lit/C07.json` `displaced_reasons`. The R4
  slot now holds an edit-locality reason adapted from C01's displaced reason (red team RP-138), whose links, contrary
  set and note are governed by the RP-144 reconcile and review rounds 4-5, not by FR-001..FR-008 here; the requirements
  above apply to the former R4 as this feature delivered it.
- Q (checklist review 2026-12-03): How is the 4-sentence limit counted, and what governs later rounds? → A: A
  sentence is a text unit ending in '.', '?' or '!' followed by a space or the end of the field; abbreviations (et al.,
  Sec., e.g.) and decimal points do not end sentences. The limit binds the note as this feature first wrote it (end
  state "implemented, awaiting re-review"; umbrella `specs/rp-001-evidence-round2` owner-delegated decision). Later
  independent re-reviews (`lit/review-round3-C07.json`, `lit/review-round4-C07.json`, `lit/review-round5-C07.json`)
  and the red-team reconciliation (RP-144, `lit/redteam-C07.json`, the reason's `redteam_response`) rewrote the note
  with the concessions they required; those edits are governed by the review files, not by this feature's success
  criteria.
- Q (checklist review 2026-12-03): Where is "counted" read, and how is "unreviewed" observable? → A: Counted status
  and direct counts are read from `claim-evidence-matrix.csv` (built by the lead's `tools/integrate.py` from the
  review files); reviewer verdicts in `lit/review-*.json` win over the JSON labels (a link labelled `direct` with
  verdict `partial` is not counted). A merged item is unreviewed while it carries `revision: 3` and `merged_from` and no
  later review file lists its work key; the feature itself ends "implemented, awaiting re-review".
- Q (checklist review 2026-12-03): Which access and privacy rules apply? → A: Lawful open access only (no paywall
  bypass); the OpenAlex key is read from file at call time and sent only as a bearer header, never printed, logged,
  written or put in a URL; if OpenAlex returns HTTP 429, no keyless or anonymous OpenAlex call is made: Crossref,
  DataCite, the arXiv API or Europe PMC are used instead and the 429 is logged in the search log (as happened during the
  RP-065 reconcile: "OpenAlex budget exhausted"); quotes under 15 words; no git writes and no `.specify/feature.json`
  edits (the lead commits).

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
