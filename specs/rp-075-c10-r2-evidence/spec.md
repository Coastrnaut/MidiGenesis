# Feature Specification: Evidence C10-R2 (data minimization and what LLM payloads carry)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-075, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-075 Evidence C10-R2. Merge the scout-sys candidates for C10-R2 (IMC 2025 LLM-app data
collection doi:10.1145/3730567.3732912; Rescriber CHI 2025 doi:10.1145/3706598.3713701; arXiv 2610.41045 mental-health
exposure; LLM-Redactor arXiv 2604.12064 as contrary) after own verification; revision 3, merged_from, music_domain;
update the argument note; writes only lit/C10.json (C10-R2) and the C10 search log and screening; ends implemented,
awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C10: "Explicit offline and remote execution
boundaries can reduce unnecessary network disclosure." Pillar P5 in `docs/lab/paper/argument-map.md`.

Reason C10-R2, revised text in `lit/C10.json` (status narrowed): "Because data minimization limits what a recipient can
learn, free text sent to an LLM can carry inferable personal information, and an LLM-judged analysis of real ShareGPT
prompts found details not needed for the task in about a quarter of them."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C10-C11-C12-C14.json`):

- Counted links: 4, of which 1 direct.
  - Hoepman 2014, MINIMISE strategy (doi:10.1007/978-3-642-55415-5_38), indirect.
  - Staab et al. 2024, Beyond Memorization (arXiv 2310.07298), indirect.
  - Zhang et al. CHI 2024, "It's a Fair Game" (doi:10.1145/3613904.3642385), indirect.
  - Ngong et al., Findings of ACL 2025 (doi:10.18653/v1/2025.findings-acl.1343), direct (25.2% of judge-filtered
    ShareGPT prompts carry task-unnecessary sensitive detail; LLM-judged).
- The ledger baseline (3 verified, 0 direct) predates round 2; the acceptance target is already met by counted links.
- Contrary entries: Staab (anonymization leaves inferable content), Zhang (users judge private detail necessary for
  help), Ngong (minimization costs some utility; BERTScore 0.57 vs judge 0.82-0.86).
- The round-2 reviewer fixes (revised text citing Ngong; LLM-judged and judge-filtered caveats) are applied
  (argument note revision 3).

Scout candidates (`lit/candidates/scout-sys/C10-R2.json`, revision 3, unreviewed):

| Candidate | Scout verdict | Scout directness | Cached copy named by scout |
|---|---|---|---|
| Data collection in LLM app ecosystems, IMC 2025 (doi:10.1145/3730567.3732912) | supports | direct | arXiv 2408.13247 |
| Rescriber, CHI 2025 (doi:10.1145/3706598.3713701) | supports | direct | arXiv 2410.11876 |
| Personal information exposure in mental-health conversations, arXiv 2610.41045 (preprint) | supports | indirect | arXiv 2610.41045 |
| LLM-Redactor, arXiv 2604.12064 (preprint) | contrary | direct | arXiv 2604.12064 |

`scout-contra/C10.json` holds no candidate for C10-R2.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: Is arXiv 2610.41045 (synthetic mental-health conversations) direct or indirect? → A: Decided on the full text by
  the C10 rule: direct only if it measures what an LLM system receives or infers from conversations with an LLM;
  synthetic conversations alone do not make it indirect, but the label and its reason are logged. Default if the text
  is ambiguous: keep the scout's "indirect".
- Q: Does the reason's `revised_text` change when the IMC study adds a non-LLM-judged measurement? → A: No. Only the
  `argument_note` is rewritten; `revised_text` changes only if a verified finding contradicts it, and any change is
  logged in `wording_log` with the prior text.
- Q: Is Rescriber (N=12 within-subjects) strong enough to merge? → A: Yes, as a link whose limitation (small sample,
  user-led minimization) stays in `limitations`; the note may cite it for "unnecessary details are common and can be
  removed before sending", never for a prevalence figure.
