# Feature Specification: Evidence C20-R4 (code, documented settings and derivation trails let outsiders inspect results)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-117, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-117 Evidence C20-R4 (available code, documented settings and recorded derivation
trails let reviewers and auditors inspect how results were produced). Merge scout-repro candidates for C20-R4 (Urbano et
al. JIIS 2013 doi:10.1007/s10844-013-0249-4; Six et al. TISMIR 2018 doi:10.5334/tismir.4; annotated-corpus
infrastructure Scientific Data 2025 doi:10.1038/s41597-025-04976-z; Gesture Following CMJ 2012 doi:10.1162/comj_a_00147)
after own verification; set revision 3, merged_from, music_domain; update argument note; writes only lit/C20.json
(C20-R4), search-log-C20.jsonl, screening-C20.csv; ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C20 (pillar P4): an openly documented platform can
serve as a reproducible computational research instrument, limited to the deterministic offline path; R4 carries the
"auditable" half.

Reason C20-R4 (status `narrowed`), original text "Because traceable evidence supports audit."; revised text: available
code, documented settings and recorded derivation trails let reviewers and auditors inspect how results were produced.

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C07-C08-C09-C20.json`):

- Counted links: 3, of which 1 direct.
  - Pineau et al. 2021, NeurIPS 2019 reproducibility program (JMLR 22), direct.
  - Raji et al. 2020, SMACTR end-to-end internal audit framework (doi:10.1145/3351095.3372873), indirect.
  - Raff 2019, quantifying independently reproducible ML research (arXiv 1909.06674), indirect, correlational.
- Not counted (partial): Simmhan et al. 2005, provenance survey (doi:10.1145/1084805.1084812).
- Contrary: Pineau et al. Sec 2.4 (citing Raff: author help mattered), Raff Sec 3.2 (code release not significantly
  related to independent reproduction; reproducer avoided authors' code).
- Ledger: baseline field says 2 verified, 1 direct, progress says 3; the matrix shows 3 counted (stale baseline,
  reported to the lead, not edited here). Round-2 note fix ("associated with", correlational) is already applied.
- No counted link concerns music.

Scout candidates (revision 3, unreviewed; all cached in `docs/pdf/`):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| Urbano, Schedl and Serra 2013, Evaluation in music information retrieval, JIIS (doi:10.1007/s10844-013-0249-4) | `scout-repro/C20-R4.json` | include | indirect |
| Six et al. 2018, a case for reproducibility in MIR (fingerprinter replication), TISMIR (doi:10.5334/tismir.4) | `scout-repro/C20-R4.json` | include | direct |
| Annotated-score corpus and modular infrastructure, Scientific Data 2025 (doi:10.1038/s41597-025-04976-z) | `scout-repro/C20-R4.json` | include | direct |
| Gesture Following documentation case, Computer Music Journal 2012 (doi:10.1162/comj_a_00147) | `scout-repro/C20-R4.json` | include | indirect |

No `scout-contra/C20.json` candidate targets C20-R4.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: How are the four candidates labelled under the C20 rule? → A: Six et al. (a replication that had to guess details
  missing from the paper, with measured agreement) is direct. The annotated-corpus paper describes a recording and
  validation infrastructure without testing whether outsiders could audit it: indirect, despite the scout's "direct"
  (relabel logged). Urbano et al. (survey of MIR evaluation practice) and the CMJ documentation case are indirect.
  All four `music_domain: true`.
- Q: When is a survey, infrastructure or case paper merged rather than dropped as opinion-only? → A: Merged (as
  indirect) only if its locator reports observed facts or reasoned analysis of specific practices: Urbano et al. must
  name concrete practices (private collections, undescribed measures) and their consequence; the CMJ case must report
  what was lost when documentation was reconstructed after the fact; the corpus paper must state what its recorded
  history lets a user trace. Advice alone is dropped and logged.
- Q: Which counterevidence must the note concede? → A: Raff's null result for code release stays conceded (reproducer
  avoided authors' code). Six et al. adds that even with released code and a careful reimplementation, values differed
  and some conditions could not be replicated, so trails make derivation inspectable but do not guarantee equal
  results; Pineau Sec 2.4 (author help mattered) stays as tacit-knowledge caveat.
- Q: The ledger baseline (2 verified) differs from the matrix (3 counted); what is used? → A: The matrix (3 counted:
  Pineau, Raji, Raff; 1 direct). The stale ledger baseline is reported to the lead and not edited here.
- Q: Where is the PDF cache, how are rows tagged, and what note revision is set? → A: `docs/pdf/` (standing lead
  decision; `out/paper-cache` only a legacy fallback). Screening `reason` text starts "RP-117:"; search-log `notes`
  start "RP-117". `argument_note_revision` is created on C20-R4 with value 3 (worker note, lead pass after round 2,
  this rewrite). `no_direct_search` is not needed (Pineau is direct). Closure is "counted 3 + merged pending M",
  "implemented, awaiting re-review".
- Q (checklist review 2026-12-03): How do later rounds relate to this spec? → A: This spec governs the snapshot this
  feature delivered (four revision-3 merges, note revision 3, `verification.md`). Later independent re-reviews
  (`lit/review-round3-C20.json` to `review-round5-C20.json`) and the RP-157 red-team merges may count, relabel, move or
  remove entries (for example, round 3 moved Gundersen and Kjensmo 2018 to `contrary` and removed Raff and Farris) and
  rewrite the note (now revision 7); those changes are governed by the review files, and FR-011 binds only this
  feature's own edits. The 4-sentence limit and revision number of FR-008, FR-012 and SC-005 bind the note as this
  feature wrote it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - C20-R4 gains checked music-computing support (Priority: P1)

The integration lead needs C20-R4 links that show, in music computing, that missing code or settings blocked outsiders
from checking results, or that recorded trails let them check, so the "auditable" half of C20 does not rest only on ML
review programs and a corporate audit framework.

**Why this priority**: C20-R4 is P1 with 1 direct counted link; no counted link is from music.

**Independent Test**: open `lit/C20.json` reason C20-R4; every new entry has identity fields, a `docs/pdf` cache path
with matching sha256, a locator read by the worker, a paraphrased finding, directness, `music_domain`, `revision: 3` and
`merged_from`.

**Acceptance Scenarios**:

1. **Given** Six et al.'s replication, which had to guess details missing from the paper, **When** the checks pass,
   **Then** it is merged into `links` as direct (tested on a music-computing instrument).
2. **Given** a candidate that only describes an infrastructure or argues a position without testing it (the corpus
   paper, Urbano et al., the CMJ case), **When** screened, **Then** it is merged as indirect with that limitation
   stated if its locator gives reasoned or observed support, or dropped under the worker brief's opinion-only rule.
3. **Given** any check fails, **When** screening runs, **Then** it is dropped and the reason logged.

### User Story 2 - Directness is honest (Priority: P1)

**Independent Test**: "direct" is given only where reproducibility or documentation was tested (replicated, re-run,
audited) on research software or a music-computing instrument; an infrastructure description is not direct even if
it concerns music; scout labels that conflict are relabelled and logged.

### User Story 3 - The argument note concedes the strongest counterevidence (Priority: P1)

**Independent Test**: the note has at most 4 sentences, cites only counted or newly merged works, keeps Raff's null
result for code release conceded, and adds any stronger merged counterevidence (for example, Six et al.: a replication
reproduced the correlation but not the values).

### Edge Cases

- Six et al. is also a candidate for R1 and R2: each reason decides on its own locator.
- The corpus paper's "trace how each annotated score came about" is a design property: it may support "recorded
  derivation trails make derivation inspectable" only as indirect, not as a tested audit.
- The CMJ paper argues that documentation must be recorded during creation: support for "recorded trails" only if the
  locator reports the case's observed losses, not only advice.
- Urbano et al. is a survey: kept only if its locator gives reasoned analysis of specific practices (private data,
  undocumented measures) rather than opinion.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful copy; if impossible, drop and log.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text under `docs/pdf` whose recomputed sha256
  equals the recorded value; for author copies, the copy's provenance (repository URL) is recorded and `version` says
  "author copy". Locators cite the pages of the copy that was read; where the author copy's pagination differs from
  the journal, the locator says "author copy pp. N" and names the section, so a re-reviewer can find it in either
  version (research.md D1).
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; finding paraphrased in at most 2
  sentences, quotes under 15 words, numbers matching the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-repro"`,
  `"music_domain": true|false` and a `verification` block including `eligibility` (data-model.md); the per-candidate
  audit table is `specs/rp-117-c20-r4-evidence/verification.md`.
