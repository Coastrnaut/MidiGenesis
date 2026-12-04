# Feature Specification: Evidence C10-R4 (sensitive transcripts and opt-in retention)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-077, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-077 Evidence C10-R4. Merge the scout-sys candidates for C10-R4 (Unveiling Privacy Risks
in LLM Agent Memory, ACL 2025; Privacy Control in Conversational LLM Platforms, CHI 2026 walkthrough; arXiv 2610.41045
mental-health exposure) after own verification; revision 3, merged_from, music_domain; update the argument note; writes
only C10-R4 in lit/C10.json plus the C10 search log and screening; ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C10: "Explicit offline and remote execution
boundaries can reduce unnecessary network disclosure." Pillar P5 in `docs/lab/paper/argument-map.md`.

Reason C10-R4, revised text in `lit/C10.json` (status narrowed): "Because LLM conversation transcripts often contain
personal and sensitive material, so any retained transcript store holds such text; making retention opt-in avoids
creating that store by default."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C10-C11-C12-C14.json`):

- Counted links: 3, of which 1 direct.
  - Mireshghallah et al. 2024, Trust No Bot (arXiv 2407.11438, read as preprint), PII detection on WildChat, indirect.
  - Zhang et al. CHI 2024 (doi:10.1145/3613904.3642385), ShareGPT content analysis, indirect.
  - Tran et al. AIES 2025 (doi:10.1609/aies.v8i3.36735), survey of 300 US ChatGPT users, direct.
- The ledger baseline (2 verified, 0 direct) predates round 2; the acceptance target (>=3, >=1 direct) is met by counted
  links.
- Contrary: Zhang (users knowingly accept disclosure for utility; retention controls do not limit what is sent).
- Gap stated in `lit/C10.json`: no work evaluates opt-in encrypted local transcript stores. The reason's second half
  ("a retained store holds such text"; "opt-in avoids creating it") is argued, not measured.

Scout candidates (`lit/candidates/scout-sys/C10-R4.json`, revision 3, unreviewed):

| Candidate | Scout verdict | Scout directness | Cached copy named by scout |
|---|---|---|---|
| Unveiling Privacy Risks in LLM Agent Memory, ACL 2025 (doi:10.18653/v1/2025.acl-long.1227) | supports | direct | arXiv 2502.13172 |
| Privacy Control in Conversational LLM Platforms, CHI 2026 (doi:10.1145/3772318.3791054) | supports | direct | arXiv 2602.10684 |
| Personal information exposure in mental-health conversations, arXiv 2610.41045 (preprint) | supports | indirect | arXiv 2610.41045 |

`scout-contra/C10.json` holds no candidate for C10-R4.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: Does the reason's `revised_text` change to mention that a retained store can be extracted? → A: No. The text
  already says "any retained transcript store holds such text"; the agent-memory study supports that clause through
  the argument note. `revised_text` changes only if a verified finding contradicts it, logged in `wording_log`.
- Q: Is the agent-memory extraction study (ACL 2025) a link or a contrary entry? → A: A link: it shows a retained
  store of past LLM interactions yields private user queries to an attacker with query access. Its transfer limit
  (memory used as in-context demonstrations, not a passive archive) goes into `limitations` and the note.
- Q: Does the CHI 2026 walkthrough pass the "because" test for this reason? → A: Yes, for the contrast clause only: it
  shows that major platforms retain and reuse histories by default, which is the default the reason argues against. The
  note may not cite it for "transcripts are sensitive".
- Q: How is arXiv 2610.41045 (synthetic conversations, preprint) used? → A: Merged as an indirect link with its
  synthetic and health-domain limits; the note mentions it only if sentences allow, and never as the sole support of
  "often sensitive" (three counted methods already carry that).
- Q: Which counterevidence must the note concede? → A: Two points kept from revision 3: no work evaluates opt-in
  encrypted local transcript stores, and retention controls do nothing about what users choose to send (Zhang et al.
  Sec 5.3.1); plus the new transfer limit of the agent-memory attack.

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

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The "retained store is itself an exposure" half has measured support (Priority: P1)

The lead needs C10-R4's second half supported by evidence that a retained store of LLM interactions can be extracted
(agent memory extraction, ACL 2025) and that platforms retain transcripts by default (CHI 2026 walkthrough), so a
reviewer asking "why does opt-in retention matter?" sees more than an argument from content.

**Why this priority**: the counted links show what transcripts contain; none shows what happens to a retained store.

