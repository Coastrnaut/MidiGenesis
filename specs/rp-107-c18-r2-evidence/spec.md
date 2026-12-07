# Feature Specification: Evidence C18-R2 (transformed motif recurrence across pieces)

**Feature Branch**: none (research ledger task RP-107; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-107 "Evidence C18-R2" (kind evidence, priority P2) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C18:
"A shared album plan can coordinate measurable cross-track constraints while retaining diversity." Reason C18-R2
(narrowed): "Because transformed motif recurrence across separate pieces is a recognised musical link (tune-family
variants, leitmotifs) that can be detected computationally, with nontrivial error."

## Context and baseline

- Ledger baseline: 3 verified links, 1 direct. Progress after round 2 (`lit/C18.json`, `claim-evidence-matrix.csv`):
  3 counted links (Meredith 2023 MTP compression: indirect; Krause et al. 2021 leitmotif activity detection:
  indirect; Janssen et al. 2015 symbolic similarity for folk-song occurrences: direct), argument note present.
- Round-2 review (`lit/review-round2-C15-C16-C18-C19.json`): C18-R2 argument note "sound", no change requested.
- Contrary already recorded, both as internal limitations of linked works: Krause et al. (detectors exploited
  pitch-distribution confounds and broke under pitch shift) and Meredith (richer transformation classes did not help
  where transformations were rare).
- Unreviewed scout candidates (revision 3): `lit/candidates/scout-theory/C18-R2.json` with two works: Baker and
  Müllensiefen 2017 (Frontiers in Psychology, listener recognition of Wagner leitmotives) and Savage and Atkinson 2015
  (ISMIR, automatic tune-family identification by sequence alignment), both offered as direct.
- Gap carried from round 1 (`lit/C18.json` gaps): no primary study of cross-track motif reuse in albums.

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): a no-direct closure needs at least 6 logged
queries across 2 or more sources; argument note at most 4 sentences; 3 links is a target, not a cap.

Standing lead decisions (2026-12-03, recorded here, not re-asked):

