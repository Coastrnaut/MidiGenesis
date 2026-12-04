# Feature Specification: Evidence C19-R3 (licensing metadata documents reference origins)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-112, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-112 Evidence C19-R3 (licensing metadata documents reference origins). Merge the
scout-eval candidates for C19-R3 (Stober and Dornis 2026 TISMIR Generative AI training and copyright law,
doi:10.5334/tismir.258; Bandy and Vincent 2021 retrospective datasheet for BookCorpus, arXiv 2105.05241) after own
verification (identity, cached PDF in docs/pdf with sha256, locator read). Set revision 3, merged_from, music_domain.
Update the argument note (4 sentences or fewer, counted or newly merged links only, concede the strongest
counterevidence). Writes only lit/C19.json (C19-R3), lit/search-log-C19.jsonl, lit/screening-C19.csv. Ends
implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C19: "Provenance and similarity screening support
auditable overlap-risk assessment, not proof of originality." Pillar P5 in `docs/lab/paper/argument-map.md`.

Reason C19-R3 (text unchanged, `revised_text: "same"`): "Because licensing metadata documents reference origins."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C15-C16-C18-C19.json`):

- Counted links: 3, of which 1 direct.
  - Longpre et al. 2024, large-scale audit of dataset licensing and attribution (doi:10.1038/s42256-024-00878-8),
    indirect (text datasets).
  - Gebru et al. 2021, Datasheets for datasets (doi:10.1145/3458723), indirect (documentation proposal).
  - Agnew et al. 2025, Sound Check: auditing audio dataset practices (doi:10.1609/aies.v8i1.36528), direct (61 music
    datasets audited, including Lakh MIDI).
- Contrary: Longpre et al. (aggregator licences wrong or too permissive) and Agnew et al. (33% of music datasets likely
  infringing; inherited and mixed licences).
- The ledger baseline (2 verified, 0 direct) predates round 2; its progress block already records 3 verified, 1
  direct, so acceptance (>=3 links, >=1 direct) is met by counted links. The ledger baseline is lead-owned; this
  feature reports the difference and does not edit it.
- Round-2 argument-note verdict: sound ("Agnew counted; Gebru et al. is a documentation proposal, not an audit").

Scout candidates (revision 3, unreviewed):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| Stober and Dornis 2026, Generative AI training and copyright law, TISMIR 9(1) (doi:10.5334/tismir.258; arXiv 2502.15858) | `scout-eval/C19-R3.json` | supports | direct |
| Bandy and Vincent 2021, retrospective datasheet for BookCorpus (arXiv 2105.05241; NeurIPS Datasets and Benchmarks per OpenAlex) | `scout-eval/C19-R3.json` | supports | indirect |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: What does "direct" mean for C19? → A: Measured on music (audio or symbolic, modality recorded). Stober and Dornis
  is a legal analysis in a music venue with music examples but no measurement, so it is relabelled `indirect` with
  `music_domain: true`, the change from the scout label logged. Agnew et al. stays the only direct link.
- Q: Is a legal analysis eligible under the worker brief (which excludes opinion-only pieces)? → A: Yes, if the
  locator gives a reasoned legal analysis with cited law (a scholarly overview article in a peer-reviewed journal);
  its finding is worded as the authors' argument ("argue"), never as an observed effect. If the locator is opinion
  without legal or empirical grounding, drop and log.
- Q: Bandy and Vincent was read as arXiv v1 while OpenAlex lists a NeurIPS Datasets and Benchmarks version; which key?
  → A: Keep the arXiv key for the version read; check OpenAlex/proceedings for the published twin and record it; if
  the published text is retrieved and the locator matches, prefer the published identifier.
- Q: Which counterevidence is the strongest one the note must concede? → A: That licensing metadata is often missing,
  wrong or inherited (Longpre: aggregator licences wrong or too permissive; Agnew: a third of music datasets likely
  infringing), so metadata documents origins only when present and verified. Bandy and Vincent, if merged, is cited as
  showing that undocumented origins hide rights problems and that retrospective documentation recovers them.
- Q: Where is the PDF cache? → A: `docs/pdf/` (standing lead decision); `out/paper-cache` is only a legacy fallback.
- Q: How is closure reported? → A: The feature ends "implemented, awaiting re-review" and reports "counted N + merged
  pending M".
- Q: How are screening rows tied to this feature, given `screening-C19.csv` has no RP column? → A: The existing seven
  columns are kept; the `reason` text starts with "RP-112:" and states the verification outcome; search-log lines carry
  notes starting "RP-112".
- Q: C19.json has no `argument_note_revision` field; what value is set? → A: The field is created on C19-R3 with value 4
  (the note has had revisions 1-3: worker, round 2, lead review), matching the other claims after this pass.
- Q: Bandy and Vincent show that origin and licence documentation was missing for BookCorpus; is it also contrary
  evidence? → A: No. It goes only in `links`: its finding is that retrospective documentation recovered the origins and
  restrictions, which supports the reason; the "metadata is often missing or wrong" concession rests on the existing
  contrary entries (Longpre et al., Agnew et al.).

### Checklist review 2026-12-03

Added in the checklist pass before closing (no owner questions; the delivered files were read).

- Q: Which files decide the success criteria? → A: `lit/C19.json` (the C19-R3 object), `lit/search-log-C19.jsonl`,
  `lit/screening-C19.csv`, the reviewer files `lit/review-round*-C19.json` (a link is "counted" only when the lead's
  independent re-review gives it verdict `supports`, as read by `tools/integrate.py`), the cached PDFs in `docs/pdf/` and
  this feature's `verification.md` (the per-candidate audit table). No other source is needed.
- Q: Later review rounds and the red team changed C19-R3 after this feature closed; are FR and SC re-judged against the
  current file? → A: No. The FR/SC counts and the 4-sentence argument-note limit bind this feature's own output (the
  revision-4 note and the merges recorded in `screening-C19.csv` rows starting "RP-112:"), as checked in
  `review-round3-C19.json`. Later changes by review rounds 3-5 (`review-round3/4/5-C19.json`) and red team RP-156
  (`redteam-C19.json`): relabels, moves between reasons, red-team contrary merges, the narrowed `revised_text` and
  longer notes (current revision 6) are governed by those review files and by the RP-136 node word budget; the
  reviewer's label always wins over this feature's label (FR-008). For C19-R3: Stober and Dornis was restated partial in round 3, and red team RP-156 added three contrary audits; the ledger baseline mismatch stays a lead item.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - C19-R3 gains a music-community analysis and a second documentation audit (Priority: P1)

The integration lead needs C19-R3 to show why licensing metadata documents origins, with evidence from the music
community and from a documented audit, so a reviewer asking "why believe licence metadata traces where references
came from?" sees more than one framework proposal and two audits.

**Why this priority**: the ledger marks the reason P1; it carries the "auditable" half of C19 for reference material.

**Independent Test**: open `lit/C19.json` reason C19-R3; every new link has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3` and `merged_from`.