- **FR-005**: Each candidate's eligibility MUST be recorded as one of: tested (a replication, re-run or audit is
  reported), observed case (the locator reports what happened in a specific case), reasoned analysis (the locator names
  specific practices and their consequence), or opinion-only (advice or position without either). Opinion-only
  candidates (worker brief) MUST NOT be merged; they are dropped and logged.
- **FR-006**: Directness MUST follow the C20 rule (reproducibility or documentation tested on research software or
  music-computing instruments): only eligibility "tested" may be labelled direct, so an infrastructure description is
  indirect even when it concerns music; counted links keep their round-2 labels.
- **FR-007**: Decisions MUST be logged in `screening-C20.csv` (reason text starting "RP-117:") and
  `search-log-C20.jsonl`.
- **FR-008**: The C20-R4 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, and
  concede the strongest counterevidence: keep Raff Sec 3.2 (code release not significant; the reproducer avoided the
  code) and Pineau Sec 2.4 (author help), and add Six et al. (values differed and some conditions could not be
  replicated), so trails make derivation inspectable without guaranteeing equal results.
- **FR-009**: Writes MUST be limited to the C20-R4 object of `lit/C20.json`, `lit/search-log-C20.jsonl` and
  `lit/screening-C20.csv`; no git writes, no `.specify/feature.json`, no ledger edit (the stale baseline is reported).
- **FR-010**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review".
- **FR-011**: Existing counted, partial and contrary entries MUST stay unchanged.
- **FR-012**: The C20-R4 object MUST gain `argument_note_revision: 3` with the rewritten note.

### Key Entities

- **Reason C20-R4**: text, revised text, status, links, contrary, note, argument note.
- **Link / contrary entry**: identity fields, locator, finding, entailment, limitations, directness, cache file and
  sha256, revision, merged_from, music_domain.
- **Screening row / search-log line**: decision trail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 scout candidates have a screening decision with reason.
- **SC-002**: C20-R4 keeps at least 3 counted links; if any music candidate is merged, at least 1 link is from music
  computing.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from.
- **SC-004**: 0 merged entries labelled direct whose locator reports no test of reproducibility or documentation.
- **SC-005**: The note has at most 4 sentences and keeps the code-release concession.
- **SC-006**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits and re-reviews; no git writes here.
- 3 links is a target, not a cap.
- All four candidates concern music (`music_domain: true`).
- Phase B starts only after the lead's "proceed".
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply (OpenAlex bearer key, per-page at most 10, open access).
