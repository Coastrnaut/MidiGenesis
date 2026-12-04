# Feature Specification: Evidence C10-R1 (local processing keeps data from a remote operator)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-074, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-074 Evidence C10-R1. Merge the scout-sys candidates for C10-R1 (LLM-Redactor arXiv
2604.12064; PoPETs 2026-0015 GPT-app data flows; POMACS doi:10.1145/3788097 LLM deployment in the wild; arXiv
2606.10173 'Local Is Not a Sufficient Privacy Boundary') and the scout-contra candidate (Ollama in the Wild, arXiv
2609.07115) after own verification (OpenAlex/Crossref identity, cached PDF in docs/pdf with sha256, locator read). Set
revision 3, merged_from, music_domain. Update the argument note (4 sentences or fewer, counted or newly merged links
only, concede the strongest counterevidence). Writes only lit/C10.json (C10-R1), lit/search-log-C10.jsonl,
lit/screening-C10.csv. Ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C10: "Explicit offline and remote execution
boundaries can reduce unnecessary network disclosure." Pillar P5 (bounded operation and honest evaluation) in
`docs/lab/paper/argument-map.md`.

Reason C10-R1, revised text in `lit/C10.json` (status narrowed): "Because work that is processed locally sends no data
to a remote operator, while network-centric designs give the operator access to and control over the client's data."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C10-C11-C12-C14.json`):

- Counted links: 4, of which 1 direct.
  - Kleppmann et al. 2019, local-first software (doi:10.1145/3359591.3359737), indirect.
  - Spiekermann and Cranor 2009, Engineering Privacy (doi:10.1109/TSE.2008.88), indirect.
  - Hoepman 2014, Privacy Design Strategies, SEPARATE (doi:10.1007/978-3-642-55415-5_38), indirect.
  - PAPILLON, NAACL 2025 (doi:10.18653/v1/2025.naacl-long.173), direct (hybrid local rewrite before a remote call).
- The ledger baseline (3 verified, 0 direct) predates round 2; the acceptance target (>=3 links, >=1 direct) is
  already met by counted links. This feature adds verified breadth and the strongest contrary evidence.
- Contrary entries: Kleppmann (sync reintroduces server copies) and PAPILLON (local models weaker; redaction lowered
  quality 88.2 to 77.2).