- PDF cache is `docs/pdf/`; `out/paper-cache` (and the research worktree's copy) is only a legacy fallback.
- Directness labels in the round-2 review files and the matrix win over worker fields; every merged link also gets
  `"music_domain": true/false`.
- `no_direct_search`, if ever needed, is a one-line string; the full query trail goes in `lit/search-log-C18.jsonl`,
  tagged with the RP id.
- The reviewer checklist (`checklists/evidence.md`) stays open for the independent reviewer; when implement flags it,
  note it and proceed.
- `lit/C18.json` was updated by the review-fix pass (commit 560379dd); re-read it before any edit.
- Closure counts only reviewed (counted) links: merged links end "implemented, awaiting re-review" and the report
  reads "counted N + merged pending M". Ledger baselines are lead-owned: report, do not edit.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: What does "direct" mean for C18-R2, and how are the two candidates labelled? → A: Lead decision for C18:
  measured on music, symbolic preferred (audio noted). Savage and Atkinson 2015 is direct (symbolic transcriptions,
  variants across separate songs). Baker and Müllensiefen 2017 is proposed as indirect despite the scout's "direct":
  it measures listener recognition of motives recurring within one opera excerpt (audio), not recurrence across
  separate pieces, consistent with the reviewer's "indirect" for Krause et al.; both get `music_domain: true` and the
  lead's re-review label wins.
- Q: Does Baker and Müllensiefen go into `links` or `contrary`? → A: `links`: recognition is measurable and above
  chance but imperfect (models about 68-70% accurate), which is the reason's "recognised ... with nontrivial error";
  its limiting results (only work-specific expertise predicted recognition; recognition fell with motif complexity)
  stay in `counterevidence` and are conceded in the note.
- Q: How is identity checked for the two works? → A: Baker via Crossref (10.3389/fpsyg.2017.00662); Savage via
  OpenAlex plus DOI resolution of the Zenodo concept DOI 10.5281/zenodo.1417134 and its version record 1417135,
  matched against the ISMIR 2015 proceedings (pp. 162-168).
- Q: How is Savage and Atkinson's accuracy reported, given parameters were tuned on the same 26 tunes? → A: As an
  in-sample result: the paraphrase says the best setting was chosen on the same data, and the note does not present
  85% as a held-out error rate.
- Q: How much may the note change, given the round-2 review called it "sound"? → A: Minimal edit: keep its sentences
  and concessions, add Savage and Atkinson as a second direct symbolic study and Baker and Müllensiefen for listener
  recognition with error, staying within 4 sentences.

Checklist review 2026-12-03 (before closing):

- Q: Do the later rounds change what this feature is judged on? → A: This spec governs the RP-107 snapshot
  (verification, merge and the note as RP-107 wrote it). Later rounds rewrote the reason and the note: red team
  RP-155 (`redteam-C18.json`, which added Ren et al. and Wang et al. to `contrary`) and `review-round3..6-C18.json`.
  Those review files govern the current reason and note and win over this spec.
- Q: What happens to the counts if one or both candidates fail verification? → A: Nothing is removed: C18-R2 stays at
  its 3 counted links (1 direct), each drop is logged, and the closure reports "counted 3 + merged pending M" with M
  the number of candidates that passed (0, 1 or 2).
- Q: Krause et al. and Meredith already appear in both `links` and `contrary`; does FR-004's "no work in both lists"
  forbid that? → A: No. Those pre-existing `contrary` entries record internal limitations of linked works (Context);
  the rule binds the merge of this feature's scout candidates, which must not be placed in both lists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The paper's integration lead needs C18-R2 to rest on at least 3 verified full-text links, with each scout candidate
either merged after the worker's own verification or dropped with a logged reason, so that a reviewer asking "why do
you say transformed motifs link separate pieces and can be detected?" gets checkable, representative evidence.

**Why this priority**: R2 already meets the count; the value is a second direct symbolic study and a listener-side
study showing that recurring motifs are recognised, with their error.

**Independent Test**: Read reason C18-R2 in `lit/C18.json`: every link has identity fields as resolved, access
full_text, locator, paraphrase, directness, `music_domain`, cache sha256 and source URL; both scout candidates appear
as merged links, merged contrary entries or logged drops in `screening-C18.csv`.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator check out, **When** its finding supports the
   reason (recurrence recognised or detected, with error), **Then** it is merged into `links` with all its fields kept,
   `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`.
2. **Given** a candidate whose finding mainly limits the reason (e.g. recognition or detection at chance level),
   **When** merged, **Then** it goes into `contrary` with a `bearing`, not into `links`; a finding that is above
   chance but limited (e.g. recognition dependent on work-specific expertise) stays in `links` with the limit in
   `counterevidence`.
3. **Given** a candidate failing any verification, **When** screened, **Then** it is dropped with a logged reason and
   C18-R2 stays at its 3 counted links (1 direct).

### User Story 2 - The argument note follows only from counted and newly merged evidence (Priority: P2)

The integration lead needs the C18-R2 note to explain how the links jointly entail the reason and concede the
strongest counterevidence (confound exploitation, pitch-shift failure, imperfect listener recognition).

**Why this priority**: The note is already sound; it changes only if a merged link changes what is conceded.

**Independent Test**: The note has at most 4 sentences, names only counted or newly merged links, and concedes that
motif-link checks must be symbolic, transformation-aware and report error.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is revised, **Then** it passes the "why?" and "because" tests and
   does not claim that motif reuse makes an album coherent to listeners.

### Edge Cases

- Baker and Müllensiefen measure recurrence within one opera excerpt, not across separate pieces: the entry's
  limitations must say so and the note may use it only for "recognised ... with nontrivial error".
- Savage and Atkinson (ISMIR 2015) and Janssen et al. (ISMIR 2015) are different studies in the same proceedings:
  not duplicates.
- Savage and Atkinson tune parameters on the same 26 tunes: the limitation is kept and the accuracy is not presented
  as a held-out estimate.
- A Zenodo concept DOI versus version record mismatch (1417134 vs 1417135): identity checked on both; both must
  resolve to the same record and match title, authors, year and the ISMIR 2015 proceedings entry, otherwise the merge
  is blocked and the drop logged.
- The cached PDF is missing or its hash differs: no merge until a lawful open-access copy is cached and hashed.
- Another agent edits `lit/C18.json` concurrently: implementation waits for the lead's "proceed", re-reads the file
  immediately before each write and changes only C18-R2 keys; the duplicate check is repeated if the file changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C18-R2 MUST end with at least 3 verified full-text links (currently 3 counted); 3 is a target, not a
  cap.
- **FR-002**: C18-R2 MUST keep at least 1 direct link (currently 1 counted direct); otherwise a `no_direct_search`
  one-line string with at least 6 logged queries over 2 or more sources is required.
- **FR-003**: Each scout candidate MUST be verified by the worker before merging: identity via OpenAlex or a DOI
  registry, the cached PDF in `docs/pdf/` with its sha256 recomputed and compared, and the locator read in the full
  text.
- **FR-004**: A verified candidate MUST be merged into `links` or `contrary` by its bearing, keeping all its fields,
  with `revision: 3`, `merged_from: "scout-theory"`, `music_domain` and a `verified` record (identity, hash_match,
  locator_read, by, date, and a `directness_note` when the scout's label is changed; data-model.md); a work already
  present under C18-R2 MUST be skipped; a merged candidate MUST NOT appear in both lists (pre-existing
  internal-limitation entries excepted, see Clarifications).
- **FR-005**: A candidate that fails any check MUST be dropped with the reason logged in `screening-C18.csv`; every
  verification query MUST be logged in `search-log-C18.jsonl`, tagged with "RP-107".
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, and
  concede the strongest counterevidence.
- **FR-007**: Merged links MUST stay unreviewed; closure reports "counted N + merged pending M" and the feature ends
  "implemented, awaiting re-review". Two lead gates apply: no write to `lit/C18.json` before the lead's "proceed"
  message, and a merged link counts only after the lead's independent re-review (`review-round3-C18.json` or later).
- **FR-008**: Writes MUST be limited to `docs/lab/paper/evidence/literature/C18.json` (reason C18-R2 only),
  `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`, new PDFs in gitignored `docs/pdf/`, and this feature
  directory; no git writes; no ledger edits.
- **FR-009**: Quotes MUST be under 15 words; open access only; no provider spend; the OpenAlex key only as a bearer
  header, never printed or written.

### Key Entities

- **Reason C18-R2**: text, revised text, status (narrowed), links, contrary, argument note.
- **Scout candidate**: work key, identity fields, locator, finding, directness, scout name; verification outcome.
- **Verification record**: identity source and result, PDF path and sha256, locator checked; logged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of C18-R2 scout candidates (2 entries, 2 works) end as merged link, merged contrary or logged drop.
- **SC-002**: C18-R2 has at least 3 verified full-text links and at least 1 direct link, reported as "counted 3 +
  merged pending M".
- **SC-003**: 0 merged entries lack identity fields, locator, sha256, source URL or `music_domain`.
- **SC-004**: The argument note has at most 4 sentences and names the strongest contrary result (Krause et al.:
  detectors exploited pitch-distribution confounds and broke under pitch shift).
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" message gates implementation; another agent edits `lit/C18.json` in Phase A.
- Scout candidates are unreviewed leads until the worker verifies them and the lead re-reviews them.
- Directness labels in the round-2 review files win over worker fields for existing links.
- Ledger baselines are lead-owned; this feature reports counts and does not edit the ledger.
- `tools/integrate.py` is rerun by the lead.
