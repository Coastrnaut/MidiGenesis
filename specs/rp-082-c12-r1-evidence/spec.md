# Feature Specification: Evidence C12-R1, caller-side spend accounting and caps (RP-082)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-082, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-082 Evidence C12-R1. Reason (narrowed): Because LLM call costs are large,
heterogeneous and not reliably bounded by the model itself, so spend must be accounted and capped by the caller before
dispatch. Merge and verify the scout candidates for C12-R1 (scout-sys C12-R1.json, scout-contra C12.json), update the
argument note, keep >=3 verified full-text links with >=1 direct link. Writes only in lit/C12.json,
lit/search-log-C12.jsonl, lit/screening-C12.csv. Umbrella definitions from specs/rp-001-evidence-round2. Merged links
stay unreviewed until the lead's re-review."

## Context and baseline

Claim C12 (revised): budget reservation, per-role shares, at-most-once dispatch and explicit stop reasons can make
spending and incompleteness of LLM calls predictable and visible; supported in each home field and, for spend caps and
stop reasons, in LLM studies, not as a measured predictability gain for LLM music tools.

Reason C12-R1 (status narrowed) has 4 counted full-text links, 1 direct (matrix and round-2 review, 2026-12-03):

| Work | Directness (review) | Counted | Locator |
|---|---|---|---|
| FrugalGPT (Chen et al., arxiv:2305.05176) | indirect | yes | Sec 1, Table 1; Sec 2 |
| AI Agents That Matter (Kapoor et al., arxiv:2407.01502) | indirect | yes | Sec 2.2, Fig. 1 |
| Token-Budget-Aware LLM Reasoning (Han et al., findings-acl.1274) | indirect | yes | Sec 1; Sec 4, Fig. 2 |
| L1 (Aggarwal and Welleck, arxiv:2503.04697) | direct | yes | Sec 1; Sec 5; App. A.1-A.2 |
| Budget-Aware Tool Use / BATS (arxiv:2511.17006) | direct | no (verdict partial) | Sec 3.3, Tables 1-2; App. C.1 |

Contrary items already recorded: FrugalGPT (routing as alternative), BATS App. C.1 (caps rarely bind for strong
models). Round-2 review verdict on the note: did not fully follow (BATS attribution and budget figure); the review-fix
pass (commit 560379dd) rewrote it as argument_note_revision 3.

Open candidates for this reason:

- `lit/candidates/scout-sys/C12-R1.json` (6 items, all revision 3, unreviewed): Persistent Billable State
  (arxiv:2609.28585), OverThink (arxiv:2502.02542), CoIn (doi:10.18653/2026.findings-emnlp.363), The Cost of Dynamic
  Reasoning (doi:10.1109/hpca68181.2026.11408569), Do All Languages Cost the Same? (doi:10.18653/v1/2023.emnlp-main.614,
  scout: indirect), Budget Boundary Effects (arxiv:2609.38699, also proposed for C12-R4).
- `lit/candidates/scout-contra/C12.json`: Do NOT Think That Much (arxiv:2412.21187), contrary for C12-R1
  (token use hard to predict before dispatch, so reservations over-reserve or truncate).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which definition of "direct" applies? → A: Lead's standing decision for C10-C12: "direct" means the mechanism
  tested in LLM agents or LLM applications. Directness labels in the round-2 review files win over worker or scout
  fields. Every merged link also gets `"music_domain": true|false` (all C12-R1 candidates are expected false).
- Q: Where must candidate PDFs be cached and checked? → A: `docs/pdf/` (gitignored) is the PDF cache;
  `out/paper-cache` is only a legacy fallback. The sha256 is recomputed from the file and compared with the scout's
  `cache_sha256`.
- Q: What counts toward closure (">=3 verified, >=1 direct")? → A: Only reviewed (counted) links. Merged links do not
  count until the lead's independent re-review; the feature ends "implemented, awaiting re-review". With 4 counted
  links and 1 direct (L1), the baseline already meets the acceptance; merging adds representativeness, not closure.
- Q: A candidate proposed for two reasons (Budget Boundary Effects, R1 and R4)? → A: Verified once, merged into each
  reason where its finding passes that reason's because/why test; for C12-R1 its strict-cap finding (unfinished,
  billed prefixes) is also recorded in `contrary`.
- Q: How many candidates to merge? → A: All that verify and pass the why test (3 is a target, not a cap); a candidate
  that only restates an already-counted finding may be screened out as redundant, with the reason logged.
- Q: Where does `no_direct_search` go if needed? → A: Not needed (L1 is a counted direct link). If the re-review later
  removed L1, a one-line `no_direct_search` string would be added and the query trail logged in
  `lit/search-log-C12.jsonl` tagged `RP-082`.
