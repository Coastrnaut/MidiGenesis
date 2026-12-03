# Feature Specification: Evidence C17-R2, repeated material as structural anchors (RP-103)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-103, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-103 Evidence C17-R2. Reason (narrowed): Because repeated material makes up most of a
popular song and more repeated, representative sections are somewhat more recognizable, recurring hooks are plausible
structural anchors (perceptual and correlational evidence only). Baseline 2 counted, 1 direct. Merge and verify the
scout candidates for C17-R2 (scout-music: Burgoyne et al. Hooked 2013, Van Balen et al. chorus features 2013, Agres
et al. trance repetition 2016; scout-theory: Hooked 2013 again, Kaneshiro et al. 2017 Shazam engagement), apply the
round-2 reviewer fix (Huron 2013: fifty recorded works, vocal works excluded and selected for repetition units, so the
94% is partly by construction), update the argument note. Writes only in lit/C17.json, lit/search-log-C17.jsonl,
lit/screening-C17.csv. Umbrella definitions from specs/rp-001-evidence-round2."

## Context and baseline

Reason C17-R2 (status narrowed) has 2 counted full-text links, 1 direct (matrix, 2026-12-03):

| Work | Directness | Locator |
|---|---|---|
| Dai, Zhang and Dannenberg 2020, arxiv:2010.07518 | direct | Sec 4.1, Fig. 1; Sec 4.2 |
| Van Balen et al. 2015, Corpus Analysis Tools for Computational Hook Discovery, doi:10.5281/zenodo.1415037 | indirect | Sec 3.1; Sec 4.1, Table 2; PDF p.6 |
| Huron 2013, doi:10.7916/cm.v0i96.5312 (partial, not counted) | indirect | journal pp.24-25, p.27 |

No contrary items are recorded for R2. `dropped_links` holds Hooked 2013 (key `ismir:2013-000101`, revision 2:
fails the why test, a 26-tester pilot that does not involve repetition and comes from the same Hooked! programme as Van
Balen 2015).

Round-2 review: R2 is the weakest reason (2 counted links, hooks only correlational). Huron is partial: fifty
recorded works (not fifty cultures), vocal works excluded, works selected for identifiable repetition units, so the 94%
is partly by construction; the note conceded the vocal exclusion but not the selection effect. The current note (after
f274dff4) states both.

Open candidates for this reason (4 distinct works, 5 entries):

- `lit/candidates/scout-music/C17-R2.json`: Burgoyne et al. 2013, "Hooked" (ISMIR 2013, doi:10.5281/zenodo.1417599);
  Van Balen et al. 2013, "An Analysis of Chorus Features in Popular Song" (ISMIR 2013, doi:10.5281/zenodo.1415623);
  Agres et al. 2016, "The Effect of Repetitive Structure on Enjoyment in Uplifting Trance Music" (ICMPC14,
  hal:hal-01798672).
- `lit/candidates/scout-theory/C17-R2.json`: Hooked 2013 again (key `openalex:W1500657326`); Kaneshiro et al. 2017,
  "Characterizing Listener Engagement with Popular Songs Using Large-Scale Music Discovery Data" (Frontiers in
  Psychology 8:416, doi:10.3389/fpsyg.2017.00416).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which PDF cache is authoritative? → A: `docs/pdf/`; `out/paper-cache` is a legacy fallback (standing lead
  decision).
- Q: Hooked 2013 was dropped in revision 2; two scouts propose it again under two other keys. Is it re-merged? → A:
  No. It is the same work as the dropped `ismir:2013-000101` and is treated as already present; both scout entries are
  skipped and logged in the screening file ("previously dropped, revision 2 review; no new grounds"). A changed
  verdict is left to the lead's re-review.
- Q: Do Van Balen et al. 2013 and Van Balen et al. 2015 count as independent? → A: No; same group and programme. Both
  may be links (distinct studies, distinct data), but the note says they are not independent.
- Q: Is Agres et al. 2016 support or contrary? → A: `links` (indirect), if verified: manipulating harmonic repetition
  alone changed listener enjoyment, which answers "why believe repetition is perceptually consequential". Its
  non-monotonic result (moderate repetition liked least) stays in `counterevidence` and is conceded in the note; it is
  not also listed as contrary.
- Q: Kaneshiro et al. has no OpenAlex ID in the scout entry. → A: Identity via Crossref DOI and an OpenAlex DOI lookup
  at implement time; the resolved OpenAlex ID is added to the merged record.
- Q: Which directness labels apply? → A: All four candidates are audio or listener studies, not tests on symbolic
  music or LLM generation, so `indirect`, with `"music_domain": true`; the theory scout's `direct` label for Hooked is
  moot because Hooked is skipped.
- Q: How is closure counted? → A: Counted links only; the report states "counted 2 + merged pending M". R2 has 1
  counted direct link (Dai 2020), so no `no_direct_search` is required.
- Q: Strongest counterevidence? → A: Agres et al.'s non-monotonic preference (more repetition is not uniformly better)
  and Kaneshiro et al.'s weaker chorus-onset effect than vocal-onset effect; plus the reason's standing concession that
  no study shows hooks anchoring generation or brief adherence.
- Q: Does the reason text change? → A: No; the narrowed text stands. A wording change, if the merged evidence warrants
  it, is proposed to the lead, not written.
