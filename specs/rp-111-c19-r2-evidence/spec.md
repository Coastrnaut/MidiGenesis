# Feature Specification: Evidence C19-R2 (similarity flags possible overlap)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-111, P2)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-111 Evidence C19-R2 (similarity flags possible overlap). Merge the scout candidates
bearing on C19-R2 after own verification (OpenAlex/Crossref identity, cached PDF in docs/pdf with sha256, locator
read): scout-eval/C19-R2-offscope.json (Deng et al., Computational Copyright royalty model for music generative AI,
arXiv 2312.06646, proposed supports, direct) and scout-contra/C19.json (Flexer 2014 ISMIR inter-rater agreement in
audio music similarity, doi:10.5281/zenodo.1416969; Daikoku et al. 2020 PsyArXiv agreement among human and automated
similarity in a global music sample, doi:10.31234/osf.io/76fmq), both contrary. Set revision 3, merged_from,
music_domain. Update the argument note (4 sentences or fewer, counted or newly merged links only, concede the
strongest counterevidence). Writes only lit/C19.json (C19-R2), lit/search-log-C19.jsonl, lit/screening-C19.csv. Ends
implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C19: "Provenance and similarity screening support
auditable overlap-risk assessment, not proof of originality." Pillar P5 in `docs/lab/paper/argument-map.md`.

