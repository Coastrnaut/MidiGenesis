# Feature Specification: Evidence C19-R1 (provenance traces transformations)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-110, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-110 Evidence C19-R1 (provenance traces transformations). Merge the scout-eval
candidates for C19-R1 (Souza et al. 2021 workflow provenance in scientific ML, doi:10.1002/cpe.6544 / arXiv
2010.00330; Attribution-by-design inference-time provenance in generative music, arXiv 2510.08062) after own
verification (OpenAlex/Crossref identity, cached PDF in docs/pdf with sha256, locator read). Set revision 3,
merged_from, music_domain. Update the argument note (4 sentences or fewer, counted or newly merged links only, concede
the strongest counterevidence). Writes only lit/C19.json (C19-R1), lit/search-log-C19.jsonl, lit/screening-C19.csv.
Ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C19: "Provenance and similarity screening support
auditable overlap-risk assessment, not proof of originality." Pillar P5 (bounded operation and honest evaluation) in
`docs/lab/paper/argument-map.md`; C19 sets what may not be concluded.

Reason C19-R1 (text unchanged, `revised_text: "same"`): "Because provenance traces transformations."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C15-C16-C18-C19.json`):

- Counted links: 2, of which 0 direct.
  - Miles et al. 2007, requirements of provenance in e-Science (doi:10.1007/s10723-006-9055-3), indirect.
  - Missier et al. 2016, provenance and data differencing (doi:10.1002/cpe.3035), indirect.
- Not counted: Foscarin et al. 2019, a diff procedure for music score files (doi:10.1145/3358664.3358671), labelled
  direct by the review but verdict `partial` (a score diff, not provenance; qualitative evaluation). It also sits in
  `contrary` (many OMR scores could not be compared).
- Ledger baseline: 2 verified, 0 direct (matches the counted state). Acceptance: >=3 verified links, >=1 direct if one
  exists, otherwise a logged search showing none.
- The argument note already carries the round-2 reviewer fix ("all countable evidence is from scientific workflows").

Scout candidates (revision 3, unreviewed):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| Souza et al. 2021, workflow provenance in the scientific ML lifecycle, CCPE (doi:10.1002/cpe.6544; arXiv 2010.00330) | `scout-eval/C19-R1.json` | supports | indirect |
| Morreale et al. 2025, Attribution-by-design: inference-time provenance in generative music systems, arXiv 2510.08062 (preprint) | `scout-eval/C19-R1.json` | supports | direct |

No `scout-contra/C19.json` candidate targets C19-R1 (both target C19-R2).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: What does "direct" mean for C19? → A: The mechanism measured on music (audio or symbolic, both count). A study
  that only argues or proposes, even about music, is not direct; the round-2 review labels of counted links win over
  worker fields.
- Q: Attribution-by-design (arXiv 2510.08062) is a position/framework paper with no evaluation; is it merged, and as
  what? → A: Read it against the worker brief's "opinion-only" exclusion. If its locator gives a reasoned analysis
  (for example, why post-hoc similarity cannot establish source) it may be merged with `directness: "indirect"`
  (not measured), `music_domain: true`, and the limitation stated; if it is opinion only, it is dropped and logged. It
  can never satisfy the direct-link requirement.
- Q: Souza et al. was also read in an earlier workshop version (arXiv 1910.04223); how many links? → A: One study,
  one link, keyed by the published DOI; the arXiv 2010.00330 author version is the read text, and the workshop version
  is recorded in a note only.
- Q: No direct link exists after merging; what is recorded? → A: A one-line `no_direct_search` string on C19-R1; the
  full query trail (at least 6 logged queries across 2 or more sources, tagged RP-110) goes in
  `lit/search-log-C19.jsonl`, reusing earlier C19-R1 queries already logged only if they are tagged and dated.
- Q: Which counterevidence must the note concede? → A: That after-the-fact reconstruction of transformations
  (Foscarin et al.: many OMR scores could not be compared) and similarity-based inference of source (as argued by
  Morreale et al., if merged) are unreliable, answered by recording provenance at edit or generation time; and that
  all countable provenance evidence is from non-music workflows.
- Q: Where is the PDF cache? → A: `docs/pdf/` (standing lead decision); `out/paper-cache` is only a legacy fallback.
- Q: How is closure reported? → A: Counted links only come from the lead's independent re-review. The feature ends
  "implemented, awaiting re-review" and reports "counted N + merged pending M".
- Q: The search log holds only one untagged C19-R1 query line so far; which queries back `no_direct_search`? → A: New
  queries run during implement: at least 6, over at least 2 sources (OpenAlex with the bearer key and Crossref; arXiv
  works are found through OpenAlex; Semantic Scholar is not used), each a JSON line with date, source, query, filters,
  returned, examined and notes starting "RP-110". Earlier untagged lines are kept unchanged and not counted toward the 6.
- Q: How are screening rows tied to this feature, given `screening-C19.csv` has no RP column? → A: The existing seven
  columns are kept (work_key, title, year, stage, decision, reason, claim_reason); the `reason` text starts with
  "RP-110:" and states the verification outcome; no column is added.
- Q: C19.json has no `argument_note_revision` field; what value is set? → A: The field is created on C19-R1 with value 4
  (the note has had revisions 1-3: worker, round 2, lead review fix), and the new note is revision 4.

### Checklist review 2026-12-03

Added in the checklist pass before closing (no owner questions; the delivered files were read).

- Q: Which files decide the success criteria? → A: `lit/C19.json` (the C19-R1 object), `lit/search-log-C19.jsonl`,
  `lit/screening-C19.csv`, the reviewer files `lit/review-round*-C19.json` (a link is "counted" only when the lead's
  independent re-review gives it verdict `supports`, as read by `tools/integrate.py`), the cached PDFs in `docs/pdf/` and
  this feature's `verification.md` (the per-candidate audit table). No other source is needed.
- Q: Later review rounds and the red team changed C19-R1 after this feature closed; are FR and SC re-judged against the
  current file? → A: No. The FR/SC counts and the 4-sentence argument-note limit bind this feature's own output (the
  revision-4 note and the merges recorded in `screening-C19.csv` rows starting "RP-110:"), as checked in
  `review-round3-C19.json`. Later changes by review rounds 3-5 (`review-round3/4/5-C19.json`) and red team RP-156
  (`redteam-C19.json`): relabels, moves between reasons, red-team contrary merges, the narrowed `revised_text` and
  longer notes (current revision 6) are governed by those review files and by the RP-136 node word budget; the
  reviewer's label always wins over this feature's label (FR-008). For C19-R1: Morreale et al. was merged by this feature and moved to C19-R2 `contrary` in review round 4 (answer type c), so it no longer counts for R1; Foscarin et al. was restated indirect and partial in round 3.
- Q: OpenAlex returned HTTP 429 for every keyed search on 2026-12-03; does the FR-009 trail still hold? → A: Yes. The trail is 5 Crossref direct-link queries and 2 DataCite queries (7 searches over 2 sources, top 10 each; a sixth Crossref call was a published-twin lookup and is not counted), then the same query strings rerun on the arXiv API and Europe PMC (task T035, which closed T019 by substitution); every attempt, including the 429s, is a line in `search-log-C19.jsonl` tagged RP-110. Keyless OpenAlex is never used.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - C19-R1 reaches three verified links (Priority: P1)

The paper's integration lead needs C19-R1 to rest on at least three verified full-text works showing that provenance
records let one trace how an output was derived, so that a reviewer asking "why believe provenance traces
transformations?" gets measured evidence rather than a requirements list.

**Why this priority**: C19-R1 is P1 (2 counted links, 0 direct); it carries the "auditable" half of C19.

**Independent Test**: open `lit/C19.json` reason C19-R1; every new link has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3` and `merged_from`.

