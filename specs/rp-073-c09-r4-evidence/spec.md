# Feature Specification: Evidence C09-R4, self-contained archives enable snapshot transfer (RP-073)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-073, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-073 Evidence C09-R4. Reason (narrowed): Because self-contained archives of a
captured state (files plus machine-readable metadata or the needed environment) can be transferred and reused on
another machine; a bare archive does not make contents interpretable. Baseline 2 verified/0 direct (RO-Crate, CDE).
Merge and verify scout-repro C09-R4 candidates: Hentschel et al. 2025 Sci Data (direct per scout), Polfreman et al.
2006 Organised Sound (direct per scout), Boutard and Guastavino 2012 CMJ (qualifier/contrary). Apply round-2 note fix
(ReproZip partial; R4 rests on RO-Crate and CDE). Update note; no_direct_search if no direct. Writes only in
lit/C09.json, search-log, screening."

## Context and baseline

Reason C09-R4 (status narrowed). Matrix 2026-12-03:

| Work | Directness | Verdict | Counted |
|---|---|---|---|
| Soiland-Reyes et al. 2022, RO-Crate (doi:10.3233/DS-210053) | indirect | supports | yes |
| Guo and Engler 2011, CDE (USENIX ATC 2011) | indirect | supports | yes |
| Boettiger 2015, Docker for reproducible research (doi:10.1145/2723872.2723882) | indirect | partial | no |
| Steeves, Rampin, Chirigati 2020, ReproZip (doi:10.29173/iq969) | indirect | partial | no |

Contrary items recorded: RO-Crate Sec 5.2 (containers capture little metadata; public images may be deleted) and
Guercio, Barthelemy, Bonardi 2007 (SMC; archived live-electronics implementations become obsolete and do not record
intent).

Round-2 review verdict on the R4 argument note: revise. The ReproZip half of the cross-OS statement is unsupported
(tool description; hypothetical example). R4 rests on RO-Crate and CDE (2 countable, both indirect). The current note
(after 560379dd) applies this (ReproZip named as partial, not as support); it is rewritten here only to add the
merged items.

Open candidates (`lit/candidates/scout-repro/C09-R4.json`):

- Hentschel, Rammos, Neuwirth, Rohrmeier 2025, "A corpus and a modular infrastructure for the empirical study of
  (an)notated music", Scientific Data 12 (doi:10.1038/s41597-025-04976-z). Scout: direct, include. Versioned
  sub-corpora released as snapshots (tables plus a JSON descriptor) archived for retrieval.
- Polfreman, Sheppard, Dearden 2006, "Time to re-wire? Problems and strategies for the maintenance of live
  electronics", Organised Sound 11(3) (doi:10.1017/S1355771806001543). Scout: direct, include; saved settings become
  unusable when the reading software or device is obsolete unless stored in a self-describing form.
- Boutard and Guastavino 2012, "Following Gesture Following", Computer Music Journal 36(4)
  (doi:10.1162/comj_a_00147). Scout: indirect, contrary/qualifier; a-posteriori documentation misses process knowledge.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Is Hentschel et al. 2025 a direct link under the umbrella definition? → A: Yes, provisionally: it applies the
  mechanism (versioned snapshot released as files plus a machine-readable descriptor, archived for retrieval) to a
  symbolic-music corpus, the same standard by which the round-2 review accepted MOODS (a design report) as direct. It
  is recorded "direct (deployment report; reuse on other machines not measured)" and stays pending re-review; the lead's
  re-review label wins.
- Q: Is Polfreman et al. 2006 direct, and does it go into `links` or `contrary`? → A: Indirect (live electronics and
  audio settings, not symbolic music; the reviewer judged Guercio et al. the same way); scout label kept in
  `scout_directness`. It goes into `links` only if its locator shows that a self-describing record let a work be
  re-realised on other equipment (support for the positive half); if it shows only obsolescence, it goes into
  `contrary` as a limiting caveat beside Guercio et al.
- Q: Where does Boutard and Guastavino 2012 go? → A: `contrary`, indirect, as a qualifier: an after-the-fact archive
  misses process knowledge, which bounds "only as complete as what was captured".
- Q: Is `no_direct_search` added if Hentschel et al. is merged as direct but not yet re-reviewed? → A: The at least 6
  queries are run and logged (tag RP-073) in any case; the `no_direct_search` field is added only if Hentschel et al.
  is dropped at verification, so the trail exists if the re-review later rejects its directness.
