# Feature Specification: Evidence C07-R2 (atomic commit avoids partial changes)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-063)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-063 Evidence C07-R2. Reason C07-R2 'Because atomic commit, when correctly implemented on
the actual storage stack, avoids partial changes' of claim C07. Priority P1; ledger baseline 3 verified, 0 direct;
current lit/C07.json: 4 counted (Gray 1981, Haerder-Reuter 1983, Pillai 2014, SeraEdit 2026 direct) + IteraSong
partial. No scout candidate targets C07-R2. Keep >=3 verified full-text links, >=1 direct; argument note; run and log
a bounded search for a direct music-domain crash/partial-commit study (no-direct-crash closure); writes only
lit/C07.json, lit/search-log-C07.jsonl, lit/screening-C07.csv."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused unchanged). Baseline in `docs/lab/paper/evidence/literature/C07.json`
(after 560379dd): C07-R2 status `narrowed` (the proviso "when correctly implemented on the actual storage stack" was
added because Pillai et al. show atomic-update protocols failing on real file systems). Counted links in
`claim-evidence-matrix.csv`: Gray 1981 (indirect, definitional), Haerder and Reuter 1983 (ACM CSUR, indirect,
definitional), Pillai et al. 2014 (OSDI, indirect, 60 crash vulnerabilities), SeraEdit (Gao, SoftwareX 2026, author R1
manuscript, direct: apply to a clone, commit after checks, all 183 rejections kept the original fingerprint).
IteraSong (Lu et al., arXiv 2611.29225, AAAI 2027 demo) is `partial` and not counted (its 200/200 "state consistency"
is undefined and no mid-mutation failure was injected). Contrary entries: Haerder and Reuter, Gray 1981, Pillai et al.
(implementations get atomicity wrong). Search log `lit/search-log-C07.jsonl` has 26 queries and none targets
crash-time atomicity in music or DAW software, although the claim and gaps state that no such study was found. No scout
candidate exists for C07-R2.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Does IteraSong count for C07-R2? → A: No. It stays `partial` (undefined "state consistency", no injected
  mid-mutation failure); it is counted under C07-R4 only. Expected R2 direct count: 1 (SeraEdit).
- Q: What exactly does the bounded crash search look for? → A: A peer-reviewed or clearly marked preprint study that
  tests whether a music, DAW or score-editing system leaves no partial edit after a crash or mid-commit failure;
  general application crash-consistency studies are screened but count only as indirect and only if they add to
  Pillai et al.
- Q: How large is the search and when is it closed? → A: At least 6 queries over at least 2 sources (OpenAlex plus
  Crossref or WebSearch), within the per-worker budget; closed with a `no_direct_search` record (question, sources,
  query count, date, outcome) on C07-R2 if no direct crash study is found.
- Q: Should the Gray/Haerder-Reuter/Pillai trio's shared support with C09 be recorded here? → A: Yes, as one clause in
  the reason's note, not as a new field; it is not independent corroboration across C07 and C09.
- Q: Where are PDFs cached? → A: In the gitignored `docs/pdf/` (lead's brief supersedes the ledger's
  `out/paper-cache`), sha256 recomputed.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q (checklist review 2026-12-03): How is a search hit classified? → A: Direct = a study that tests whether a music,
  DAW or score-editing system (or LLM music generation) leaves no partial edit after a crash or mid-commit failure;
  indirect = a general application or file-system crash-consistency study that adds something Pillai et al. do not;
  out of scope = documentation, forum or marketing text, or general work redundant with Pillai et al. (screened out).
  "Music-domain" is a property of the system tested, not of the venue.
- Q (checklist review 2026-12-03): How is SC-003 counted? → A: Lines of `lit/search-log-C07.jsonl` whose `notes`
  start with "C07-R2" and whose `source` is a search source (openalex, crossref, websearch); identity lookups and
  `file` checks do not count. The distinct sources are counted from the `source` field.
