# Feature Specification: Evidence C07-R3 (hierarchical locks protect units, granularity sets the tradeoff)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-064)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-064 Evidence C07-R3. Reason C07-R3 'Because locks on hierarchical units (for example a
track over its notes) prevent other actors from modifying the locked unit, with lock granularity setting the tradeoff
between protection and permitted edits' of claim C07. Priority P1; ledger baseline 3 verified, 0 direct; current: 5
counted (Gray et al. 1976, Greenberg-Marwood 1994, Ellis-Gibbs 1989, MOODS 2002 direct, SeraEdit 2026 direct). No
scout candidate. Keep >=3 verified links, >=1 direct; apply the round-2 reviewer note fix (cost evidence = MOODS p.232;
SeraEdit 34/110 is the whole pipeline's refusal cost); reconcile the reason's 'note' (which still says links are
indirect) with the 2 direct links; writes only lit/C07.json, lit/search-log-C07.jsonl, lit/screening-C07.csv."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2`. Baseline in `docs/lab/paper/evidence/literature/C07.json` (after 560379dd): C07-R3 status
`narrowed`. Counted links in `claim-evidence-matrix.csv`: Gray, Lorie, Putzolu and Traiger 1976 (granularity of
locks, indirect), Greenberg and Marwood 1994 (CSCW, indirect), Ellis and Gibbs 1989 (SIGMOD, indirect), MOODS (Bellini,
Nesi and Spinu, TOCHI 2002, direct: per-part permission profiles and a discussion of lockable musical units), SeraEdit
(Gao, SoftwareX 2026, direct: 0/73 produced scores with non-target changes, 20/20 protected-scope edits refused).
The argument note was revised by the lead's pass after the round-2 review (verdict "minor revision") and already names
MOODS p. 232 as cost evidence and the 34/110 refusals as the whole pipeline's cost; this feature verifies that. The
reason's separate `note` field still reads that the analogy is explicit "so links are indirect", which contradicts the
two direct links. Contrary entries: Ellis and Gibbs, Greenberg and Marwood (locking cost and responsiveness). No scout
candidate exists for C07-R3 (the only C07 candidate targets R1).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: How is the stale `note` fixed without losing history? → A: Keep the original sentence's rationale and append a
  dated clause: the database and groupware links are indirect (concurrency locks, analogy to policy locks), while MOODS
  and SeraEdit are direct (protection of musical units in score editors, per role or per patch, not persistent
  user-set locks).
- Q: If the current argument note already applies the reviewer's fix, is it rewritten? → A: No. It is verified
  sentence by sentence against the round-2 comment and the counted links, kept unchanged if compliant, and the outcome
  is recorded in the search log as a file check.
- Q: Is a new search for persistent-lock music studies required? → A: Not required (P3). The three 2026-12-03
  collaborative-notation queries already logged count; at most 6 new queries are run only if Phase B has budget left,
  and any hit is screened.
- Q: Is any counted link removed to bring the count nearer the target of 3? → A: No. 3 is a target, not a cap; all 5
  counted links stay unless a verification check fails.
- Q: Does the work-key spelling mismatch for Gray et al. 1976 (`cs542-20Spr` in the JSON, `cs542-20spr` in the matrix)
  matter? → A: It is reported to the lead for `tools/integrate.py`; the JSON key is not changed by this feature.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q (checklist review 2026-12-03): Which statement of the note was stale? → A: The sentence "the analogy is explicit,
  so the concurrency-lock links are indirect", which read as if every link were indirect while MOODS and SeraEdit were
  labelled direct. It is kept and followed by the dated clause in the first Clarification above.
- Q (checklist review 2026-12-03): What are concurrency locks versus policy locks? → A: Concurrency locks (Gray et al.
  1976, Ellis and Gibbs, Greenberg and Marwood) serialise access by concurrent transactions or users for the duration
  of an operation; policy or permission locks (the MidiGenesis track, note, chord, bar-region and section locks)
  freeze units the person chose, for any actor, until unlocked. Links about concurrency locks are indirect (analogy).
- Q (checklist review 2026-12-03): How is the argument note checked for compliance with the reviewer comment? → A:
  Sentence by sentence: (1) only counted works are cited as support; (2) the protection cost is attributed to MOODS p.
  232 (more permissive profiles needed) and SeraEdit's 34/110 to the whole pipeline, not the scope check; (3) the
  per-role or per-patch versus persistent-lock gap is conceded; (4) at most 4 sentences. The outcome is a `file` line
  in `lit/search-log-C07.jsonl` with notes "C07-R3 RP-064".
- Q (checklist review 2026-12-03): How is SC-002 checked? → A: Each sentence of `note` and `argument_note` that
  qualifies a link (direct, indirect, analogy, partial) is compared with that link's `directness` and with the latest
  review verdict for its work key; 0 mismatches.
- Q (checklist review 2026-12-03): Does FR-001's "at least 1 direct link" still hold after later rounds? → A: Review
  round 4 (`lit/review-round4-C07.json`) judged MOODS (role and symbol-type permissions set by the archivist, not unit
  locks) and SeraEdit (per-patch scopes) partial for R3, so R3 now has 3 counted links (Gray et al. 1976, Greenberg and
  Marwood, Ellis and Gibbs) and 0 direct. FR-001 and SC-001 ("2 direct") describe this feature's snapshot; R3 now
  closes under the umbrella no-direct rule (at least 6 logged queries over 2 or more sources: the 4 RP-064 OpenAlex
  queries, 2 reviewer queries and the RP-144 red team's 163 screened R3 works), recorded in its whole-reason
  `no_direct_search` string, as review round 5 confirmed. The cost sentence was rewritten by rounds 3-5 (MOODS lock
  units hard to define, Pinckard 30 of 144 by analogy, X4 refusal path), governed by those review files.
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

### User Story 1 - The lock reason's record is internally consistent (Priority: P1)

The integration lead needs C07-R3's `note`, directness labels and argument note to agree, so that a reviewer reading
the JSON or the matrix sees the same direct count (2: MOODS and SeraEdit) and the same caveat (policy and per-patch
protection, not persistent user-set locks).

**Why this priority**: An internal contradiction ("links are indirect" beside 2 direct links) would be caught by the
re-review and weakens trust in the whole claim.

**Independent Test**: Read C07-R3: the `note` no longer says all links are indirect; directness values match the
matrix; at least 3 counted full-text links; at least 1 direct.

**Acceptance Scenarios**:

1. **Given** the stale `note`, **When** the task is done, **Then** it states that the database and groupware links are
   indirect analogies and the two music links are direct, keeping the original reasoning recorded.
2. **Given** the 5 counted links, **When** checked, **Then** each still has identity, cached PDF sha256 and a read
   locator.

### User Story 2 - The argument note follows the reviewer's fix (Priority: P1)

The lead needs the argument note to attribute the cost of protection correctly: MOODS p. 232 (some orchestras needed
more permissive profiles) as the cost evidence, SeraEdit's 34/110 refusals as the whole pipeline's cost, not the scope
check's.

**Why this priority**: The round-2 review flagged the attribution; the owner's rules require counterarguments answered
accurately.

**Independent Test**: The note is 4 sentences or fewer, cites only counted works, and its cost sentence matches the
reviewer's wording intent.

**Acceptance Scenarios**:

1. **Given** the current note, **When** compared with the reviewer comment, **Then** it is kept if it already complies,
   or minimally edited if not, and the outcome is recorded.

### User Story 3 - A direct persistent-lock study is searched for honestly (Priority: P3)

The lead would like to know whether any study tests persistent user-set track or note locks in music editing; if none
is found, the gap stays stated, backed by the already logged searches plus any bounded new ones.

**Independent Test**: Search-log entries tagged C07-R3 exist (existing 2026-12-03 collaborative-notation queries count);
any new hit is screened.

**Acceptance Scenarios**:

1. **Given** no new direct hit, **When** closed, **Then** the gap text is unchanged and no link is padded.

### Edge Cases

- A new hit describes locking only in product documentation: excluded (not literature).
- The lead's concurrent edits change C07-R3 before Phase B: re-read and re-derive first.
- The current note already complies with the reviewer: no edit; record "verified, unchanged".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C07-R3 MUST keep at least 3 verified full-text counted links and at least 1 direct link.
- **FR-002**: The reason's `note` MUST be made consistent with the directness labels while keeping the original
  rationale (analogy for the database and groupware links).
- **FR-003**: The `argument_note` MUST be 4 sentences or fewer, cite only counted works, attribute the protection cost
  per the round-2 reviewer comment and concede the per-role or per-patch versus persistent-lock gap.
- **FR-004**: Any new link MUST meet the umbrella verification rules (identity, cached OA PDF with recomputed sha256,
  locator read, revision 3, unreviewed).
- **FR-005**: Every new query and screening decision MUST be logged in the C07 search log and screening file.
- **FR-006**: Writes MUST be limited to `lit/C07.json`, `lit/search-log-C07.jsonl`, `lit/screening-C07.csv`; no git
  writes.
- **FR-007**: The feature ends "implemented, awaiting re-review".
- **FR-008**: No counted link MUST be removed except for a failed verification check; JSON work keys MUST NOT be
  renamed (key mismatches are reported to the lead).

### Key Entities

- **Reason C07-R3**: text, revised text, status, links, contrary, note, argument note.
- **Link / screening row**: as in the umbrella spec.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C07-R3 has 3 or more counted full-text links (current 5; ledger baseline 3) and 2 direct.
- **SC-002**: 0 statements in C07-R3 contradict its directness labels.
- **SC-003**: The argument note is 4 sentences or fewer and states the protection cost with correct attribution.
- **SC-004**: 0 new links lack a verified sha256, identity check or read locator.

## Assumptions

- Umbrella definitions apply; 3 links is a target, not a cap, so no link is removed merely to reach 3.
- Re-review and `tools/integrate.py` are the lead's.
- Phase B waits for the lead's "proceed".