- Q: How are the repository copies (Polfreman: UH research archive; Boutard: McGill eScholarship) identified? →
  A: Identity via Crossref on the DOI; locators and pages verified in the cached copy; any pagination difference from
  the version of record noted in `limitations`.
- Q (checklist review 2026-12-03): What does the `no_direct_search` string contain? → A: One line: the number of
  no-direct queries, their date and sources (with any citation-chain step), the result (no music-domain study measuring
  transfer or reuse of a project archive on another machine), the closest partial work, and the trail tag RP-073 in
  `lit/search-log-C09.jsonl` (later appended: the RP-146 red-team screened count).
- Q (checklist review 2026-12-03): When is `no_direct_search` written, given FR-007 and FR-013? → A: The queries are
  always run and logged (FR-013). The string is written whenever C09-R4 has no direct link after verification or after
  re-review (FR-007): review round 3 (`lit/review-round3-C09.json`) downgraded Hentschel et al. to partial and
  indirect, so the string was added then, as that review requested.
- Q (checklist review 2026-12-03): What does "provisional direct" allow the re-review to change? → A: Everything: the
  label, the verdict and whether the link counts. Round 3 made Hentschel et al. partial, indirect and not counted; the
  scout's "direct" stays in `scout_directness` and the latest review round's label wins (FR-010, Assumptions).
- Q (checklist review 2026-12-03): Where is the directness precedent recorded? → A: In
  `lit/review-round2-C07-C08-C09-C20.json`: the MOODS link entry (a design report accepted as direct) and the Guercio
  et al. entry (audio and live-electronics archives judged indirect for symbolic music).
- Q (checklist review 2026-12-03): How is "ReproZip kept out of supporting statements" audited? → A: No sentence of
  the note that presents support for R4 names ReproZip; it may appear only as a partial, non-counted work or in a
  concession. SC-003 counts such supporting citations (target 0).
- Q (checklist review 2026-12-03): What if Hentschel et al. fails verification or fewer than 3 links remain? → A: It
  is dropped and logged, `no_direct_search` is written (FR-007, FR-013), and the reason reports "counted N + merged
  pending M" (SC-002) with the honest shortfall per FR-001; no weak link is added to reach 3.
- Q (checklist review 2026-12-03): What if a no-direct query surfaces a music-domain archive transfer study? → A: It
  is screened and verified under FR-002; if it meets the umbrella direct definition it is merged into `links` (or
  `contrary` if it limits the reason) and `no_direct_search` is not written. None surfaced: Hentschel et al. 2025 is the
  closest and is partial, and the RP-146 red team screened 0 of 218 R4 works measuring such transfer.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets and limits? → A: No. FR-001,
  FR-006, SC-002 and SC-003 describe RP-073 as implemented (note of at most 4 sentences as first written). Review rounds
  3-5 (`lit/review-round3-C09.json`..`review-round5-C09.json`) and the RP-146 red-team merges (`merged_from:
  "redteam-RP-146"`: Ryan 2014 as a link; Trisovic et al., Shabani et al., Berweck, Samuel and Mietchen as contrary)
  later changed C09-R4 (3 counted links, 0 direct in `review-round5-C09.json`) and rewrote the note; those changes are
  governed by their review files.
- Q (checklist review 2026-12-03): How is OpenAlex used? → A: Only with the key file sent as a bearer header, never
  printed or logged. On HTTP 429 no keyless or anonymous OpenAlex call is made; identity and queries use Crossref,
  DataCite, the arXiv API or Europe PMC instead, and the 429 is logged in `lit/search-log-C09.jsonl`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The integration lead needs the three scout candidates for C09-R4 checked by a second reader and merged into the
reason's links or contrary list, so that R4 reaches at least 3 verified links and gains music-domain evidence if it
honestly exists.

**Why this priority**: R4 has only 2 counted links, both analogies; it is one of the thinnest reasons in the outline.

**Independent Test**: Each of the 3 candidates is in C09-R4 `links` or `contrary` with `revision: 3` and
`merged_from: "scout-repro"`, or absent with a logged drop reason.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator check out, **When** merged, **Then** it keeps all
   scout fields and gains `revision: 3` and `merged_from`.
