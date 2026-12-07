# Feature Specification: Evidence C03-R1 (rules encode known constraints)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-046)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-046 Evidence C03-R1. Reason C03-R1 'Because rules encode known constraints.' of claim
C03 'Procedural generators complement general-purpose LLMs without requiring specialized model training.' Priority P2;
baseline 3 verified, 3 direct (round-2 review: by the strict definition only MorpheuS is direct). Keep >=3 verified
full-text links, >=1 direct; argument note; merge the scout-contra contrary candidate Yeh et al. 2021 after
verification; reconcile the directness of the two surveys; writes only lit/C03.json, lit/search-log-C03.jsonl,
lit/screening-C03.csv."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused unchanged). Baseline in `docs/lab/paper/evidence/literature/C03.json`
(revision 2): C03-R1 status `supported`, 3 counted full-text links: Fernandez and Vico 2013 (JAIR survey), Herremans
et al. 2017 (ACM CSUR taxonomy), Lattner/Herremans-Chew MorpheuS 2017 (IEEE TAFFC). All three are marked `direct`;
the round-2 review (`lit/review-round2-C01-C02-C03-C17.json`, reasons[8]) notes that under the strict definition only
MorpheuS tests the mechanism. Contrary entries: DeepBach (learned models also honour constraints) and the knowledge-
engineering cost noted in Fernandez and Vico. Scout candidates for this reason: one contrary entry,
`lit/candidates/scout-contra/C03.json` (Yeh et al. 2021, JNMR, arXiv 2001.02360, target C03-R1). No scout-music
candidate exists for C03-R1.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Does a narrative survey of rule-based systems count as a direct link for C03-R1? → A: No. By the umbrella
  definition a link is direct only if the study itself tests the mechanism on symbolic music; Fernandez and Vico 2013
  and Herremans et al. 2017 become indirect, MorpheuS stays direct (expected direct count 1).
- Q: Where is the Yeh et al. 2021 candidate recorded? → A: In C03-R1 `contrary` (its `target_reason`), with a bearing
  stating that it limits the quality value of encoded constraints, not the fact that rules encode them.
- Q: Must C03-R1 gain a new supporting link? → A: No. It is P2 with 3 counted links and 1 direct after
  reconciliation; no new supporting search is required, and the reason is not padded.