- Q: Which counterevidence must the note concede? → A: Residual inferable leakage after content minimization
  (LLM-Redactor's 43.6% combined leak on implicit-identity prompts, with Staab et al.). The answer allowed in the note
  is the design response (omit whole content classes rather than redact free text), stated as rationale, not as a
  measured MidiGenesis result.
- Q: LLM-Redactor is a C10-R1 support candidate and a C10-R2 contrary candidate; are its fields kept consistent? →
  A: Yes: identical identity, cache and sha256 fields in both reasons; the R2 entry carries its own locator, finding
  and bearing from the scout's R2 record.

### Checklist review 2026-12-03

- Q: Which state do FR-009's 4-sentence limit, FR-013/FR-014 and SC-004 judge? → A: The argument note and entries as
  this feature wrote them (`argument_note_revision` 4, recorded in this feature's quickstart Results and the C10
  hand-off). Later edits by the lead's re-reviews (`lit/review-round3-C10.json`, `review-round4-C10.json`,
  `review-round5-C10.json`), the RP-147 red team (`lit/redteam-C10.json`, entries with `merged_from:
  "redteam-RP-147"`) and the RP-127 argument node are governed by those files and the RP-127 word budget, and each such
  change is logged in `wording_log` with the prior text; they do not reopen this feature.
- Q: What does "counted or newly merged" mean, and how are counts reported? → A: Counted = accepted by the lead's
  re-review and listed in `claim-evidence-matrix.csv`; newly merged = merged by this feature after passing FR-001 to
  FR-003 (resolved identity, full text cached and hashed, locator read). Abstract-only or unverified works are never
  merged and never cited. Counts are always reported as counted and newly merged separately (FR-012).