- Q (checklist review 2026-12-03): What did later rounds change for C07-R2? → A: The RP-144 reconcile conceded R2 to
  a design property, moved Pillai et al. to `contrary`, merged red-team storage studies (Rebello et al., Ramos et al.)
  and absorbed the former R4 with Bernstein et al. and Kung and Robinson as links; review rounds 4-5 confirmed the
  counts (5 counted, 1 direct: SeraEdit). The C09 non-independence clause and the `no_direct_search` record written by
  this feature stay in the reason.
- Q (checklist review 2026-12-03): How is the 4-sentence limit counted, and what governs later rounds? → A: A
  sentence is a text unit ending in '.', '?' or '!' followed by a space or the end of the field; abbreviations (et al.,
  Sec., e.g.) and decimal points do not end sentences. The limit binds the note as this feature first wrote it (end
  state "implemented, awaiting re-review"; umbrella `specs/rp-001-evidence-round2` owner-delegated decision). Later
  independent re-reviews (`lit/review-round3-C07.json`, `lit/review-round4-C07.json`, `lit/review-round5-C07.json`)
  and the red-team reconciliation (RP-144, `lit/redteam-C07.json`, the reason's `redteam_response`) rewrote the note
  with the concessions they required; those edits are governed by the review files, not by this feature's success
  criteria.
- Q (checklist review 2026-12-03): Where is "counted" read, and how is "unreviewed" observable? → A: Counted status
  and direct counts are read from `claim-evidence-matrix.csv` (built by the lead's `tools/integrate.py` from the
  review files); reviewer verdicts in `lit/review-*.json` win over the JSON labels (a link labelled `direct` with
  verdict `partial` is not counted). A merged item is unreviewed while it carries `revision: 3` and `merged_from` and no
  later review file lists its work key; the feature itself ends "implemented, awaiting re-review".
- Q (checklist review 2026-12-03): Which access and privacy rules apply? → A: Lawful open access only (no paywall
  bypass); the OpenAlex key is read from file at call time and sent only as a bearer header, never printed, logged,
  written or put in a URL; if OpenAlex returns HTTP 429, no keyless or anonymous OpenAlex call is made: Crossref,
  DataCite, the arXiv API or Europe PMC are used instead and the 429 is logged in the search log (as happened during the
  RP-065 reconcile: "OpenAlex budget exhausted"); quotes under 15 words; no git writes and no `.specify/feature.json`
  edits (the lead commits).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The atomicity reason survives a hostile "why?" (Priority: P1)

The integration lead needs C07-R2 to rest on at least 3 verified full-text links, at least one honestly direct, so
that a reviewer asking "why should I believe a rejected edit leaves no partial change?" is answered by checkable
studies, with the music evidence stated at its real strength (in memory, no crash or storage test).

**Why this priority**: C07 is the P4 safety pillar; partial changes would break "preserve accepted state" directly.

**Independent Test**: Read C07-R2 in `lit/C07.json` and the matrix: at least 3 counted full-text links; at least 1
direct; IteraSong stays partial for R2.

**Acceptance Scenarios**:

1. **Given** the 4 counted links, **When** the task is done, **Then** each still has identity, cached PDF sha256 and a
   read locator, and the direct count is 1 (SeraEdit) unless a newly verified direct link is added.
2. **Given** IteraSong's undefined consistency metric, **When** checked, **Then** it is not counted for R2 and the note
   does not cite it as evidence of no partial change.

### User Story 2 - The crash-time gap is backed by a logged search (Priority: P1)

The lead needs the statement "no music-domain study of crash-time atomicity was found" to rest on a logged search of
at least 6 queries across 2 or more sources, so that the storage-stack proviso honestly rests on Pillai et al. and is
not an unsearched assumption.

**Why this priority**: The owner's rules require evidence to be verified and representative; an unlogged absence claim
fails that test.

**Independent Test**: `lit/search-log-C07.jsonl` contains at least 6 new queries tagged for C07-R2 over 2 or more
sources; any hit is screened in `lit/screening-C07.csv`; C07-R2 carries a `no_direct_search` record for the crash
sub-question if no direct crash study is found.

**Acceptance Scenarios**:

1. **Given** the search finds a verifiable open-access direct study, **When** verified, **Then** it is added as a link
   (revision 3, unreviewed) with all link fields.
2. **Given** the search finds none, **When** closed, **Then** the query trail is recorded and the note keeps the
   crash caveat on Pillai et al.

### User Story 3 - The argument note follows only from counted links (Priority: P2)

The lead needs a note of at most 4 sentences showing how the counted links jointly entail the reason and conceding the
strongest counterevidence (in-memory only; implementations often get atomicity wrong).

**Independent Test**: The note names only counted or newly merged works and is 4 sentences or fewer.

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests and
   contains a concession.

### Edge Cases

- A hit is a DAW or score-editor crash-recovery feature described only in documentation or marketing: excluded (not
  literature) and logged.
- A hit is a general application-level crash-consistency study (not music): it may be considered as indirect support
  only if it adds something Pillai et al. do not; otherwise screened out as redundant.
- A hit is abstract-only or paywalled: recorded as `abstract_only` or excluded; it does not count.
- The lead's concurrent edits change C07-R2 before Phase B: re-read and re-derive the baseline first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C07-R2 MUST end with at least 3 verified full-text counted links.
- **FR-002**: Directness MUST follow the umbrella definition; at least 1 link MUST be direct.
- **FR-003**: A bounded search for a direct music-domain crash-time or partial-commit study MUST log at least 6
  queries across 2 or more sources; with no direct hit, a `no_direct_search` record with the query trail MUST be
  added to C07-R2.
- **FR-004**: Any new link MUST have identity checked against OpenAlex or Crossref, a cached open-access PDF in
  `docs/pdf/` with recomputed sha256, a locator read by the worker, `"revision": 3`, and stay unreviewed.
- **FR-005**: Works already present under the reason MUST NOT be duplicated.
- **FR-006**: Every screening decision MUST be logged in `lit/screening-C07.csv`.
- **FR-007**: The `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works and concede the
  strongest counterevidence.
- **FR-008**: Writes MUST be limited to `lit/C07.json`, `lit/search-log-C07.jsonl`, `lit/screening-C07.csv` (plus PDFs
  in gitignored `docs/pdf/`); no git writes.
- **FR-009**: Quotes MUST be under 15 words; only open-access sources.
- **FR-010**: The feature ends "implemented, awaiting re-review".
- **FR-011**: The reason's note MUST state that Gray, Haerder and Reuter, and Pillai et al. also support C09, so they
  are not independent corroboration across the two claims.

### Key Entities

- **Reason C07-R2**: text, revised text, status, links, contrary, note, argument note, `no_direct_search` (new).
- **no_direct_search record**: scope (crash-time sub-question only; R2 keeps its direct link), question searched, sources, queries (logged), date, outcome.
- **Link / screening row**: as in the umbrella spec.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C07-R2 has 3 or more counted full-text links (current 4; ledger baseline 3).
- **SC-002**: Direct count is at least 1 and equals the links meeting the strict definition (expected 1: SeraEdit).
- **SC-003**: At least 6 new logged queries across at least 2 sources address the crash-time music sub-question
  (tagged: the log line's `notes` start with "C07-R2").
- **SC-004**: The argument note is 4 sentences or fewer and states the in-memory limit of the music evidence.
- **SC-005**: 0 new links lack a verified sha256, an identity check or a read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply.
- The search budget stays within the worker brief (at most 60 OpenAlex searches per worker across the C07 features).
- Re-review and `tools/integrate.py` are the lead's.
- Phase B waits for the lead's "proceed".