Reason C19-R2 (text unchanged, `revised_text: "same"`): "Because similarity flags possible overlap."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C15-C16-C18-C19.json`):

- Counted links: 3, all direct (measured or reviewed on music).
  - Yin et al. 2022, the originality report (doi:10.1007/s42979-022-01220-y), direct (symbolic).
  - Malandrino et al. 2022, music plagiarism detection (doi:10.1007/s10618-022-00835-2), direct (symbolic).
  - Velardo et al. 2016, symbolic melodic similarity review (doi:10.1162/comj_a_00359), direct (symbolic, review).
- Contrary: Velardo et al. (no common definition or ground truth for melodic similarity).
- Ledger baseline 3 verified, 3 direct; acceptance (>=3 links, >=1 direct) is already met. This P2 feature adds the
  strongest contrary evidence on the validity of similarity judgements and a music-measured attribution study.
- Round-2 argument-note verdict: sound, no change.

Scout candidates (revision 3, unreviewed):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| Deng et al. 2023 (v5 2025), Computational Copyright: royalty model for music generative AI, arXiv 2312.06646 (working paper) | `scout-eval/C19-R2-offscope.json` | supports | direct |
| Flexer 2014, inter-rater agreement in audio music similarity, ISMIR (doi:10.5281/zenodo.1416969) | `scout-contra/C19.json` | contrary | indirect |
| Daikoku et al. 2020, human and automated similarity in a global music sample, PsyArXiv (doi:10.31234/osf.io/76fmq) | `scout-contra/C19.json` | contrary | indirect |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: What does "direct" mean for C19? → A: Measured on music, audio or symbolic; the modality is recorded in
  `context` or `limitations` ("audio" or "symbolic"). Flexer and Daikoku et al. measure music similarity judgements on
  audio, so they are relabelled `direct` (audio) with the change from the scout label logged; contrary entries never
  raise the direct-link count.
- Q: The Deng et al. file is named "offscope" (found while searching C19-R3); does it belong to C19-R2? → A: Yes (lead
  decision): it measures perceived similarity against attribution on music generation, which is what C19-R2 is about.
- Q: Deng et al. shows similarity captured the most influential samples but missed broad causal contributions; links
  or contrary? → A: `links` (verdict supports: similarity flags some overlap), with the miss stated in its
  `counterevidence` field and conceded in the note; it is not also entered in `contrary` unless its locator shows a
  stronger negative finding.
- Q: Which counterevidence is the strongest one the note must concede? → A: That similarity judgements have bounded
  validity: human graders disagree, capping any algorithm (Flexer), and automated audio similarity barely tracks human
  judgement outside its repertoire (Daikoku et al.); together with Velardo's missing ground truth. The note concedes
  this and keeps the qualifier "possible overlap, not proof", with the modality gap stated (both contrary studies are
  audio; MidiGenesis screens symbolic material).
- Q: Attribution-by-design (arXiv 2510.08062) also bears on similarity versus source; is it merged here? → A: No. It is
  RP-110's candidate (C19-R1); RP-111 does not merge it.
- Q: Where is the PDF cache? → A: `docs/pdf/` (standing lead decision); `out/paper-cache` is only a legacy fallback.
- Q: How is closure reported? → A: The feature ends "implemented, awaiting re-review" and reports "counted N + merged
  pending M".
- Q: How are screening rows tied to this feature, given `screening-C19.csv` has no RP column? → A: The existing seven
  columns are kept (work_key, title, year, stage, decision, reason, claim_reason); the `reason` text starts with
  "RP-111:" and states the verification outcome; search-log lines carry notes starting "RP-111".
- Q: C19.json has no `argument_note_revision` field; what value is set? → A: The field is created on C19-R2 with value 4
  (the note has had revisions 1-3: worker, round 2, lead review), matching the other claims after this pass.
- Q: Flexer and Daikoku et al. both concern similarity validity; are they cited as one finding? → A: No, as two:
  Flexer bounds algorithm validity by human inter-rater agreement, Daikoku et al. measure human-machine agreement;
  the note may name them in one concession sentence but describes each result.

### Checklist review 2026-12-03

Added in the checklist pass before closing (no owner questions; the delivered files were read).

- Q: Which files decide the success criteria? → A: `lit/C19.json` (the C19-R2 object), `lit/search-log-C19.jsonl`,
  `lit/screening-C19.csv`, the reviewer files `lit/review-round*-C19.json` (a link is "counted" only when the lead's
  independent re-review gives it verdict `supports`, as read by `tools/integrate.py`), the cached PDFs in `docs/pdf/` and
  this feature's `verification.md` (the per-candidate audit table). No other source is needed.
- Q: Later review rounds and the red team changed C19-R2 after this feature closed; are FR and SC re-judged against the
  current file? → A: No. The FR/SC counts and the 4-sentence argument-note limit bind this feature's own output (the
  revision-4 note and the merges recorded in `screening-C19.csv` rows starting "RP-111:"), as checked in
  `review-round3-C19.json`. Later changes by review rounds 3-5 (`review-round3/4/5-C19.json`) and red team RP-156
  (`redteam-C19.json`): relabels, moves between reasons, red-team contrary merges, the narrowed `revised_text` and
  longer notes (current revision 7) are governed by those review files and by the RP-136 node word budget; the
  reviewer's label always wins over this feature's label (FR-008). For C19-R2: Deng et al. was merged into `links` by this feature and moved to `contrary` in review round 4 (answer type c); Velardo et al. was restated partial; Morreale et al. sits in R2 `contrary` by the round-4 review decision, not by an RP-111 merge (so the Clarification above still holds for this feature).

## User Scenarios & Testing *(mandatory)*

Stories are numbered in narrative order; by priority, User Story 2 (P1) is implemented first (tasks.md Phase 3),
then User Story 1 (P2).

### User Story 1 - Similarity flags are tied to a music-measured study (Priority: P2)

The integration lead needs C19-R2's support to include a measured music study of how far similarity tracks actual
derivation, so a reviewer asking "why believe similarity flags overlap?" sees both the detection evidence and its
limit.

**Why this priority**: the reason already meets acceptance; this adds depth (P2).

**Independent Test**: open `lit/C19.json` reason C19-R2; the new link has identity fields, a `docs/pdf` cache path with
a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3` and `merged_from`.

**Acceptance Scenarios**:

1. **Given** Deng et al., **When** it passes identity, cache and locator checks, **Then** it is merged into `links`
   with all scout fields kept and the three added fields.
2. **Given** a candidate fails any check, **When** screening runs, **Then** it is not merged and the reason is logged in
   `screening-C19.csv` and `search-log-C19.jsonl`.
3. **Given** a candidate already present in C19-R2, **When** merging, **Then** it is skipped and logged.

### User Story 2 - The validity limits of similarity are conceded (Priority: P1)

The lead needs the contrary evidence that similarity judgements are themselves unreliable (low inter-rater agreement;
weak human-machine agreement) merged and conceded, because C19 claims only "possible overlap".

**Why this priority**: the outline rules require counterarguments answered; this is the main threat to the "screening"
half of C19.

**Independent Test**: C19-R2 `contrary` holds each verified contrary candidate with a `bearing`; the note names the
strongest one and states the concession.

**Acceptance Scenarios**:

1. **Given** verified contrary candidates, **When** merged, **Then** each sits in `contrary` with locator, finding and
   bearing, `revision: 3`, `merged_from: "scout-contra"` and `music_domain: true`.