- Q: What if every candidate fails verification and R2 stays at 2 links? → A: R2 stays at 2 counted links, the report
  flags it as below the 3-link target and no link is padded; the shortfall is not a blocker for the feature.
- Q: Where are directness or field decisions traced? → A: In `specs/rp-103-c17-r2-evidence/trace.md` (one row per
  decision: field, old value, new value, source), kept inside the feature directory.

- Q: (checklist review 2026-12-03) Do this feature's FRs and SCs also bind the later rounds on C17-R2? → A: No.
  They describe the RP-103 revision-3 task and are judged on the state it handed over (the RP-103 rows of
  `specs/rp-103-c17-r2-evidence/trace.md`). Later changes to C17-R2 came from the independent re-reviews
  (`lit/review-round3-C17.json` to `lit/review-round6-C17.json`) and the red team RP-154 (`lit/redteam-C17.json`) and
  are governed by those files and the RP-134 node budget. In particular: after review round 3 the lead adopted the C17
  directness rule (direct = measured on symbolic music or symbolic music generation), which supersedes the directness
  defaults and alignments of this spec; entries with `merged_from` `redteam-RP-154` or a review file are later-round
  merges, not this feature's; and the 4-sentence `argument_note` limit binds the note this task wrote, while the later
  answered note is governed by the review rounds.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The lead needs R2, the weakest C17 reason, strengthened only by verified, representative evidence: each scout
candidate checked by a second reader and merged, skipped as a duplicate, or dropped with a logged reason.

**Why this priority**: R2 is below the 3-link target with 2 counted links.

**Independent Test**: Each of the 5 scout entries for C17-R2 is either merged into `links` with `revision: 3`,
`merged_from` and `music_domain`, or logged as skipped or dropped in `lit/screening-C17.csv`.

**Acceptance Scenarios**:

1. **Given** a verified candidate, **When** merged, **Then** it keeps all scout fields and gains `revision: 3`,
   `merged_from` and `music_domain`.
2. **Given** Hooked 2013 (two scout entries), **When** screened, **Then** both are skipped as the previously dropped
   work and logged.
3. **Given** a candidate failing identity, hash or locator checks, **When** screened, **Then** it is dropped and the
   reason logged.

### User Story 2 - Argument note follows only from counted or newly merged links (Priority: P1)

**Independent Test**: The note has at most 4 sentences, keeps the Huron corrections (fifty recorded works, vocal works
excluded, selection effect), marks merged links pending re-review, notes the Van Balen non-independence and concedes
the strongest counterevidence.

**Acceptance Scenarios**:

1. **Given** the merged items, **When** the note is rewritten, **Then** every supporting statement traces to a link in
   C17-R2 and the non-monotonic repetition preference is conceded.

### Edge Cases

- The Van Balen 2013 PDF exists under two cache names (`ismir2013-vanbalen-chorus-features.pdf`,
  `vanbalen2013-ismir-chorus.pdf`): the hash of the scout's `cache_file` is checked; the other is noted.
- Agres et al. is a HAL deposit of a conference paper: identity via HAL and OpenAlex; the venue is recorded as ICMPC14.
- A candidate supports a different C17 reason better: not moved; noted for the lead.
- Another agent is editing `lit/C17.json`: implementation waits for "proceed"; RP-102..RP-105 edit serially.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C17-R2 SHOULD reach at least 3 verified full-text links (target 3, not a cap); closure counts only
  counted links; if no candidate passes, R2 stays at 2 and the shortfall is reported, never padded.
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex, Crossref/DataCite or HAL, cached
  PDF in `docs/pdf/` with matching sha256, and the locator read by the implementer.
- **FR-003**: Each merged item MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-<name>"` and
  `"music_domain"`.
- **FR-004**: Works already present MUST be skipped and logged; "already present" means the same study in `links`,
  `contrary` or `dropped_links` of C17-R2 under any key (DOI, proceedings or HAL key, preprint/published twin, as for
  Hooked 2013); one study counts once.
- **FR-005**: Each decision MUST be logged in `lit/screening-C17.csv`; each query in `lit/search-log-C17.jsonl` tagged
  RP-103.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links,
  keep the Huron corrections, and concede the strongest counterevidence.
- **FR-007**: Directness MUST follow the umbrella definition and reviewer labels; scout labels are not authoritative.
- **FR-008**: Writes MUST be limited to `lit/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-009**: Quotes MUST stay under 15 words; only open-access full text.
- **FR-010**: Merged items MUST remain unreviewed; the feature ends "implemented, awaiting re-review", reporting
  "counted 2 + merged pending M".

### Key Entities

- **Reason C17-R2**: id, text, revised text, status, links, contrary, dropped_links, argument_note, note.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, music_domain, cache sha256,
  cache file.
- **Screening record**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log record**: date, source, query, filters, returned, examined, notes (tagged RP-103).
- **Trace row**: field changed, old value, new value, source of the decision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 scout entries for C17-R2 are decided (merged, skipped or dropped with a logged reason).
- **SC-002**: The report states "counted 2 + merged pending M" (M at most 3).
- **SC-003**: The note has at most 4 sentences and concedes at least 1 contrary finding.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: 0 re-merged works that are listed in `dropped_links`.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- Review-file directness labels win over worker or scout fields.
- PDF cache is `docs/pdf/`; `out/paper-cache` is a legacy fallback.
- Phase B waits for the lead's "proceed"; ledger baselines are lead-owned.