**Acceptance Scenarios**:

1. **Given** a scout candidate, **When** it passes identity, cache, locator and brief-eligibility checks, **Then** it
   is merged into `links` with all scout fields kept and the three added fields.
2. **Given** a candidate fails any check (including the opinion-only exclusion), **When** screening runs, **Then** it is
   not merged and the reason is logged in `screening-C19.csv` and `search-log-C19.jsonl`.
3. **Given** a candidate already present in C19-R1 (by work key or a preprint/published twin), **When** merging,
   **Then** it is skipped and logged.

### User Story 2 - The missing direct link is shown, not hidden (Priority: P1)

The lead needs either a direct (measured on music) provenance link or a recorded search trail showing that none was
found, so the paper states honestly that C19-R1 rests on scientific-workflow analogues.

**Why this priority**: the acceptance criterion requires >=1 direct link or a logged search showing none.

**Independent Test**: C19-R1 has either a direct link or a one-line `no_direct_search`; `search-log-C19.jsonl` holds at
least 6 RP-110-tagged queries across 2 or more sources.

**Acceptance Scenarios**:

1. **Given** no merged link is measured on music, **When** the feature closes, **Then** `no_direct_search` is present
   and the trail is in the search log.

### User Story 3 - The strongest counterevidence is conceded (Priority: P1)

The argument note must state how the links jointly entail the reason and concede that after-the-fact reconstruction
fails on malformed records and that all countable evidence is non-music.

**Independent Test**: the note has at most 4 sentences, names only counted or newly merged works, and contains the
concession.

**Acceptance Scenarios**:

1. **Given** the merged set, **When** the note is rewritten, **Then** it is 4 sentences or fewer, cites only counted
   or newly merged works, and concedes the strongest counterevidence.

