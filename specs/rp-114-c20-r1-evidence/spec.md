# Feature Specification: Evidence C20-R1 (pinned environments address a measured re-execution failure source)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-114, P2)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-114 Evidence C20-R1 (pinned environments address a measured re-execution failure
source). Merge scout-repro candidates for C20-R1 (mirdata ISMIR 2019 doi:10.5281/zenodo.3527749; Six et al. TISMIR 2018
doi:10.5334/tismir.4; Guix reproducible builds MSR 2025 doi:10.1109/MSR66628.2025.00115; Reproducible Builds IEEE
Software 2022 doi:10.1109/MS.2021.3073045) and scout-contra candidates targeting C20-R1 (Trisovic et al. 2022 already
present; Chen et al. ICSE 2022 doi:10.1145/3510003.3510163) after own verification. Set revision 3, merged_from,
music_domain. Update argument note. Writes only lit/C20.json (C20-R1), lit/search-log-C20.jsonl,
lit/screening-C20.csv. Ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C20: "An openly documented hybrid platform can
serve as a reproducible computational research instrument." Its revised claim limits reproducibility to the
deterministic offline path (seeded procedural generation, MGL compilation, export, metrics) and excludes LLM-dependent
outputs. Pillar P4 (safe, recorded state) in `docs/lab/paper/argument-map.md`.

Reason C20-R1 (status `narrowed`), original text "Because pinned artifacts enable replication."; revised text:
missing, undeclared or unpinned dependencies and environment drift are measured leading causes of failed re-execution
of shared research code, so pinning and archiving a complete, installable environment addresses that failure source
(but not data, path or nondeterminism failures, nor variance across seeds or data).

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C07-C08-C09-C20.json`):

- Counted links: 3, all direct (research-code re-execution studies).
  - Trisovic et al. 2022, research code quality and execution (doi:10.1038/s41597-022-01143-6).
  - Pimentel et al. 2021, Jupyter notebook reproducibility (doi:10.1007/s10664-021-09961-9).
  - Samuel and Mietchen 2024, biomedical notebook reproducibility (doi:10.1093/gigascience/giad113).
- Not counted (partial): Gundersen and Kjensmo 2018 (documentation rates), Boettiger 2015 (Docker perspective).
- Contrary: Bouthillier et al. 2021 (variance across seeds and data persists after pinning), Atil et al. (preprint;
  LLM outputs vary at "deterministic" settings).
- Ledger baseline 3 verified, 3 direct; the acceptance target of 3 is already met. The round-2 review accepted the
  argument note and noted that "direct" here means direct for research reproducibility, not music.
- X1 (`experiments.md`) lists C20-R1 as a claim it supports system-specifically (72/72 and 60/60 byte-identical
  regenerations for a fixed build, input and seed on one machine).

Scout candidates (revision 3, unreviewed; all cached in `docs/pdf/`):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| Bittner et al. 2019, mirdata: software for reproducible usage of datasets, ISMIR (doi:10.5281/zenodo.3527749) | `scout-repro/C20-R1.json` | include | direct |
| Six et al. 2018, a case for reproducibility in MIR: replication of an audio fingerprinter, TISMIR (doi:10.5334/tismir.4) | `scout-repro/C20-R1.json` | include | direct |
| Functional package management and reproducible builds at scale (Guix), MSR 2025 (doi:10.1109/MSR66628.2025.00115; arXiv 2501.15919) | `scout-repro/C20-R1.json` | include (supports + limits) | indirect |
| Lamb and Zacchiroli 2022, Reproducible Builds, IEEE Software (doi:10.1109/MS.2021.3073045; arXiv 2104.06020) | `scout-repro/C20-R1.json` | include | indirect |
| Trisovic et al. 2022 (already a counted R1 link) | `scout-contra/C20.json` | contrary | indirect |
| Chen et al. 2022, towards training reproducible deep learning models, ICSE (doi:10.1145/3510003.3510163; arXiv 2202.02326) | `scout-contra/C20.json` | contrary | indirect |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: What does "direct" mean for C20-R1? → A: The lead's C20 rule: reproducibility or documentation tested (re-executed,
  rebuilt, replicated, measured) on research software or a music-computing instrument. The three counted research-code
  studies stay direct (round-2 labels win); general software-package studies (Guix, Reproducible Builds) and GPU
  deep-learning training (Chen et al.) are indirect; a music-computing study is direct only if it measured something.
- Q: Where does mirdata go for C20-R1, given R1 excludes data failures? → A: Into `contrary` (scope-bounding, like
  Bouthillier et al.), if its locator shows that differing dataset copies or loaders changed results while code was
  the same: that is a failure environment pinning does not address. `directness: "direct"`, `music_domain: true`.
  It is never a supporting R1 link.
- Q: Where does Six et al. go for C20-R1? → A: Excluded from R1 as off-reason (its replication failures come from
  undocumented implementation details and different audio tools, R4's subject), unless the locator shows a dependency
  or environment failure; the exclusion is logged with "see RP-115/RP-117".
- Q: Are Guix (MSR 2025) and Reproducible Builds (IEEE Software 2022) supporting links? → A: Yes if verified: both
  report measured rebuild outcomes under pinned or controlled build environments (the IEEE Software paper is an
  experience report but gives measured status, so it is not opinion-only). Both `indirect`, `music_domain: false`,
  keyed by the published DOI with the arXiv version named as the read text; their residual failure sources (embedded
  build dates, timestamps, paths) are recorded as limitations.
- Q: How are the two scout-contra entries handled? → A: Trisovic et al. is already a counted R1 link: skipped and
  logged (its "deposited code mostly fails to run" bearing is R1's own premise, not contrary to the narrowed reason).
  Chen et al. goes into `contrary` (`indirect`, `music_domain: false`): identical code and seeds gave different
  training results through library and GPU nondeterminism, which R1's text already excludes; its record-and-replay
  remedy is noted.
- Q: Which counterevidence must the note concede? → A: The strongest is that pinning the environment leaves
  nondeterminism and data-version failures (Chen et al., mirdata if merged) and variance across seeds and data
  (Bouthillier et al.); hence the claim covers only the deterministic offline path, repeatability rather than
  robustness. Atil et al. (LLM nondeterminism) stays conceded.
- Q: Where is the PDF cache, and how are rows tagged? → A: `docs/pdf/` (standing lead decision); `out/paper-cache` is
  only a legacy fallback. Screening rows keep the seven existing columns with the `reason` text starting "RP-114:";
  search-log lines carry `notes` starting "RP-114". `no_direct_search` is not added (3 direct counted links).
- Q: C20.json has no `argument_note_revision` field; what is set? → A: The field is created on C20-R1 with value 2
  (revision 1 is the current worker note accepted in round 2); the new note is revision 2.
- Q (checklist review 2026-12-03): How do later rounds relate to this spec? → A: This spec governs the snapshot this
  feature delivered (revision-3 merges, note revision 2, `verification.md`). Later independent re-reviews
  (`lit/review-round3-C20.json` to `review-round5-C20.json`) and the RP-157 red-team merges (`merged_from:
  "redteam-RP-157"`) may count, relabel or add entries and rewrite the note; those changes are governed by the review
  files, not by this spec. Recorded outcomes: round 3 counted Malka et al. (indirect), kept Lamb and Zacchiroli partial
  (not counted) and relabelled Chen et al. ICSE 2022 indirect to direct for consistency with Rahman 2026; the note is
  now at revision 4. The 4-sentence limit and revision number of FR-010, FR-014 and SC-005 bind the note as this
  feature wrote it.
- Q: How is closure reported? → A: Counted links only come from the lead's independent re-review; the feature ends
  "implemented, awaiting re-review" and reports "counted 3 + merged pending M".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - C20-R1 keeps verified support and gains checked candidates (Priority: P1)

The paper's integration lead needs every scout candidate for C20-R1 decided on the reason's narrowed text, so that a
reviewer asking "why believe pinning addresses re-execution failure?" sees measured studies, and candidates about other
failure sources (data versions, undocumented details) are not passed off as support.

**Why this priority**: it is the merge work the ledger task exists for; the 3-link target is met, so quality and fit
matter more than count.

**Independent Test**: open `lit/C20.json` reason C20-R1; every new entry has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3` and `merged_from`;
every scout candidate has a screening row.