- Argument note revision 3 already applied the round-2 reviewer fix (PAPILLON's 100% leak is definitional).

Scout candidates (revision 3, unreviewed):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| LLM-Redactor, arXiv 2604.12064 (preprint, 2026) | `scout-sys/C10-R1.json` | supports | direct |
| GPT-app personal data flows, PoPETs 2026 (doi:10.56553/popets-2026-0015) | `scout-sys/C10-R1.json` | supports | direct |
| LLM deployment in the wild, POMACS 2026 (doi:10.1145/3788097; arXiv 2505.02502) | `scout-sys/C10-R1.json` | contrary | direct |
| Local Is Not a Sufficient Privacy Boundary, arXiv 2606.10173 (preprint) | `scout-sys/C10-R1.json` | contrary | indirect |
| Ollama in the Wild, IMC 2026 (arXiv 2609.07115) | `scout-contra/C10.json` (target C10-R1) | contrary | indirect |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: Where do the POMACS deployment scan and the "Local Is Not a Sufficient Privacy Boundary" audit go, given they
  sit in the scout's C10-R1 support file? → A: In `contrary`, following their `verdict_proposed: contrary`; each gets a
  `bearing`. Their directness label is kept as a field (POMACS direct, arXiv 2606.10173 indirect) but contrary entries
  never raise the direct-link count.
- Q: Which counterevidence is the strongest one the argument note must concede? → A: That "local" is not automatically
  non-disclosing: self-hosted inference servers are often reachable without authentication (POMACS; Ollama in the
  Wild). The note answers it with the qualifier that the reason holds for loopback-bound, access-controlled local
  serving, and still concedes the quality cost (PAPILLON). On-device aggregation and retention (arXiv 2606.10173) is
  recorded but not named in the note unless sentences allow.
- Q: POMACS and Ollama in the Wild both scan exposed Ollama hosts; are both kept? → A: Yes, as two contrary entries
  (different authors, scans and periods), but the note treats them as one exposure finding and does not add their
  counts.
- Q: LLM-Redactor's "local requests leaked nothing" is true by construction; may the note cite it as a measurement?
  → A: No. As with PAPILLON's definitional 100%, the note cites only its measured contrast: residual leakage of
  cloud-bound redaction or rephrasing (for example 15.3% redaction-only on PII prompts, 43.6% combined on implicit
  identity), and that local routing covered only part of the requests.
- Q: Does the PoPETs GPT-app study count as direct when it measures declared API parameters, not observed traffic?
  → A: Yes, direct under the C10 rule (a study of LLM applications); the limitation (declared, not observed, flows;
  third-party GPT ecosystem) stays in `limitations` and is reflected in the note's wording ("can send", not "send").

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

### User Story 1 - C10-R1 rests on verified LLM-application evidence, not only normative design texts (Priority: P1)

The paper's integration lead needs C10-R1 to show, with measured LLM-application studies, that local processing keeps
data from a remote operator while networked LLM apps hand user data to operators. A reviewer asking "why believe local
processing avoids remote exposure for LLM work?" then gets measurements, not only privacy-engineering principles.

**Why this priority**: three of the four counted links are normative or architectural; the reason is the base of the
offline-by-default half of C10.

**Independent Test**: open `lit/C10.json` reason C10-R1; every new link has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3` and `merged_from`.

**Acceptance Scenarios**:

1. **Given** the supporting scout candidates, **When** each passes identity, cache and locator checks, **Then** it is
   merged into `links` with all scout fields kept and the three added fields.
2. **Given** a candidate fails any check, **When** screening runs, **Then** it is not merged and the reason is logged
   in `screening-C10.csv` and `search-log-C10.jsonl`.
3. **Given** a candidate already present in C10-R1 (by work key or by a preprint/published twin), **When** merging,
   **Then** it is skipped and logged.

### User Story 2 - The strongest counterevidence is answered or conceded (Priority: P1)

The lead needs the contrary evidence that "local" is not automatically private: exposed self-hosted inference
servers (POMACS, Ollama in the Wild) and on-device aggregation and retention (arXiv 2606.10173). The argument note must
answer or concede it.

**Why this priority**: the owner's outline rules require counterarguments answered, not ignored; locally served models
(LM Studio on loopback) are part of the product design that C10 describes.

**Independent Test**: C10-R1 `contrary` holds each verified contrary candidate with a `bearing`; the argument note
names the strongest one and states the concession or qualifier (loopback binding and access control).

**Acceptance Scenarios**:

1. **Given** verified contrary candidates, **When** merged, **Then** each sits in `contrary` with locator, finding and
   bearing, `revision: 3`, `merged_from` and `music_domain`.
2. **Given** the merged set, **When** the note is rewritten, **Then** it is 4 sentences or fewer, cites only counted or
   newly merged works, and concedes the strongest counterevidence.

### Edge Cases

- POMACS (doi:10.1145/3788097) was read as arXiv 2505.02502 under a different title: one work, one key (the published
  DOI), the arXiv ID and title difference recorded.
- POMACS and Ollama in the Wild both measure exposed Ollama hosts: they are distinct studies (different authors and
  scans) and both may be kept, but the note must not count them as independent confirmations of one number.
- LLM-Redactor is also a scout candidate under C10-R2 (as contrary): a work may appear under two reasons; within
  C10-R1 it counts once.
- A scout "direct" label that conflicts with the round-2 rule (direct = study of LLM applications or agents) is
  re-labelled by the rule, with the change logged.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful open-access copy into `docs/pdf`; if impossible,
  drop the candidate and log why.
- Another agent edits `lit/C10.json` concurrently: implementation waits for the lead's "proceed" and edits only the
  C10-R1 object of the current file.
- SC-002 is not met after verification (no qualifying candidate passes): the shortfall is reported as unmet in the
  quickstart Results and the C10 hand-off, never padded with unverified or off-clause links.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref (or the arXiv
  record for preprints): title, authors, year and venue as resolved.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; the finding is a paraphrase of at
  most 2 sentences with quotes under 15 words, and any numbers match the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-sys"` or
  `"scout-contra"`, and `"music_domain": true|false`.
- **FR-005**: Candidates with scout verdict "contrary" MUST go to `contrary` (with a `bearing`); "supports" candidates
  go to `links`. A candidate whose verified finding limits rather than supports the reason is placed in `contrary`
  with a `bearing`, whatever the scout verdict, and the move is logged in screening and the search log.
- **FR-006**: Works already present in C10-R1 MUST be skipped and logged.
- **FR-007**: A failed candidate MUST be dropped, with the reason logged in `screening-C10.csv` and
  `search-log-C10.jsonl` (entries tagged RP-074).
- **FR-008**: Directness MUST follow the round-2 rule for C10: direct = a study of LLM applications or agents; the
  round-2 review labels of counted links are authoritative and are not changed.
- **FR-009**: The C10-R1 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, and
  answer or concede the strongest counterevidence; `argument_note_revision` is incremented.
- **FR-010**: If no direct link existed, C10-R1 would gain a one-line `no_direct_search` string; since PAPILLON is a
  counted direct link, no such entry is added.
- **FR-011**: Writes MUST be limited to the C10-R1 object of `lit/C10.json`, `lit/search-log-C10.jsonl` and
  `lit/screening-C10.csv`; no git writes, no `.specify/feature.json`, no master artifacts.
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review", and
  counts are reported as counted and newly merged separately.
- **FR-013**: Findings true by construction (for example zero leakage of requests answered locally) MUST NOT be cited
  in the argument note as measured results; only measured contrasts are cited.
- **FR-014**: Contrary entries MUST NOT raise the direct-link count; two contrary works measuring the same phenomenon
  (exposed Ollama hosts) MUST be cited in the note as one finding.

### Key Entities

- **Reason C10-R1**: text, revised text, status, links, contrary, note, argument note and its revision.
- **Link**: work key, identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from, music_domain.
- **Contrary entry**: the link fields plus bearing.
- **Scout candidate**: a proposed entry with `verdict_proposed`.
- **Screening row / search-log line**: the decision trail for each candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 5 scout candidates for C10-R1 have a screening decision (merged or dropped, with reason).
- **SC-002**: C10-R1 holds at least 5 counted or newly merged supporting links, at least 2 of them direct (baseline 4
  counted, 1 direct), unless candidates fail verification.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from; 0 merged entries lack a cached file.
- **SC-004**: The argument note has at most 4 sentences, names the local-serving exposure finding with its
  loopback/access-control qualifier, and keeps the quality-cost concession.
- **SC-005**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits; this feature makes no git writes.
- Merged entries become counted only after the lead's independent re-review; the matrix and `tools/integrate.py` are
  the lead's.
- 3 links is a target, not a cap; extra links are kept when they add direct LLM-application measurements or a
  different method.
- All five candidates are non-music studies (`music_domain: false`) unless the full text shows otherwise.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C10.json`.
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply (OpenAlex bearer key from file, arXiv PDF fetch at
  least 3 s apart, open access only).