- Q: Where do audit trace tables live? → A: Inside this feature directory (for example `verification.md`), never in
  scratch.
- Q: The reviewer checklist `checklists/evidence.md`? → A: Stays open for the independent reviewer; implement notes
  this and proceeds.
- Q: `.specify/feature.json` persistence? → A: Skipped (engineering owns it); `SPECIFY_FEATURE_DIRECTORY` and
  `SPECIFY_FEATURE_NO_PERSIST=1` are set per command.
- Q (clarify pass): Where does the scout-contra item (Do NOT Think That Much, arxiv:2412.21187) go? → A: Into C12-R1 `contrary` only, with its bearing (pre-dispatch reservations either over-reserve or truncate) answered or conceded in the note; it is not a supporting link.
- Q (clarify pass): In what order do the four C12 evidence features edit `lit/C12.json`? → A: Serially, R1 → R2 → R3 → R4, each re-reading the file before its edit; the shared Budget Boundary Effects verification is done once, in RP-082, and reused by RP-085.
- Q (clarify pass): Do attack-setting studies (OverThink, Persistent Billable State) pass the why test for "not reliably bounded by the model"? → A: Yes, if verified, with the limitation that the blow-up is adversarially induced; they show the model does not bound its own spend when inputs change, which is the reason's premise.
- Q (checklist review 2026-12-03): Do the verification checks in FR-002 apply to contrary candidates? → A: Yes. Every candidate, scout-contra items and contrary-only placements included, passes identity, cached-PDF sha256 and own-read locator before it is written to `links` or `contrary`.
- Q (checklist review 2026-12-03): Which item is the "strongest counterevidence" the note must answer or concede? → A: The `contrary` entry (or `counterevidence` field of a link) whose finding, if true, most directly denies the reason's because-clause rather than only narrowing its scope; ties go first to a counted or reviewed item, then to the larger measured effect on LLM calls. The implementer names the pick in `verification.md`.
- Q (checklist review 2026-12-03): May contrary items be cited for support? → A: No. "Follows only from counted or newly merged links" means supporting statements cite `links` entries only; `contrary` entries appear only in the concession or answer. A work present in both lists may be cited for its supporting finding.
- Q (checklist review 2026-12-03): Which version's text and numbers are recorded for a preprint/published pair? → A: The published DOI is the `work_key` and the preprint ID goes in `arxiv`; `finding`, `locator` and numbers come from the text actually read (the cached file), and `version`/`limitations` say which text that was. Differences from the published version are logged in `verification.md`.
- Q (checklist review 2026-12-03): How are the 4 sentences counted? → A: A sentence ends at ".", "?" or "!" followed by whitespace or the end of the note; abbreviations ("et al.", "Sec.", "Fig.", "e.g."), decimals and identifiers do not end a sentence, and semicolons do not split one.
- Q (checklist review 2026-12-03): What field records "implemented, awaiting re-review"? → A: Each merged item's `review_status: "awaiting re-review"` (data-model.md) plus the feature report; the lead's re-review replaces it with the review verdict (for example `reviewed: supports, counted (independent-review-round3-C12, ...)`).
- Q (checklist review 2026-12-03): Does the 4-sentence limit bind the note after later rounds? → A: It binds the note as this task wrote it (revision recorded in `verification.md`). Later independent review rounds (`lit/review-round3..6-C12.json`) and the RP-149 red-team response rewrite the note under their own decisions and the RP-129 word budget; that conflict with the umbrella 4-sentence rule is reported to the lead, not resolved here.
- Q (checklist review 2026-12-03): Where is the adversarial transfer limit recorded? → A: In the merged item's `limitations` field (for example "blow-up adversarially induced; typical spend not measured"), not only in the note.
- Q (checklist review 2026-12-03): What is "only restates an already-counted finding" (redundancy)? → A: A verified candidate whose finding duplicates a counted link without adding a new method, setting or measured quantity (research.md D6); such a candidate is screened out with reason "redundant" in `lit/screening-C12.csv`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The paper's integration lead needs the scout candidates for C12-R1 checked by a second person and merged into the
reason's links or contrary list, so that the reason rests on verified, representative evidence, including the
strongest contrary result.

**Why this priority**: Candidates are unreviewed; a hostile reviewer would first ask whether new citations were read.

**Independent Test**: Open `lit/C12.json`: each of the 7 candidates for C12-R1 is present in the reason's `links` or
`contrary` with `revision: 3` and `merged_from: "scout-<name>"`, or is absent with a logged drop reason in
`lit/screening-C12.csv`.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator check out, **When** merged, **Then** it keeps all
   scout fields and gains `revision: 3`, `merged_from` and `music_domain`.