### Edge Cases

- Souza et al. exists as a journal article, an arXiv author version and an earlier workshop version: one study, one
  link.
- Attribution-by-design is labelled "direct" by the scout but has no measurement: relabelled indirect under the C19
  rule, with the change logged; it does not satisfy User Story 2.
- Attribution-by-design is also a candidate bearing on C19-R2 (similarity does not establish source): within C19-R1 it
  counts once; any C19-R2 use is RP-111's decision.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful open-access copy into `docs/pdf`; if impossible,
  drop the candidate and log why.
- Another agent edits `lit/C19.json` concurrently: implementation waits for the lead's "proceed" and edits only the
  C19-R1 object of the freshly re-read file.
- The target of 3 is not reached (Souza fails and Attribution-by-design is opinion-only): the shortfall is reported as
  unmet, never padded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref (or the arXiv
  record for preprints): title, authors, year and venue as resolved.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value; the
  entry's `source_url` records where the copy was fetched.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; the finding is a paraphrase of at
  most 2 sentences with quotes under 15 words, and any numbers match the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-eval"` and
  `"music_domain": true|false`; a study found by this feature's own direct search (FR-009) gets the same fields with
  `"merged_from": "rp-110-search"`.
- **FR-005**: A candidate that is opinion-only under `lit/WORKER-BRIEF.md` MUST NOT be merged; it is dropped and logged.
- **FR-006**: Works already present in C19-R1 MUST be skipped and logged.
- **FR-007**: A failed candidate MUST be dropped, with the reason logged in `screening-C19.csv` and
  `search-log-C19.jsonl` (entries tagged RP-110).
- **FR-008**: Directness MUST follow the C19 rule: direct = mechanism measured on music (audio or symbolic); the
  round-2 review labels of counted links are not changed; scout labels that conflict are relabelled and logged.
- **FR-009**: If no counted or merged link is direct, C19-R1 MUST gain a one-line `no_direct_search` string, backed by
  at least 6 new RP-110-tagged queries across 2 or more sources (OpenAlex and Crossref; on an OpenAlex HTTP 429, Crossref, DataCite, the arXiv API or
  Europe PMC, never keyless OpenAlex) in `search-log-C19.jsonl`.
- **FR-010**: The C19-R1 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, state
  how they jointly entail the reason, and concede the strongest counterevidence; `argument_note_revision` is created
  with value 4.
- **FR-011**: Writes MUST be limited to the C19-R1 object of `lit/C19.json`, `lit/search-log-C19.jsonl` and
  `lit/screening-C19.csv`, plus this feature directory (`verification.md`); no git writes, no `.specify/feature.json`, no master artifacts (matrix, outline, ledger).
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review" and
  reports "counted N + merged pending M".
- **FR-013**: Foscarin et al. MUST stay as it is (partial, not counted, in links and contrary); the note may cite it
  only as the counterevidence.
- **FR-014**: Screening rows MUST keep the existing seven CSV columns, with the `reason` text starting "RP-110:".

### Key Entities

- **Reason C19-R1**: text, revised text, status, links, contrary, note, argument note and its revision,
  `no_direct_search`.
- **Link**: work key, identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from, music_domain.
- **Scout candidate**: a proposed entry with `verdict_proposed`.
- **Screening row / search-log line**: the decision trail for each candidate and query.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 2 scout candidates for C19-R1 have a screening decision (merged or dropped, with reason).
- **SC-002**: C19-R1 holds at least 3 counted or newly merged supporting links (baseline 2 counted), unless candidates
  fail verification, in which case the shortfall is reported.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from; 0 merged entries lack a cached file.
- **SC-004**: Either 1 or more direct links exist, or `no_direct_search` is present with at least 6 RP-110 queries over
  at least 2 sources.
- **SC-005**: The argument note has at most 4 sentences and concedes the after-the-fact-reconstruction and non-music
  limits.
- **SC-006**: No file outside the three permitted lit files and this feature directory changes during implement.

## Assumptions

- The lead commits; this feature makes no git writes.
- Merged entries become counted only after the lead's independent re-review; the matrix, ledger baselines and
  `tools/integrate.py` are the lead's.
- 3 links is a target, not a cap.
- Souza et al. is a non-music study (`music_domain: false`); Attribution-by-design concerns music
  (`music_domain: true`).
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C19.json`.
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply (OpenAlex bearer key from file, arXiv PDF fetch at
  least 3 s apart, open access only); the OpenAlex key is sent only as a bearer header and is never printed, logged or stored; when keyed OpenAlex returns HTTP 429 the worker never falls back to keyless calls and uses Crossref, DataCite, the arXiv API or Europe PMC instead, logging the 429 in `search-log-C19.jsonl`; no Semantic Scholar, no paywall bypass, quotes under 15 words.
