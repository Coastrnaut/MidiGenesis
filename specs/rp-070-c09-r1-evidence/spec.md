# Feature Specification: Evidence C09-R1, logged transactions return storage to a consistent state (RP-070)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-070, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-070 Evidence C09-R1. Reason (narrowed): Because logged transactions with crash
recovery return storage to the last transaction-consistent state after an interruption, provided the storage stack
honours the protocol's persistence assumptions. Baseline 3 verified, 0 direct. Merge and verify the scout candidates
for C09-R1 (scout-repro: Mohan et al., CrashMonkey, arxiv:1810.02904; scout-contra: Rebello et al., ATC 2020, fsync
failures, contrary), apply the round-2 reviewer note fix, update the argument note, add no_direct_search. Writes only
in lit/C09.json, lit/search-log-C09.jsonl, lit/screening-C09.csv. Umbrella definitions from
specs/rp-001-evidence-round2."

## Context and baseline

Claim C09 (revised): transactional, versioned workspace persistence can improve crash recoverability and the
reconstruction of prior states, provided the storage engine and file system honour its durability and ordering
assumptions; recoverability must be verified by fault injection, not assumed.

Reason C09-R1 (status narrowed) has 3 counted full-text links, 0 direct (matrix, 2026-12-03):

| Work | Directness | Locator |
|---|---|---|
| Haerder and Reuter 1983, doi:10.1145/289.291 | indirect | Sec 1.2-1.3, pp. 291-292 |
| Gray 1981, The Transaction Concept (TR) | indirect | 'Logging and locking', TR pp. 11-13, Figs 3-5 |
| Pillai et al. 2014, OSDI | indirect | Abstract; Sec 4.2.1; Sec 4.3; Table 3 |

Contrary items already recorded: Pillai et al. (two entries: SQLite rollback-journal durability, Sec 4.1; Git and
Mercurial vulnerabilities, Sec 4.2.2) and Zheng et al. 2014, "Torturing Databases for Fun and Profit" (OSDI).

Round-2 review verdict on the R1 argument note: minor revision. Zheng et al. also found durability violations for a
commercial database on Windows NTFS (SQLite was tested only on ext3/XFS), and the WAL atomicity error occurred without
a power fault. The current note (revised in 560379dd) already states both points (see Clarifications).

Open candidates for this reason:

- `lit/candidates/scout-repro/C09-R1.json`: Mohan et al. 2018, "Finding Crash-Consistency Bugs with Bounded Black-Box
  Crash Testing" (arxiv:1810.02904, OSDI 2018 preprint), indirect, proposed as a qualifier of unconditional recovery.
- `lit/candidates/scout-contra/C09.json`, item targeting C09-R1: Rebello et al. 2020, "Can Applications Recover from
  fsync Failures?" (USENIX ATC 2020), contrary.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Does Mohan et al. (CrashMonkey) go into C09-R1 `links` or `contrary`? → A: `contrary`, with a bearing. Its finding
  (file systems, even a verified one, broke crash-consistency guarantees) shows why the proviso is needed but does not
  show logged recovery returning storage to a consistent state, so it fails the "why" test as support. R1 stays at its
  3 counted links, which meets the target.
- Q: Which version of Mohan et al. is the identity of record? → A: One study: the OSDI 2018 paper is the published
  version and arxiv:1810.02904 the preprint; both IDs are recorded, the locator is read in the cached arXiv copy and
  the difference is noted in `limitations`. No re-fetch of the OSDI PDF unless the arXiv copy fails the hash check.
- Q: How is Rebello et al. (no DOI) identified? → A: Via OpenAlex title search and the USENIX ATC 2020 proceedings page
  (title, authors, venue); the cached `usenix-atc20-rebello.pdf` sha256 is compared with the scout value.
- Q: Is the round-2 reviewer fix (NTFS durability violation; WAL atomicity error without a power fault) already in the
  note? → A: Yes, the current note (after 560379dd) states both; implement keeps them and only rewrites to add the
  Rebello concession, within 4 sentences.
