# Feature Specification: Evidence C03-R2 (explicit parameters are followed)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-047)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-047 Evidence C03-R2. Reason C03-R2 narrowed: 'Because explicit parameters of
training-free procedural generators (affect settings of rule-based systems, target tension profiles) are followed
with measured correspondence between the setting and the output.' Priority P2; baseline 3 verified, 1 direct. No scout
candidates. Keep >=3 verified links, >=1 direct; search for a direct form/length-parameter adherence study, else record
a no_direct_search trail; argument note; search log and screening updated."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused). Baseline in `docs/lab/paper/evidence/literature/C03.json` (revision 2):
C03-R2 status `narrowed` (original "Because parameters permit controlled variation." kept). Links: MorpheuS 2017
(direct; follows target tension profiles by optimisation), Wallis et al. 2011 (ISMIR, indirect; valence/arousal
settings vs listener ratings), Agres et al. 2023 (Frontiers in Psychology, indirect; AffectMachine-Classical), MeloForm
2022 (indirect, partial: a trained network realises the form). Round-2 review: "follows; honest". No scout candidate
file exists for C03-R2. Open gap stated in the claim's revised wording: no form or length parameter of a purely
procedural engine has an adherence study.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Which parameters count as "structural" for the gap search? → A: Form or section plan, length (bars or
  duration), repetition or motif recurrence, and phrase structure; affect and tension parameters are already covered
  and excluded.
- Q: Does MorpheuS's imposed pattern repetition close the structural gap? → A: No. Constraints enforced by
  construction are not a measured setting-versus-output correspondence; only a study that measures adherence counts.
- Q: Which sources make up the no-direct trail? → A: OpenAlex (bearer key) and Crossref, at least 6 queries in total,
  including synonyms, one 2023-2026 filtered query and one citation-chaining step from MorpheuS or Wallis et al.
- Q: Is an abstract-only hit for a structural-parameter study counted? → A: No; it is logged as screened, not counted.
- Q: Where are PDFs cached? → A: In the gitignored `docs/pdf/`, sha256 recomputed (brief supersedes `out/paper-cache`).

### Session 2026-12-03 (checklist review, after delivery)

- Q: Does the claim-level qualifier still read "no form or length parameter has an adherence study"? → A: No. After
  the gap search found the Aspromallis and Gold (2016) form-ending case study, the claim-level `revised_claim` was
  narrowed (T014, T016) to "form-ending controls were checked in one small case study ... no graded form or length
  adherence study was found"; the reason wording and the claim qualifier now say the same thing.
- Q: Is the OpenAlex key ever printed or stored? → A: No; it is sent only as the bearer `Authorization` header and is
  never printed, logged or written to any file (plan Constitution Check).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The form/length gap is searched and either filled or documented (Priority: P1)

The integration lead needs to know whether any study measures that a structural parameter (form, section plan,
length, repetition) of a training-free procedural generator is followed by its output, so that the claim either cites
it or keeps its honest qualifier "no form or length parameter has an adherence study".

**Why this priority**: The qualifier is part of the claim wording; a reviewer will ask whether it was searched for.

**Independent Test**: Either a new verified full-text link addressing a structural parameter appears under C03-R2,
or the reason carries a `no_direct_search` trail of at least 6 logged queries across at least 2 sources.

**Acceptance Scenarios**:

1. **Given** a found study that measures structural-parameter adherence of a training-free generator on symbolic
   music, **When** verified, **Then** it is added as a link (direct if it tests the mechanism) with revision 3.
2. **Given** no such study after at least 6 queries across 2 or more sources, **When** the search closes, **Then** a
   `no_direct_search` entry lists the queries, sources, dates and the conclusion "none found".

### User Story 2 - Argument note stays accurate (Priority: P2)

The lead needs the argument note (at most 4 sentences) to follow only from counted links and concede the affect-only
limit and MeloForm's partial status.

**Independent Test**: The note names only counted works, is 4 sentences or fewer and states the strongest limit.

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is reviewed, **Then** it passes the "because" and "why" tests and
   contains a concession.

### Edge Cases

- A found study uses a trained model to realise structure (like MeloForm): recorded as indirect or partial, not direct.
- A found study is abstract-only or paywalled with no lawful OA copy: screened out and logged, not counted.
- Affect-mapping studies already counted are not duplicated by preprint/published versions.
- The search finds direct structural-parameter evidence that contradicts adherence: recorded as contrary and conceded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C03-R2 MUST keep at least 3 verified full-text counted links and at least 1 direct link.
- **FR-002**: A search for structural-parameter (form, length, section plan, repetition) adherence in training-free
  generators MUST be run and every query logged in `lit/search-log-C03.jsonl` (date, source, query, filters,
  returned, examined, notes).
- **FR-003**: If no direct structural-parameter study is found, the reason MUST gain a `no_direct_search` entry with at
  least 6 queries across at least 2 sources.
- **FR-004**: Any new link MUST be identity-checked (OpenAlex or Crossref), read in a cached OA PDF in `docs/pdf/` with
  recomputed sha256, with locator, own paraphrase, directness, limitations and counterevidence, `"revision": 3`.
- **FR-005**: Every screened work MUST have a row in `lit/screening-C03.csv`.
- **FR-006**: The `argument_note` MUST be 4 sentences or fewer, cite only counted or newly added works and concede the
  strongest limit.
- **FR-007**: Writes MUST be limited to `lit/C03.json`, `lit/search-log-C03.jsonl`, `lit/screening-C03.csv` (plus new
  PDFs in the gitignored `docs/pdf/`); no git writes.
- **FR-008**: New links MUST stay unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-009**: Quotes under 15 words; open access only.

### Key Entities

- **Reason C03-R2**: text, revised text, status, links, contrary, argument note, optional `no_direct_search`.
- **no_direct_search**: list of queries (date, source, query), sources count, conclusion.
- **Link**: as in the umbrella spec, plus revision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C03-R2 has 3 or more counted full-text links and 1 or more direct (baseline 3 and 1).
- **SC-002**: The structural-parameter gap is either closed by 1 verified link or documented by 6 or more logged
  queries across 2 or more sources.
- **SC-003**: The argument note is 4 sentences or fewer and states the strongest limit.
- **SC-004**: 0 new links lack identity check, sha256 or read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply.
- No scout candidates exist for C03-R2, so the merge step is empty; the work is the targeted gap search.
- OpenAlex is used with the owner key as a bearer header only, at most 60 searches; Crossref as second source.
- Implementation waits for the lead's "proceed".