- Q: Can every success criterion be checked from recorded files? → A: SC-001 to SC-004 from `lit/C10.json`,
  `lit/screening-C10.csv`, `lit/search-log-C10.jsonl` (rows and lines tagged with this feature's RP ID) and the
  recomputed sha256 of `docs/pdf/<cache_file>`; SC-005 from `git status` / the lead's commit diff. `docs/pdf` is the
  cache of record; `out/paper-cache` is only the umbrella's legacy fallback named in FR-002.
- Q: Privacy and access rules? → A: The OpenAlex key is read from the key file at call time and sent only as a bearer
  header, never printed, logged or written; no personal data is sent; lawful open access only, no paywall bypass;
  arXiv fetches at least 3 s apart with a 60 s wait on HTTP 429; no keyless OpenAlex fallback after a 429.
- Q: How may the note cite the small-sample and synthetic links? → A: Rescriber (N=12) only for feasibility of
  on-device minimization, never for a prevalence figure; arXiv 2610.41045 (synthetic, topic-selected, preprint) only
  as illustrative of inference from free text, labelled "synthetic" and "preprint", never as the sole support of a
  claim. Both limits stay in each entry's `limitations`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The "payloads exceed task needs" half rests on more than one LLM-judged figure (Priority: P1)

The lead needs C10-R2's empirical half (LLM payloads carry more than the task needs) to rest on more than Ngong's
single LLM-judged prevalence figure. A reviewer asking "how do you know payloads exceed task needs?" then sees a
second measurement method (app-ecosystem measurement, user study) beside the LLM-judged one.

**Why this priority**: the round-2 reviewer flagged the empirical half as the weak part of the reason; minimization
is the design rationale behind the minimized MidiGenesis plan payload.

**Independent Test**: reason C10-R2 in `lit/C10.json`; every new link has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3`, `merged_from`.

**Acceptance Scenarios**:

1. **Given** the three supporting candidates, **When** each passes identity, cache and locator checks, **Then** it is
   merged into `links` with all scout fields kept and the three added fields.
2. **Given** a candidate fails a check, **When** screening runs, **Then** it is dropped and the reason logged.
3. **Given** a work already present in C10-R2, **When** merging, **Then** it is skipped and logged.

### User Story 2 - Minimization's limits are conceded with measured numbers (Priority: P1)

The lead needs the strongest counterevidence (scrubbing free text leaves inferable identity; LLM-Redactor's 43.6%
combined leak in the best cloud-bound setting) recorded and conceded: minimization works best by excluding whole
content classes, not by redacting free text.

**Why this priority**: the owner's outline rules require counterarguments answered or conceded.

**Independent Test**: LLM-Redactor sits in C10-R2 `contrary` with a bearing; the argument note concedes it.

**Acceptance Scenarios**:

1. **Given** the verified contrary candidate, **When** merged, **Then** it sits in `contrary` with locator, finding,
   bearing, `revision: 3`, `merged_from` and `music_domain`.
2. **Given** the merged set, **When** the note is rewritten, **Then** it is 4 sentences or fewer, cites only counted or
   newly merged works, keeps the LLM-judged caveat on Ngong, and concedes the strongest counterevidence.

### Edge Cases

- The IMC and Rescriber candidates were read as arXiv versions: one work, one key (the published DOI); confirm that the
  arXiv text matches the published version's locator and record both IDs.
- The IMC paper (Wu, Jaff, Yang, Zhang, Iqbal) and IsolateGPT under C10-R3 share authors: distinct studies; no issue.
- arXiv 2610.41045 is a synthetic-conversation preprint; its directness is decided by the round-2 rule (a study of LLM
  conversations counts as a study of LLM applications only if it measures an LLM system or its users' payloads).
- arXiv 2610.41045 is also a candidate under C10-R4; within C10-R2 it counts once.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful open-access copy into `docs/pdf`, or drop and log.
- Another agent edits `lit/C10.json` concurrently: implementation waits for "proceed" and edits only C10-R2.
- SC-002 is not met after verification (no qualifying candidate passes): the shortfall is reported as unmet in the
  quickstart Results and the C10 hand-off, never padded with unverified or off-clause links.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref (or the arXiv
  record for preprints): title, authors, year and venue as resolved.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; findings are paraphrases of at
  most 2 sentences, quotes under 15 words, numbers matching the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-sys"` and
  `"music_domain": true|false`.
- **FR-005**: Scout "contrary" candidates MUST go to `contrary` with a `bearing`; "supports" candidates to `links`.
  A candidate whose verified finding limits rather than supports the reason is placed in `contrary` with a `bearing`,
  and the move is logged.
- **FR-006**: Works already present in C10-R2 MUST be skipped and logged.
- **FR-007**: Failed candidates MUST be dropped with the reason in `screening-C10.csv` and `search-log-C10.jsonl`
  (tagged RP-075).
- **FR-008**: Directness MUST follow the round-2 rule (direct = study of LLM applications or agents); round-2 labels of
  counted links are not changed.
- **FR-009**: The C10-R2 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, keep
  the LLM-judged caveat on Ngong, and concede the strongest counterevidence; `argument_note_revision` is incremented.
- **FR-010**: No `no_direct_search` entry is added, because Ngong is a counted direct link.
- **FR-011**: Writes MUST be limited to the C10-R2 object of `lit/C10.json`, `lit/search-log-C10.jsonl` and
  `lit/screening-C10.csv`; no git writes, no `.specify/feature.json`, no master artifacts.
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review".
- **FR-013**: `revised_text` MUST stay unchanged unless a verified finding contradicts it; any change MUST be logged in
  `wording_log`.
- **FR-014**: A work merged under two reasons MUST carry identical identity, cache and sha256 fields in both.

### Key Entities

- **Reason C10-R2**: text, revised text, status, links, contrary, note, argument note and its revision.
- **Link / contrary entry**: identity fields, access, locator, finding, entailment, context, limitations,
  directness, counterevidence, cache file and sha256, revision, merged_from, music_domain (contrary adds bearing).
- **Scout candidate**: a proposed entry with `verdict_proposed`.
- **Screening row / search-log line**: the decision trail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 4 scout candidates for C10-R2 have a screening decision with a reason.
- **SC-002**: The empirical half of C10-R2 rests on at least 2 distinct methods with direct LLM-application evidence
  (baseline: 1 direct, LLM-judged), unless candidates fail verification.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from.
- **SC-004**: The argument note has at most 4 sentences, names the residual-leakage finding after minimization, and
  presents the "omit whole content classes" response as rationale only.
- **SC-005**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits; no git writes here. Re-review and integration are the lead's.
- 3 links is a target, not a cap.
- All candidates are non-music (`music_domain: false`) unless the full text shows otherwise.
- Phase B starts only after the lead's "proceed".
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply.