2. **Given** a candidate whose identity, PDF or locator fails, **When** screened, **Then** it is not merged and the
   screening file records why.
3. **Given** a candidate already present under C12-R1 (same work key, or preprint and published versions of one
   study), **When** merging, **Then** it is skipped.

### User Story 2 - Argument note follows only from counted or newly merged links (Priority: P1)

The lead needs the C12-R1 `argument_note` to say how the counted and merged links jointly entail the reason and to
concede or answer the strongest counterevidence (provider max_tokens, caps rarely binding, unpredictable reasoning
length).

**Independent Test**: At most 4 sentences; every supporting statement traces to a link in C12-R1; the strongest
contrary work is named with a rebuttal or concession.

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** it passes the because and why tests and names
   the strongest counterevidence.

### User Story 3 - Directness recorded honestly (Priority: P2)

The lead needs each merged link's directness set under the LLM-application definition, with the review label winning
over the scout label, and the music gap stated.

**Independent Test**: Each merged link has `directness` and `music_domain`; any change from the scout label keeps the
scout label in `scout_directness`.

### Edge Cases

- An arXiv ID or DOI resolves to a different title or author list: dropped and logged.
- The cached PDF is missing in `docs/pdf` or its sha256 differs: re-fetch lawfully once (open access only); if it
  still fails, drop and log.
- The locator does not contain the paraphrased finding: correct from own reading (logged) or drop.
- A finding cuts both ways (Budget Boundary Effects; OverThink shows cost blow-up but is an attack setting): merged
  with the limitation stated, and the contrary side recorded.
- A candidate fits another reason better: not moved; noted for the lead.
- Another agent is editing `lit/C12.json`: implementation waits for the lead's "proceed" and re-reads the file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C12-R1 MUST keep at least 3 counted full-text links and at least 1 counted direct link (baseline 4 and
  1); merged links are reported separately as awaiting re-review.
- **FR-002**: Each candidate MUST be verified before merging: identity against OpenAlex or Crossref (arXiv ID through
  OpenAlex), cached PDF in `docs/pdf` with matching sha256, and the locator read by the implementer.
- **FR-003**: Each merged item MUST keep all scout fields (a scout `directness` changed under FR-007 moves to `scout_directness`) and add `"revision": 3`, `"merged_from": "scout-<name>"` and
  `"music_domain"`.
- **FR-004**: Candidates already present under C12-R1 MUST be skipped; preprint and published versions count once.
- **FR-005**: Every verification query MUST be logged in `lit/search-log-C12.jsonl` tagged `RP-082`, and every
  decision in `lit/screening-C12.csv`, with stage and reason.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links, and
  concede or answer the strongest counterevidence.
- **FR-007**: Directness MUST follow the round-2 review label where one exists, else the LLM-application definition;
  a changed scout label is kept in `scout_directness`.
- **FR-008**: Writes MUST be limited to `lit/C12.json`, `lit/search-log-C12.jsonl`, `lit/screening-C12.csv` and this
  feature directory (audit trace tables included); no git writes, no `.specify/feature.json` edits.
- **FR-009**: Quotes MUST stay under 15 words; only open-access full text; no paywall bypass.
- **FR-010**: Merged links MUST remain unreviewed; the feature ends "implemented, awaiting re-review".

### Key Entities

- **Reason C12-R1**: id, text, revised text, status, links, contrary, argument_note, note.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, cache sha256, cache file.
- **Screening record**: work_key, title, year, stage, decision, reason, claim_reason.
- **Search-log record**: date, source, query, filters, returned, examined, notes (with RP id).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 of 7 candidates for C12-R1 are decided (merged or dropped with a logged reason).
- **SC-002**: C12-R1 still has at least 3 counted full-text links and at least 1 counted direct link.
- **SC-003**: The argument note has at most 4 sentences and names at least 1 contrary work.
- **SC-004**: 0 merged items lack an identity check, cache hash or own-read locator.
- **SC-005**: 100% of merged items carry `revision`, `merged_from`, `music_domain` and a directness label.

## Assumptions

- The umbrella definitions in `specs/rp-001-evidence-round2` apply, with the lead's standing decisions overriding
  where they differ (LLM-application directness for C12, `docs/pdf` cache).
- Implementation (Phase B) starts only after the lead's "proceed"; `lit/C12.json` is re-read first.
- The lead commits, reruns integration and organises the independent re-review.
- OpenAlex access uses the owner key only as a bearer header; arXiv PDFs are fetched directly with at least 3 s
  spacing (60 s wait on HTTP 429).
