# Feature Specification: Evidence C06-R2, confined changes preserve correct content (RP-059)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-059, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-059 Evidence C06-R2. Reason (narrowed): Because unrestricted revision often damages
content that was already correct, whereas changes confined to an identified location can fix errors with fewer
losses. Merge and verify the scout candidates, update the argument note, reach >=3 verified full-text links with >=1
direct link if one exists, otherwise record the no-direct search trail. Writes only in lit/C06.json,
lit/search-log-C06.jsonl, lit/screening-C06.csv. Same rules as RP-058."

## Context and baseline

Reason C06-R2 (status narrowed) has 3 counted full-text links, 0 direct (matrix, 2026-12-03). It is P1 because it
has no direct link.

| Work | Directness | Locator |
|---|---|---|
| Huang et al. 2024, Cannot Self-Correct Reasoning Yet (arxiv:2310.01798) | indirect | Sec 3.3, Fig. 1 |
| Tyen et al. 2024, find errors vs correct given location (doi:10.18653/v1/2024.findings-acl.826) | indirect | Sec 4, Fig. 2, Table 6 |
| Liu et al. 2019, You Cannot Fix What You Cannot Find (doi:10.1109/icst.2019.00020) | indirect | Sec IV.C, Table IX; Sec IV.D, Table X, Fig. 4 |

Contrary already recorded: Self-Refine (multi-aspect trade-offs). Round-2 review verdict on the note: acceptable
(Liu et al. is oracle location vs ranked suspicious locations in template program repair, not LLM revision).

Open candidates for this reason (all revision 3, unreviewed):

| Source file | Work | Scout directness | Role |
|---|---|---|---|
| scout-hci/C06-R2.json | MusiChat: Vibe Composing for Music Creation (arxiv:2607.24873, 2026) | direct | link |
| scout-hci/C06-R2.json | Louie et al. CHI 2020, Novice-AI music co-creation (doi:10.1145/3313831.3376739) | indirect | link |
| scout-llm/C06-R2.json | When Models Edit Too Much: minimal code edits (doi:10.18653/2026.emnlp-main.2092) | direct (code) | link |
| scout-llm/C06-R2.json | Precise Debugging Benchmark (arxiv:2604.17338) | direct (code) | link |
| scout-llm/C06-R2.json | RARR (doi:10.18653/v1/2023.acl-long.910) | indirect | link |
| scout-llm/C06-R2.json | Snell et al., Scaling test-time compute (arxiv:2408.03314) | indirect | link |
| scout-contra/C06.json | Snell et al. (arxiv:2408.03314), targeting C06-R2 | indirect | contrary |

Snell et al. appears twice (as a link and as a contrary item); it is one study and must be placed once, in the list
its finding actually supports.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which candidates can be direct under the umbrella definition? → A: Only music studies whose measured result
  bears on the mechanism: MusiChat (edits to a persistent symbolic song state vs regenerate-from-scratch) is direct if
  its locator shows a measured preservation result; Louie et al. (symbolic music, user study) is direct only if its
  locator reports a measured or coded observation about bounded vs whole-score regeneration, otherwise indirect as the
  scout says. Code-repair, text-attribution and math-revision studies are indirect; the scout label is kept in
  `scout_directness`.
- Q: With six candidate works and a target of 3, which are merged? → A: Every candidate that passes verification and
  either is direct or adds a method not already present (measured over-editing, edit-level precision, intent
  preservation under targeted edits, correct-to-incorrect rate under repeated revision). A verified candidate that adds
  neither is logged as "excluded: redundant" in screening, not merged.
- Q: Where does Snell et al. go for C06-R2, given one scout files it as support and another as contrary? → A: Into
  `links` once, for the first half of the reason (repeated unrestricted revision turned correct answers incorrect),
  with the scout-contra bearing (preservation needed an external selector) recorded in its `counterevidence` field and
  `merged_from` naming both scouts.
- Q: What if a candidate's identifier does not resolve (the 2026 EMNLP DOIs lack the usual version segment)? → A:
  Resolve via Crossref, then the ACL Anthology ID or OpenAlex; record the identifier that resolves. If none resolves to
  the same title and authors, drop and log.