- Q: Which contrary work is the strongest? → A: Zheng et al. (SQLite, the workspace's engine family, lost committed
  transactions under power faults); Rebello et al. is named second (fsync-failure handling in SQLite and four other
  stores). Both are conceded through the reason's proviso and the claim's fault-injection requirement.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets and limits? → A: No. FR-001,
  SC-002, FR-006 and SC-003 describe RP-070 as implemented (3 counted links; argument note of at most 4 sentences as
  first written). Review rounds 3-5 (`lit/review-round3-C09.json`..`review-round5-C09.json`) and the RP-146 red-team
  merges (`merged_from: "redteam-RP-146"`) later moved Pillai et al. to `contrary` (R1 now 2 countable links, below the
  FR-001 target; the note and the C09 node say so) and extended the note; those later states are governed by their
  review files. Directness and counted status follow the latest review round, which supersedes the round-2 files and
  worker or scout fields.
- Q (checklist review 2026-12-03): How are sentences counted for SC-003? → A: A sentence ends at ".", "?" or "!"
  followed by whitespace and a capital letter, or at the end of the note; periods inside abbreviations ("et al.",
  "e.g.", "Sec.", "pp.") and numbers do not end a sentence, and semicolons or colons do not split one.
- Q (checklist review 2026-12-03): What if a no-direct query surfaces a music-domain crash-recovery study? → A: It is
  screened and verified under FR-002; if it meets the umbrella direct definition it is merged into `links` (or
  `contrary` if it limits the reason) and `no_direct_search` is not written. None surfaced: 8 RP-070 queries in
  `lit/search-log-C09.jsonl`, and the RP-146 red team screened 0 of 197 R1 works in the music domain.
- Q (checklist review 2026-12-03): What if the other agent changed C09-R1 before Phase B? → A: Implement re-reads the
  live `lit/C09.json` at the start of Phase B, re-derives the link and contrary lists, merges against that state
  (duplicates skipped per FR-004) and reports any difference to the lead.
- Q (checklist review 2026-12-03): How is OpenAlex used? → A: Only with the key file sent as a bearer header, never
  printed or logged. On HTTP 429 no keyless or anonymous OpenAlex call is made; identity and queries use Crossref,
  DataCite, the arXiv API or Europe PMC instead, and the 429 is logged in `lit/search-log-C09.jsonl`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The paper's integration lead needs the scout candidates for C09-R1 checked by a second reader and merged into the
reason's links or contrary list, so that the reason rests on verified, representative evidence and the strongest
contrary results are on record.

**Why this priority**: Candidates are unreviewed; the workspace store is SQLite-based, so storage-failure evidence bears
directly on whether the reason can be believed.

**Independent Test**: Open `lit/C09.json`: each scout candidate for C09-R1 is either in the reason's `links` or
`contrary` list with `revision: 3` and `merged_from: "scout-<name>"`, or absent with a logged drop reason in the
screening file.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator all check out, **When** merged, **Then** it keeps
   all scout fields and gains `revision: 3` and `merged_from`.
2. **Given** a candidate whose identity, PDF or locator fails the check, **When** screened, **Then** it is not merged
   and the screening file records why.
3. **Given** a candidate already present under C09-R1 (same work key, or preprint and published version of one
   study), **When** merging, **Then** it is skipped.

### User Story 2 - Argument note follows only from counted or newly merged links (Priority: P1)

The lead needs the C09-R1 `argument_note` to explain how the counted links jointly entail the reason and to concede
the strongest counterevidence (Zheng et al., and Rebello et al. if merged), with the round-2 reviewer corrections
applied.

**Why this priority**: The owner's assertion-outline rules require argumentation that answers counterarguments.

**Independent Test**: The note has at most 4 sentences, cites only works in the reason's links for support, names the
strongest contrary work with a concession, and states the NTFS and WAL points correctly.