2. **Given** the merged set, **When** the note is rewritten, **Then** it is 4 sentences or fewer, cites only counted or
   newly merged works, and concedes the bounded validity of similarity.

### Edge Cases

- Deng et al. is a working paper with five arXiv versions: the version read (v5) is recorded; the key is the arXiv ID.
- Daikoku et al. is a PsyArXiv preprint possibly later published: check OpenAlex for a published twin; if found, key by
  the published DOI only if that text was read, otherwise keep the preprint key and record the twin.
- Flexer's Zenodo record (1416970) and DOI (zenodo.1416969, the concept or version DOI) differ: identity resolved via
  DataCite/OpenAlex and both numbers recorded.
- A scout directness label that conflicts with the C19 rule is relabelled with the change logged.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful open-access copy into `docs/pdf`; if impossible,
  drop the candidate and log why.
- Another agent edits `lit/C19.json` concurrently: implementation waits for "proceed" and edits only C19-R2 of the
  freshly re-read file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref or DataCite (or the
  arXiv/PsyArXiv record for preprints): title, authors, year and venue as resolved.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value; the
  entry's `source_url` records where the copy was fetched.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; the finding is a paraphrase of at
  most 2 sentences with quotes under 15 words, and any numbers (for example r < .2, the grader-agreement bound) match
  the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from"` (`"scout-eval"` for
  Deng et al., `"scout-contra"` for Flexer and Daikoku et al.) and `"music_domain": true|false`.
- **FR-005**: Candidates with scout verdict "contrary" MUST go to `contrary` (with a `bearing`); "supports" candidates go
  to `links`.
- **FR-006**: Works already present in C19-R2 MUST be skipped and logged.
- **FR-007**: A failed candidate MUST be dropped, with the reason logged in `screening-C19.csv` and
  `search-log-C19.jsonl` (entries tagged RP-111).
- **FR-008**: Directness MUST follow the C19 rule (measured on music; modality audio or symbolic recorded); the round-2
  labels of counted links are not changed; contrary entries never raise the direct count.
- **FR-009**: The C19-R2 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, state
  how they jointly entail the reason, and concede the strongest counterevidence; `argument_note_revision` is created
  with value 4.
- **FR-010**: C19-R2 already has direct links, so no `no_direct_search` entry is added.
- **FR-011**: Writes MUST be limited to the C19-R2 object of `lit/C19.json`, `lit/search-log-C19.jsonl` and
  `lit/screening-C19.csv`, plus this feature directory (`verification.md`); no git writes, no `.specify/feature.json`, no master artifacts.
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review" and
  reports "counted N + merged pending M".
- **FR-013**: The note MUST state the modality gap: both contrary studies are audio, the screening in question is
  symbolic.
- **FR-014**: Screening rows MUST keep the existing seven CSV columns, with the `reason` text starting "RP-111:".

### Key Entities

- **Reason C19-R2**: text, revised text, status, links, contrary, note, argument note and its revision.
- **Link**: work key, identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from, music_domain.
- **Contrary entry**: the link fields plus bearing.
- **Screening row / search-log line**: the decision trail for each candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 3 scout candidates for C19-R2 have a screening decision (merged or dropped, with reason).
- **SC-002**: C19-R2 keeps at least 3 counted links and at least 1 direct link (baseline 3 counted, 3 direct) and gains
  up to 1 merged supporting link and up to 2 merged contrary entries.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from; 0 merged entries lack a cached file.
- **SC-004**: The argument note has at most 4 sentences, names the bounded-validity finding, and keeps "possible
  overlap, not proof".
- **SC-005**: No file outside the three permitted lit files and this feature directory changes during implement.

## Assumptions

- The lead commits; this feature makes no git writes.
- Merged entries become counted only after the lead's independent re-review; the matrix, ledger baselines and
  `tools/integrate.py` are the lead's.
- All three candidates concern music (`music_domain: true`).
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C19.json`.
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply; the OpenAlex key is sent only as a bearer header and is never printed, logged or stored; when keyed OpenAlex returns HTTP 429 the worker never falls back to keyless calls and uses Crossref, DataCite, the arXiv API or Europe PMC instead, logging the 429 in `search-log-C19.jsonl`; no Semantic Scholar, no paywall bypass, quotes under 15 words.