- Q: What if MusiChat or any candidate comes from this repository or its authors' own MidiGenesis work? → A: Excluded
  (repository work is not literature, worker brief); authorship and code links are checked during verification.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what this feature and later review rounds did; they do not change what was delivered.

- Q (checklist review 2026-12-03): How is Snell et al. used here versus in C06-R3 (RP-060)? → A: Per reason, for
  different findings. Here it is one `links` entry (`halves: "damage"`; `merged_from` lists scout-llm and scout-contra)
  for the share of correct answers turned incorrect under repeated revision (Sec 6.1), with the scout-contra bearing
  (preservation needed an external selector) in its `counterevidence`. In C06-R3 it is `contrary` for a different
  finding: a fine-tuned reviser kept gaining over long revision chains. Review round 4 later judged it partial for R2
  (fine-tuned reviser under a stated distribution shift).
- Q (checklist review 2026-12-03): Which directness rule governs after review round 3? → A: The C04-C06 convention of
  `lit/review-round3-C06.json` `method`: direct = the mechanism tested in LLM agents or applications, `music_domain`
  judged separately. It replaces the first Clarification's umbrella reading for code studies (the minimal-edit and PDB
  studies stay direct, not music); a scout label that differs is still kept in `scout_directness` (FR-006).
- Q (checklist review 2026-12-03): How is SC-003 checked? → A: From recorded fields: a link counts as a direct music
  link when its `directness` is "direct", the work is a music study (`music_domain` in the review file) and its review
  verdict is "supports". This feature merged MusiChat and Ding 2026 as direct music links and so skipped the trail;
  review round 3 judged both partial for R2, so the trail was reinstated (`no_direct_search`, citing the 6 Crossref
  queries tagged "RP-059 no-direct" and the editing-related RP-058/RP-060 OpenAlex queries) and later updated for the
  RP-143 music study (Fernandes et al. 2026).
- Q (checklist review 2026-12-03): What does SC-001 count? → A: 6 distinct works from 7 scout records (Snell et al. is
  filed by two scouts); each work is decided once for C06-R2.
- Q (checklist review 2026-12-03): How is an ACM paper without an open-access copy handled? → A: Only a lawful open
  copy is used: the ACM open-access version or an author-posted copy (Louie et al. was read from the authors' copy,
  recorded in `verification.note` and `source_url`); if none exists the candidate is dropped with a screening row "no
  OA full text", never fetched through a paywall.
- Q (checklist review 2026-12-03): Which contrary work is "strongest"? → A: The verified work that, if true, defeats the
  most of the reason, ranked direct above indirect, controlled above uncontrolled, music above other domains. Before
  the red team the note conceded the oracle-location limit (Tyen et al.: LLMs locate their own mistakes poorly, so
  confined edits help only with a correct location); after RP-143 it is Fernandes et al. 2026 (direct, music: prompted scoped
  edits admitted 29.37%, about 21% passed), conceded in the note and `redteam_response`.
- Q (checklist review 2026-12-03): What must the note cover? → A: Both halves (damage from unrestricted revision;
  confined edits losing less) and the oracle-location limit, with the strongest contrary work answered or conceded.
- Q (checklist review 2026-12-03): How is the 4-sentence limit counted, and what governs later rounds? → A: A sentence
  ends in '.', '?' or '!' followed by a space or the end of the field; abbreviations and decimal points do not end
  sentences. The limit binds the note as this feature first wrote it; later re-reviews (`lit/review-round3-C06.json` ..
  `lit/review-round6-C06.json`) and the RP-143 red-team reconciliation are governed by their review files.
- Q (checklist review 2026-12-03): Which order and access rules apply? → A: Phase B starts after the lead's "proceed";
  RP-058..RP-061 edit `lit/C06.json` serially (plan Structure Decision, single writer). Lawful open access only; the
  OpenAlex key is sent only as a bearer header and never printed, logged, written or put in a URL; on OpenAlex HTTP 429
  no keyless call is made (Crossref, DataCite, arXiv API or Europe PMC instead, logged); PDFs in `docs/pdf/`.
## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The integration lead needs the seven candidate records for C06-R2 checked independently and merged into links or
contrary, so the reason gains verified support, ideally its first direct (music) link.

**Why this priority**: C06-R2 has no direct link; MusiChat and Louie et al. are the first music-domain candidates.