**Acceptance Scenarios**:

1. **Given** the merged items, **When** the note is rewritten, **Then** every supporting statement traces to a link in
   the reason and the strongest counterevidence is named and conceded through the reason's proviso.

### User Story 3 - Directness recorded honestly (Priority: P2)

The lead needs to know that C09-R1 has no music-domain crash-recovery study, backed by a logged search trail.

**Independent Test**: Either a link meets the umbrella direct definition, or the reason carries `no_direct_search`
(one-line string) with at least 6 logged queries across at least 2 sources, tagged RP-070 in the search log.

### Edge Cases

- A candidate's arXiv ID or venue page resolves to a different title or author list: dropped and logged.
- The cached PDF is missing in `docs/pdf/` or its sha256 differs: check `out/paper-cache` (legacy), re-fetch lawfully
  once; if it still fails, drop and log.
- The locator does not contain the paraphrased finding: correct it from own reading (logged) or drop.
- The preprint (Mohan et al.) has a published OSDI version: one study, both IDs recorded; the locator is read in the
  cached arXiv copy (per Clarifications), and the OSDI PDF is fetched only if the arXiv copy fails the hash check.
- A candidate supports a different C09 reason better: not moved; noted for the lead.
- Another agent is editing `lit/C09.json`: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C09-R1 MUST end with at least 3 verified full-text links (target 3, not a cap); judged at RP-070
  implementation, later relabels follow the review files (Clarifications).
- **FR-002**: Each candidate MUST be verified before merging: identity against OpenAlex or Crossref (or arXiv ID or
  USENIX proceedings page), cached PDF in `docs/pdf/` with matching sha256, and the locator read by the implementer.
- **FR-003**: Each merged item MUST keep all scout fields and add `"revision": 3` and `"merged_from": "scout-<name>"`.
- **FR-004**: Candidates already present under C09-R1 MUST be skipped; preprint and published versions count once.
- **FR-005**: Each candidate decision MUST be logged in `lit/screening-C09.csv`; each query in
  `lit/search-log-C09.jsonl`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links,
  concede the strongest counterevidence and state the round-2 corrections (NTFS durability violation of a commercial
  database; WAL atomicity error without a power fault).
- **FR-007**: If no link meets the direct definition, the reason MUST carry `no_direct_search` as a one-line string,
  with at least 6 logged queries across 2 or more sources tagged RP-070.
- **FR-008**: Writes MUST be limited to `lit/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-009**: Quotes MUST stay under 15 words; only open-access full text; no paywall bypass.
- **FR-010**: Merged items MUST remain unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-011**: Mohan et al. and Rebello et al., if verified, MUST be merged into C09-R1 `contrary` (each with a
  `bearing`), not into `links`; the note names Zheng et al. as the strongest contrary and Rebello et al. second.

### Key Entities

- **Reason C09-R1**: id, text, revised text, status, links, contrary, argument_note, optional no_direct_search.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, cache sha256, cache file.
- **Screening record**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log record**: date, source, query, filters, returned, examined, notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 scout candidates for C09-R1 are decided (merged or dropped with a logged reason).
- **SC-002**: C09-R1 has at least 3 verified full-text links after implementation (baseline 3; the two candidates
  add to `contrary`, not to the link count).
- **SC-003**: The argument note has at most 4 sentences and names at least 1 contrary work.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: Either at least 1 direct link or at least 6 logged no-direct queries across at least 2 sources.

## Assumptions

- The umbrella definitions in `specs/rp-001-evidence-round2` apply unchanged.
- Directness labels in the round-2 review files are authoritative over worker or scout fields (later review rounds
  supersede them; see Clarifications).
- PDF cache is `docs/pdf/`; `out/paper-cache` is a legacy fallback.
- Implementation (Phase B) starts only after the lead's "proceed"; another agent is editing `lit/C09.json` now.
- The lead commits, reruns integration and organises the independent re-review.