**Independent Test**: reason C10-R4 in `lit/C10.json`; every new link has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3`, `merged_from`.

**Acceptance Scenarios**:

1. **Given** the three supporting candidates, **When** each passes identity, cache and locator checks, **Then** it is
   merged into `links` with all scout fields kept and the three added fields.
2. **Given** a candidate fails a check, **When** screening runs, **Then** it is dropped and the reason logged.
3. **Given** a work already present in C10-R4, **When** merging, **Then** it is skipped and logged.

### User Story 2 - The limits of retention controls stay conceded (Priority: P1)

The lead needs the argument note to keep conceding that no work evaluates opt-in encrypted local transcript stores,
that agent memory used as demonstrations is not a passive archive, and that retention controls do nothing about what
users choose to send.

**Why this priority**: the owner's outline rules require counterarguments answered or conceded.

**Independent Test**: the note (4 sentences or fewer) names at least one contrary finding or transfer limit.

**Acceptance Scenarios**:

1. **Given** the merged set, **When** the note is rewritten, **Then** it cites only counted or newly merged works,
   keeps the Presidio caveat on Mireshghallah and the self-report caveat on Tran, and concedes the transfer limits.

### Edge Cases

- The agent-memory attack needs query access to an agent that uses its memory as demonstrations; a passive local
  transcript archive differs. The transfer limit goes into `limitations` and the note.
- The CHI 2026 walkthrough is a platform interface and policy analysis, not a measurement of transcript content; it
  supports "retained by default elsewhere", not "transcripts are sensitive".
- arXiv 2610.41045 (synthetic conversations, preprint) is also a candidate under C10-R2; within C10-R4 it counts once.
- ACL 2025 and CHI 2026 were read as arXiv versions: one work, one key (the published DOI), both IDs recorded.
- A cached PDF is missing or its sha256 differs: re-fetch lawfully into `docs/pdf`, or drop and log.
- Another agent edits `lit/C10.json` concurrently: implementation waits for "proceed" and edits only C10-R4.
- SC-002 is not met after verification (no qualifying candidate passes): the shortfall is reported as unmet in the
  quickstart Results and the C10 hand-off, never padded with unverified or off-clause links.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref (or the arXiv
  record): title, authors, year and venue as resolved.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; findings are paraphrases of at
  most 2 sentences, quotes under 15 words, numbers matching the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-sys"` and
  `"music_domain": true|false`.
- **FR-005**: Scout "supports" candidates go to `links`; a candidate whose verified finding limits rather than supports
  the reason is placed in `contrary` with a `bearing`, and the move is logged.
- **FR-006**: Works already present in C10-R4 MUST be skipped and logged.
- **FR-007**: Failed candidates MUST be dropped with the reason in `screening-C10.csv` and `search-log-C10.jsonl`
  (tagged RP-077).
- **FR-008**: Directness MUST follow the round-2 rule (direct = study of LLM applications or agents); round-2 labels of
  counted links are not changed.
- **FR-009**: The C10-R4 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, and
  concede the strongest counterevidence and transfer limits; `argument_note_revision` is incremented.
- **FR-010**: No `no_direct_search` entry is added, because Tran et al. is a counted direct link.
- **FR-011**: Writes MUST be limited to the C10-R4 object of `lit/C10.json`, `lit/search-log-C10.jsonl` and
  `lit/screening-C10.csv`; no git writes, no `.specify/feature.json`, no master artifacts.
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review".
- **FR-013**: Each merged link's `entailment` MUST name which clause of the reason it supports (content of transcripts;
  a retained store is exposed; retention is default elsewhere); the note cites each link only for its clause.
  Each link maps to exactly one clause: "content" = the link measures what transcripts contain; "store exposed" = it
  shows a retained interaction store can be read or extracted; "default retention" = it shows platforms retain
  histories unless users act. A link bearing on two clauses is tagged with the clause its measured result supports.
- **FR-015**: arXiv 2610.41045, merged under both C10-R2 (RP-075) and C10-R4, MUST carry identical identity,
  `cache_file` and `cache_sha256` fields in both reasons; locator, finding and limitations may differ per reason.
- **FR-014**: `revised_text` MUST stay unchanged unless a verified finding contradicts it; any change MUST be logged in
  `wording_log`.

### Key Entities

- **Reason C10-R4**: text, revised text, status, links, contrary, removed links, note, argument note and its revision.
- **Link / contrary entry**: identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from, music_domain (contrary adds bearing).
- **Scout candidate**: a proposed entry with `verdict_proposed`.
- **Screening row / search-log line**: the decision trail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 3 scout candidates for C10-R4 have a screening decision with a reason.
- **SC-002**: At least 1 counted or newly merged link bears on what happens to a retained LLM-interaction store
  (baseline 0), unless candidates fail verification.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from.
- **SC-004**: The argument note has at most 4 sentences and states the concessions named in Clarifications (no
  evaluated opt-in local store; retention does not limit what is sent; agent-memory transfer limit).
- **SC-005**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits; no git writes here. Re-review and integration are the lead's.
- 3 links is a target, not a cap.
- All candidates are non-music (`music_domain: false`) unless the full text shows otherwise.
- Phase B starts only after the lead's "proceed".
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply.