**Independent Test**: Each candidate work for C06-R2 is either in `links` or `contrary` with `revision: 3` and
`merged_from`, or dropped with a logged reason in `lit/screening-C06.csv`.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator check out, **When** merged, **Then** it keeps all
   scout fields plus `revision: 3` and `merged_from`.
2. **Given** a candidate that fails any check (identity, PDF, locator), **When** screened, **Then** it is dropped and
   logged.
3. **Given** a candidate that appears in two scout files (Snell et al.), **When** merged, **Then** it is placed once
   in `links` (first half of the reason), with the contrary bearing in `counterevidence` and both scouts named in
   `merged_from`.
5. **Given** a verified candidate that is neither direct nor adds a new method, **When** screened, **Then** it is
   logged "excluded: redundant" and not merged.
4. **Given** a candidate with an unusual identifier (a 2026 arXiv or a DOI without the usual version segment),
   **When** checked, **Then** identity is confirmed against a registry before merging or it is dropped.

### User Story 2 - Argument note rewritten (Priority: P1)

The lead needs the C06-R2 note to show how the counted and merged links jointly support both halves of the reason
(unrestricted revision damages correct content; confined changes lose less) and to answer the strongest
counterevidence (confinement helps only when the location is right; revision can also help without a selector).

**Independent Test**: At most 4 sentences; supporting statements trace only to the reason's links; the strongest
contrary work is named with a rebuttal or concession.

### User Story 3 - Directness settled (Priority: P1)

The lead needs either a direct link under the umbrella definition (mechanism tested on symbolic music or LLM music
generation) or a `no_direct_search` trail.

**Independent Test**: At least 1 merged link is direct by the umbrella definition, or `no_direct_search` lists at
least 6 queries across at least 2 sources.

### Edge Cases

- A candidate system is MidiGenesis itself or derived from this repository: excluded (repository work is not
  literature).
- A code-repair study is labelled "direct" by the scout: relabelled indirect under the umbrella definition (not music)
  unless the clarification step decides otherwise; recorded.
- A candidate's finding supports only one half of the reason: merged, with the half stated in its entailment.
- MusiChat's comparison mixes state persistence with locality: the entailment states which variable was manipulated.
- Another agent is editing `lit/C06.json`: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C06-R2 MUST end with at least 3 verified full-text links (target 3, not a cap; extra links only if they
  add a direct study or a different method).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref (or arXiv ID), cached
  PDF in `docs/pdf` with matching sha256, locator read by the implementer.
- **FR-003**: Merged items MUST keep all scout fields and add `"revision": 3` and `"merged_from": "scout-<name>"`.
- **FR-004**: Works already present under C06-R2 MUST be skipped; one study appears once per reason.
- **FR-005**: Every drop MUST be logged in `lit/screening-C06.csv`; every query in `lit/search-log-C06.jsonl`.
- **FR-006**: Directness MUST follow the umbrella definition; a scout label that does not meet it is corrected, the
  scout's label kept in `scout_directness`, and the correction logged.
- **FR-007**: The `argument_note` MUST have at most 4 sentences, follow only from counted or merged links, and answer
  or concede the strongest counterevidence.
- **FR-008**: If no link is direct, the reason MUST carry `no_direct_search` with at least 6 logged queries across at
  least 2 sources.
- **FR-009**: Writes limited to the three C06 lit files and this feature directory; no git writes; no
  `.specify/feature.json` edits; quotes under 15 words; open access only.
- **FR-010**: Merged links MUST stay unreviewed; the feature ends "implemented, awaiting re-review".

### Key Entities

- **Reason C06-R2**: id, text, revised text, status, links, contrary, argument_note, optional no_direct_search.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, cache sha256, target list.
- **Screening and search-log records**: as in the worker brief.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 distinct candidate works for C06-R2 decided (merged, or excluded as failed or redundant with a
  logged reason).
- **SC-002**: C06-R2 has at least 3 verified full-text links after implementation (baseline 3).
- **SC-003**: Direct links rise from 0 to at least 1, or a no-direct trail of at least 6 queries across 2 sources exists.
- **SC-004**: The argument note has at most 4 sentences and names at least 1 contrary work.
- **SC-005**: 0 merged items lack identity check, cache hash or own-read locator.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- Implementation starts only after the lead's "proceed".
- The lead commits, reruns integration and organises the independent re-review.