2. **Given** a candidate failing any check, **When** screened, **Then** it is not merged and the reason is logged.
3. **Given** a candidate whose finding limits rather than supports the reason, **When** merged, **Then** it goes into
   `contrary` with a bearing, not into `links`.

### User Story 2 - Argument note follows only from counted or newly merged links (Priority: P1)

The lead needs the C09-R4 `argument_note` to rest on RO-Crate, CDE and any newly merged supporting link, to keep
ReproZip out of the supporting statements, and to concede the obsolescence and capture-completeness counterevidence.

**Why this priority**: The round-2 verdict was "revise"; the note must not overstate cross-machine reuse.

**Independent Test**: At most 4 sentences; supporting statements cite only counted or newly merged links; ReproZip is
not cited for support; at least 1 contrary work is named with a concession.

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** each supporting statement traces to a counted or
   merged link and merged links are marked pending re-review.

### User Story 3 - Directness recorded honestly (Priority: P2)

**Independent Test**: Either a merged link meets the umbrella direct definition (mechanism tested on symbolic music or
LLM music generation), or the reason carries `no_direct_search` (one-line string) with at least 6 logged queries over
at least 2 sources tagged RP-073.

### Edge Cases

- The scout labels a candidate "direct" but the work describes infrastructure without testing transfer or reuse: the
  verified directness is recorded and the scout label kept in `scout_directness`. Exception (Clarifications, lead
  decision 2026-12-03): Hentschel et al. stays provisionally direct on the MOODS precedent, pending re-review.
- A repository copy (Polfreman, Boutard) differs from the version of record: identity checked against Crossref; page
  locators verified against the copy read; difference noted in `limitations`.
- The cached PDF is missing or its hash differs: re-fetch lawfully once from the recorded open source; else drop.
- A candidate is about audio or live electronics rather than symbolic music: not direct under the umbrella definition.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C09-R4 MUST end with at least 3 verified full-text links (target 3, not a cap), or report honestly why
  not.
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, cached PDF in
  `docs/pdf/` with matching sha256, locator read by the implementer.
- **FR-003**: Each merged item MUST keep all scout fields and add `"revision": 3` and `"merged_from": "scout-repro"`.
- **FR-004**: Works already present under C09-R4 MUST be skipped.
- **FR-005**: Each candidate decision MUST be logged in `lit/screening-C09.csv`; each query in
  `lit/search-log-C09.jsonl` (notes tag RP-073).
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links, keep
  ReproZip out of supporting statements, and concede the strongest counterevidence.
- **FR-007**: If no link meets the direct definition, the reason MUST carry `no_direct_search` as a one-line string
  with at least 6 logged queries over 2 or more sources.
- **FR-008**: Writes MUST be limited to `lit/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-009**: Quotes under 15 words; open access only.
- **FR-010**: A merged item whose scout directness fails the umbrella definition MUST carry the verified `directness`
  and the scout label in `scout_directness`.
- **FR-011**: Merged items remain unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-012**: Placement: Hentschel et al. into `links` (direct, provisional); Boutard and Guastavino into `contrary`;
  Polfreman et al. into `links` (indirect) only if its locator shows re-realisation from a self-describing record,
  otherwise into `contrary`. The decision and its locator are logged in the screening file.
- **FR-013**: At least 6 no-direct queries over at least 2 sources are logged (tag RP-073) whatever the outcome;
  `no_direct_search` is written only if no direct link survives verification.

### Key Entities

- **Reason C09-R4**: id, text, revised text, status, links, contrary, argument_note, optional no_direct_search.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, cache sha256, cache file.
- **Screening record**, **Search-log record**: as in the worker brief.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 scout candidates decided (merged or dropped with a logged reason).
- **SC-002**: Reported as "counted N + merged pending M": closure towards the target of 3 counts only reviewed links
  (lead decision 2026-12-03); merged links awaiting re-review are reported separately (baseline counted 2).
- **SC-003**: Note at most 4 sentences, names at least 1 contrary work, 0 supporting citations of ReproZip.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: Either at least 1 direct link or at least 6 logged no-direct queries over at least 2 sources.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged; round-2 review directness labels win over
  worker and scout fields.
- PDF cache `docs/pdf/` (legacy fallback `out/paper-cache`).
- Implementation waits for the lead's "proceed"; RP-070..RP-073 edit `lit/C09.json` serially in ID order.
- The lead commits, reruns integration and organises the re-review.