**Acceptance Scenarios**:

1. **Given** a candidate whose locator shows that pinned or declared environments change re-execution or rebuild
   outcomes, **When** it passes identity, cache and locator checks, **Then** it is merged into `links`.
2. **Given** a candidate whose locator shows a failure that environment pinning does not address (data versions,
   hardware nondeterminism), **When** it passes the checks, **Then** it is merged into `contrary` as scope-bounding
   evidence, consistent with the reason's "but not data ... or nondeterminism failures".
3. **Given** a candidate that bears on another reason only (for example, undocumented implementation details), **When**
   screened, **Then** it is excluded from C20-R1 with the reason logged (its use in R2 or R4 is that feature's decision).
4. **Given** Trisovic et al., already a counted R1 link, **When** merging, **Then** it is skipped and logged.

### User Story 2 - Directness stays honest (Priority: P1)

The lead needs directness labels that follow the C20 rule, so the paper can say whether any music-computing evidence
bears on R1.

**Independent Test**: every new entry's directness follows the C20 rule and differs from the scout label only with a
logged reason; counted links keep their round-2 labels.

**Acceptance Scenarios**:

1. **Given** the counted links are already direct, **When** the feature closes, **Then** no `no_direct_search` is
   needed, and the note states whether any direct link is from music computing.

### User Story 3 - The argument note concedes the strongest counterevidence (Priority: P1)

**Independent Test**: the C20-R1 note has at most 4 sentences, names only counted or newly merged works, states how
they jointly entail the reason, and concedes the strongest counterevidence.

**Acceptance Scenarios**:

1. **Given** the merged set, **When** the note is rewritten, **Then** it keeps the existing concessions (variance
   across seeds and data; LLM nondeterminism) and adds any merged contrary finding that is stronger.

### Edge Cases

- A work appears in several C20 reasons (mirdata, Six et al.): each reason decides on its own locator; within C20-R1
  the work is one entry at most.
- A candidate has a preprint and a published version (Guix, Reproducible Builds, Chen et al.): one link keyed by the
  published DOI, with the read version stated.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful open-access copy into `docs/pdf`; if impossible,
  drop and log.
- Another agent edits `lit/C20.json`: implementation waits for the lead's "proceed" and edits only the C20-R1 object
  of the freshly re-read file.
- All candidates fail or are off-reason: the reason keeps its 3 counted links; the outcome is reported, never padded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex plus the registry of its
  identifier type: Crossref for IEEE/ACM/journal DOIs, DataCite for the Zenodo DOI (mirdata), the arXiv record for
  preprints: title, authors, year and venue as resolved (research.md D4).
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value, with the source URL recorded (`source_url` or
  `cache_source_url`); on a mismatch the Edge Case rule applies (re-fetch, else drop and log).
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; the finding is a paraphrase of at
  most 2 sentences with quotes under 15 words, and any numbers match the text.
- **FR-004**: Merged entries, in `links` and in `contrary` alike, MUST keep all scout fields and add `"revision": 3`,
  `"merged_from": "scout-<name>"`, `"music_domain": true|false` and a `verification` block (data-model.md).
- **FR-005**: A candidate MUST be placed by what its locator shows against the narrowed R1 text: support (`links`),
  scope-bounding failure that pinning does not address (`contrary`), or off-reason (excluded, logged).
- **FR-006**: Works already present in C20-R1 (by work key or a preprint/published twin) MUST be skipped and logged.
- **FR-007**: A failed, excluded or skipped candidate MUST be logged in `screening-C20.csv` (decision include or
  exclude, `reason` starting "RP-114:", and for an off-reason work a pointer to the reason it bears on, e.g. "see
  RP-115/RP-117") and in `search-log-C20.jsonl` (`notes` starting "RP-114"). The per-candidate audit table is
  `specs/rp-114-c20-r1-evidence/verification.md`.
- **FR-008**: Directness MUST follow the C20 rule (reproducibility or documentation tested on research software or
  music-computing instruments); round-2 review labels of counted links are not changed; conflicting scout labels are
  relabelled and logged.
- **FR-009**: If no counted or merged link were direct, C20-R1 MUST gain a one-line `no_direct_search`; with 3 counted
  direct links this is not expected and its absence is reported.
- **FR-010**: The C20-R1 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, state
  how they jointly entail the reason, and concede the strongest counterevidence.
- **FR-011**: Writes MUST be limited to the C20-R1 object of `lit/C20.json`, `lit/search-log-C20.jsonl` and
  `lit/screening-C20.csv`; no git writes, no `.specify/feature.json`, no master artifacts (matrix, outline, ledger,
  counterarguments).
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review" and
  reports "counted N + merged pending M".
- **FR-013**: The existing counted links, partial links and contrary entries MUST stay unchanged.
- **FR-014**: The C20-R1 object MUST gain `argument_note_revision: 2` with the rewritten note.

### Key Entities

- **Reason C20-R1**: text, revised text, status, links, contrary, note, argument note.
- **Link / contrary entry**: work key, identity fields, access, locator, finding, entailment, context, limitations,
  directness, counterevidence, cache file and sha256, revision, merged_from, music_domain.
- **Scout candidate**: a proposed entry with `verdict_proposed` (and `target_reason` for scout-contra).
- **Screening row / search-log line**: the decision trail for each candidate and query.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 scout candidates for C20-R1 (4 scout-repro, 2 scout-contra) have a screening decision with reason.
- **SC-002**: C20-R1 keeps at least 3 counted supporting links; any merged addition is reported as pending.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from; 0 merged entries lack a cached file.
- **SC-004**: 0 merged supporting links whose locator concerns a failure source the reason excludes.
- **SC-005**: The argument note has at most 4 sentences and concedes at least the seed/data-variance and
  nondeterminism limits.
- **SC-006**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits; this feature makes no git writes.
- Merged entries become counted only after the lead's independent re-review; the matrix, ledger baselines and
  `tools/integrate.py` are the lead's.
- 3 links is a target, not a cap.
- mirdata and Six et al. concern music (`music_domain: true`); Guix, Reproducible Builds and Chen et al. do not.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C20.json`.
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply (OpenAlex bearer key from file, per-page at most 10,
  arXiv PDF fetch at least 3 s apart, open access only).
- A blind red team (RP-157) will later attack C20; this feature does not anticipate it beyond recording contrary
  evidence honestly.