**Acceptance Scenarios**:

1. **Given** a scout candidate, **When** it passes identity, cache, locator and eligibility checks, **Then** it is
   merged into `links` with all scout fields kept and the three added fields.
2. **Given** a candidate fails any check, **When** screening runs, **Then** it is not merged and the reason is logged in
   `screening-C19.csv` and `search-log-C19.jsonl`.
3. **Given** a candidate already present in C19-R3 (by work key or twin), **When** merging, **Then** it is skipped and
   logged.

### User Story 2 - The unreliability of licence metadata is conceded (Priority: P1)

The note must state how the links jointly entail the reason and concede that metadata is often missing, wrong or
inherited, so it documents origins only when present and verified.

**Independent Test**: the note has at most 4 sentences, names only counted or newly merged works, and contains the
concession.

**Acceptance Scenarios**:

1. **Given** the merged set, **When** the note is rewritten, **Then** it is 4 sentences or fewer, cites only counted or
   newly merged works, and concedes the strongest counterevidence.

### Edge Cases

- Stober and Dornis exists as TISMIR article and arXiv 2502.15858: one work, keyed by the published DOI, arXiv recorded.
- Stober and Dornis concerns training data, while MidiGenesis uses declared reference material and no trained music
  model: the transfer limit is stated in `limitations` and reflected in the note.
- Bandy and Vincent is about text: `music_domain: false`, indirect.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful open-access copy into `docs/pdf`; if impossible,
  drop the candidate and log why.
- Another agent edits `lit/C19.json` concurrently: implementation waits for "proceed" and edits only C19-R3 of the
  freshly re-read file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref (or the arXiv
  record for preprints): title, authors, year and venue as resolved.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value; the
  entry's `source_url` records where the copy was fetched.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; the finding is a paraphrase of at
  most 2 sentences with quotes under 15 words, and numbers (for example 7,185 unique of 11,038 files) match the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-eval"` and
  `"music_domain": true|false`.
- **FR-005**: A candidate that is opinion-only under `lit/WORKER-BRIEF.md` MUST NOT be merged; legal analyses are
  worded as arguments, not findings.
- **FR-006**: Works already present in C19-R3 MUST be skipped and logged.
- **FR-007**: A failed candidate MUST be dropped, with the reason logged in `screening-C19.csv` and
  `search-log-C19.jsonl` (entries tagged RP-112).
- **FR-008**: Directness MUST follow the C19 rule (measured on music); round-2 labels of counted links are not changed;
  conflicting scout labels are relabelled and logged.
- **FR-009**: The C19-R3 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, state
  how they jointly entail the reason, concede the strongest counterevidence, and state the transfer limit (dataset- and
  training-data-level evidence, not per-reference records); `argument_note_revision` is created with value 4.
- **FR-010**: C19-R3 already has a counted direct link (Agnew et al.), so no `no_direct_search` entry is added.
- **FR-011**: Writes MUST be limited to the C19-R3 object of `lit/C19.json`, `lit/search-log-C19.jsonl` and
  `lit/screening-C19.csv`, plus this feature directory (`verification.md`); no git writes, no `.specify/feature.json`, no master artifacts (matrix, outline, ledger).
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review" and
  reports "counted N + merged pending M".
- **FR-013**: Screening rows MUST keep the existing seven CSV columns, with the `reason` text starting "RP-112:".

### Key Entities

- **Reason C19-R3**: text, revised text, status, links, contrary, note, argument note and its revision.
- **Link**: work key, identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from, music_domain.
- **Screening row / search-log line**: the decision trail for each candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 2 scout candidates for C19-R3 have a screening decision (merged or dropped, with reason).
- **SC-002**: C19-R3 keeps 3 counted links (1 direct) and gains up to 2 merged links, none of which raises the direct
  count unless measured on music.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from; 0 merged entries lack a cached file.
- **SC-004**: The argument note has at most 4 sentences and concedes that metadata documents origins only when present
  and verified.
- **SC-005**: No file outside the three permitted lit files and this feature directory changes during implement.

## Assumptions

- The lead commits; this feature makes no git writes; the ledger baseline mismatch is reported, not edited.
- Merged entries become counted only after the lead's independent re-review.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C19.json`.
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply; the OpenAlex key is sent only as a bearer header and is never printed, logged or stored; when keyed OpenAlex returns HTTP 429 the worker never falls back to keyless calls and uses Crossref, DataCite, the arXiv API or Europe PMC instead, logging the 429 in `search-log-C19.jsonl`; no Semantic Scholar, no paywall bypass, quotes under 15 words.