- Q: Where are PDFs cached and verified? → A: In the gitignored `docs/pdf/` (lead's brief), with sha256 recomputed and
  `cache_file` and `source_url` kept; the ledger's older `out/paper-cache` wording is superseded by the brief.
- Q: May empty identity fields of a candidate (e.g. Yeh et al.'s empty `openalex`) be filled? → A: Yes, only with the
  value resolved during verification; other candidate fields are kept unchanged.

### Session 2026-12-03 (checklist review, after delivery)

- Q: Which contrary entry is "the strongest counterevidence" (FR-007)? → A: Selection rule: the contrary entry whose
  measured result most directly contradicts the reason's mechanism (direct over indirect), ties broken by the larger
  measured effect or sample. Before RP-140 this was Yeh et al. 2021; after the red-team merges it is Anticipation-RNN
  (a learned generator enforcing the same kind of constraint, 10,000 of 10,000 sequences), with Yeh et al. kept for the
  quality concession. The argument note names the selected entry.
- Q: How is the 4-sentence limit counted? → A: A sentence ends with ".", "?" or "!" followed by a space and a capital
  letter or by the end of the note; periods inside abbreviations ("et al.", "Sec.", "e.g."), decimals and numbered
  locators do not end a sentence.
- Q: What marks a merged item as "unreviewed" (FR-010)? → A: The pair `"revision": 3` plus `merged_from` (umbrella
  merge rule: a revision-3 item needs an independent re-review); the reviewer's outcome is then recorded in a
  `review-round*-C03.json` file and, where needed, in the item's `verification` or `review_fix` text.
- Q: Which bearing does Yeh et al. 2021 finally carry? → A: Corrected after `review-round3-C03.json` (T013): the GA's
  fitness is corpus-probabilistic (Sec 2.3), so the entry bears on the claim-level quality counterargument (simple
  non-deep harmonizers lost on rated quality), not on R1's constraint encoding; it stays in R1 `contrary` as recorded.
- Q: May red-team works be merged under this feature? → A: Yes (convergence T016-T018): works found by RP-140 are
  verified by the same three checks and merged with `"merged_from": "redteam-RP-140"` instead of `scout-<name>`.
- Q: What if verification lowers the direct count below 1? → A: Round 4 (`review-round4-C03.json`, lead decision 2)
  relabelled MorpheuS indirect for R1 (a design description, Sec 5.4), so R1 ends with 3 countable links and 0 direct.
  This is allowed by the umbrella's no-direct closure: the reason keeps >= 2 countable links (integrate.py gate) and
  the absence of a direct study is documented by a logged search trail (umbrella FR "or a search log that shows no
  direct study exists"); the round-8 closure decision (`review-round8-C03.json`) accepts R1 at 3/0.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence survives a hostile "why?" (Priority: P1)

The paper's integration lead needs C03-R1 to rest on at least 3 verified full-text links, at least one of which
honestly counts as direct, so that a reviewer asking "why do you say rules encode known constraints?" is answered by
checkable studies rather than by surveys mislabelled as direct.

**Why this priority**: The round-2 review flagged that two of the three "direct" labels do not meet the strict
definition; the reported direct count must be correct before the argument node (RP-120) relies on it.

**Independent Test**: Read `lit/C03.json` reason C03-R1: at least 3 counted full-text links; each `directness`
value matches the strict definition; at least 1 link is direct.

**Acceptance Scenarios**:

1. **Given** the two surveys labelled direct, **When** the task is done, **Then** each is labelled by the strict
   definition (a narrative survey that tests no mechanism is indirect) and the change is recorded in the reason's note.
2. **Given** MorpheuS imposes patterns and tension as constraints without training, **When** checked, **Then** it stays
   direct and the reason keeps at least 1 direct link.

### User Story 2 - The strongest counterevidence is merged and answered (Priority: P1)

The lead needs the scout-contra finding (deep harmonizers preferred over template, HMM and GA harmonizers by 202
listeners) verified and recorded as contrary evidence for C03-R1, and answered or conceded in the argument note.

**Why this priority**: The owner's outline rules require counterarguments to be answered, not ignored; this is the
strongest listener-level contrary result yet found for the claim.

**Independent Test**: `lit/C03.json` C03-R1 `contrary` contains the Yeh et al. entry with revision 3 and
`merged_from: "scout-contra"`, or the screening file records why it was dropped; the argument note mentions it.

**Acceptance Scenarios**:

1. **Given** the candidate verifies (identity, cached PDF sha256, locator read), **When** merged, **Then** all its
   fields are kept and it is marked unreviewed (awaiting independent re-review).
2. **Given** any check fails, **When** processed, **Then** it is not merged and the reason is logged in the screening
   file.

### User Story 3 - The argument note follows only from counted links (Priority: P2)

The lead needs a note of at most 4 sentences that shows how the counted links jointly entail "rules encode known
constraints" and concedes the strongest counterevidence.

**Independent Test**: The note names only counted or newly merged works, is 4 sentences or fewer, and names Yeh et al.
(or states why it was dropped).

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests
   and contains a concession or rebuttal.

### Edge Cases

- The Yeh et al. arXiv copy and the JNMR version are the same study: recorded once with both IDs, published preferred.
- The cached PDF is missing or its hash differs from the candidate's: re-download from the candidate's OA source;
  if still unavailable, drop and log.
- Lowering survey directness leaves the reason with 1 direct link: acceptable (target is >=1); no padding.
- A search for further direct studies finds none: no new supporting link is required (P2, already 3 counted).
- The contrary finding addresses rated quality, not constraint encoding: recorded as contrary to the claim's
  usefulness, with its bearing on R1 stated precisely.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C03-R1 MUST end with at least 3 verified full-text counted links.
- **FR-002**: Each link's directness MUST follow the umbrella definition (mechanism tested on symbolic music or LLM
  music generation); at least 1 link MUST be direct, or, if verification leaves none, the reason MUST carry the
  umbrella's no-direct closure (a logged search trail showing that no direct study was found).
- **FR-003**: Each merged candidate MUST have its identity checked against OpenAlex or Crossref (title, authors, year,
  venue as resolved).
- **FR-004**: Each merged candidate MUST have a cached open-access PDF in `docs/pdf/` whose sha256 is recorded and
  re-computed, and its locator MUST be read by the worker.
- **FR-005**: A merged candidate MUST keep all its fields and gain `"revision": 3` and `"merged_from": "scout-<name>"`
  (or `"redteam-RP-140"` for works found by the red team);
  works already present under the reason MUST NOT be duplicated.
- **FR-006**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C03.csv`.
- **FR-007**: The `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works and concede or
  answer the strongest counterevidence.
- **FR-008**: Every query MUST be logged in `lit/search-log-C03.jsonl` and every screening decision in
  `lit/screening-C03.csv`.
- **FR-009**: Writes MUST be limited to `lit/C03.json`, `lit/search-log-C03.jsonl`, `lit/screening-C03.csv` (plus new
  PDFs in the gitignored `docs/pdf/`); no git writes.
- **FR-010**: Merged items MUST stay unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-011**: Quotes MUST be under 15 words; only open-access sources; no paywall bypass.

### Key Entities

- **Reason C03-R1**: text, revised text, status, links, contrary, note, argument note.
- **Link / contrary entry**: work key, identity fields, access, locator, finding, entailment or bearing, directness,
  cache sha256, source URL, revision, merged_from.
- **Screening row**: work key, title, year, stage, decision, reason, claim_reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C03-R1 has 3 or more counted full-text links (baseline 3).
- **SC-002**: Direct count equals the number of links that meet the strict definition (expected 1 at RP-046
  delivery: MorpheuS; 0 after the round-4 lead decision), and is at least 1 or the no-direct closure of FR-002 holds.
- **SC-003**: 1 of 1 scout candidate for C03-R1 is either merged with revision 3 and merged_from, or logged as dropped
  with a reason.
- **SC-004**: The argument note is 4 sentences or fewer and names the strongest counterevidence.
- **SC-005**: 0 merged items lack a verified sha256, an identity check or a read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply (direct, no-direct closure, argument note length, 3 as target).
- Cached PDFs live in `docs/pdf/` (gitignored); the scout candidates' `cache_file` names refer there.
- The independent re-review and `tools/integrate.py` rerun are done by the lead after this feature.
- Implementation (Phase B) waits for the lead's "proceed" because another agent is editing `lit/C03.json`.
