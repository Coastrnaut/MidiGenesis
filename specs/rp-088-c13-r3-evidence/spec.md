# Feature Specification: Evidence C13-R3 (strong optimization can exploit proxies)

**Feature Branch**: none (research ledger task RP-088; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-088 "Evidence C13-R3" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C13:
"Symbolic metrics are diagnostics rather than universal musical-quality measures." Reason C13-R3 (narrowed): "Because
optimizing hard against a proxy can raise the proxy while lowering the target (shown for learned reward models and for
music-theory rewards without a data term); this concerns strong optimization pressure, and exploitation is not
inevitable when selecting from a finite candidate pool."

## Context and baseline

- Ledger baseline: 2 verified links, 1 direct. Progress after round 2: 3 counted links (Gao et al. 2023, indirect;
  Sequence Tutor, direct; Pan et al. 2022, indirect), argument note present and judged "sound".
- Contrary recorded: Sequence Tutor (KL-regularised variants did not collapse) and Skalse et al. 2022 (finite policy
  sets admit unhackable proxies). Only one music-specific direct link (Sequence Tutor) per the round-2 claim comment.
- Unreviewed scout candidates (revision 3):
  - `lit/candidates/scout-eval/C13-R3.json`: Wu et al. 2026 "Generative Adversarial Post-Training Mitigates Reward
    Hacking in Live Human-AI Music Interaction" (symbolic accompaniment, reward hacking under RL; filed as support,
    direct); de Oliveira et al. 2024 "The PESQetarian" (speech metric gamed; support, indirect); Beirami et al. 2025
    best-of-n KL bound (support for the finite-pool qualifier, indirect); Huang et al. 2025 "Is Best-of-N the Best of
    Them?" (filed as contrary: best-of-N hacks beyond a pool-size threshold).
  - `lit/candidates/scout-contra/C13.json`: NotaGen (IJCAI 2025; CLaMP-DPO raised the proxy and listener preference;
    filed as contrary).

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap.

Standing lead decisions (recorded, not re-asked):

- PDF cache is `docs/pdf/`; `out/paper-cache` is only a legacy fallback (the ledger acceptance text still names it).
- Directness labels in the round-2 review files win over worker fields; C13 keeps the umbrella definition of
  "direct". Every merged link also gets `"music_domain": true/false`.
- `no_direct_search` is a one-line string; the full query trail goes in `lit/search-log-C13.jsonl`, tagged RP-088.
- The reviewer checklist (`checklists/evidence.md`) stays open for the independent reviewer; when implement flags it,
  note it and proceed.
- `lit/C13.json` was updated by the review-fix pass (commit 560379dd); re-read it immediately before any edit.
- Closure counts only reviewed (counted) links; merged links end "awaiting re-review". Audit trace tables stay inside
  this feature directory.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Is Wu et al. 2026 (RL post-training of a melody-to-chord model) a direct link? → A: Yes, proposed direct with
  `music_domain: true`: the mechanism (proxy reward raised while unmeasured musical qualities collapse) is tested in
  symbolic music; its finding that a KL constraint was insufficient, against Sequence Tutor's KL success, is stated in
  `counterevidence`.
- Q: Where does Beirami et al. (best-of-n KL bound) go? → A: Into `links` (indirect, `music_domain: false`), because it
  supports the reason's finite-pool qualifier as worded; its `entailment` names that it supports the qualifier, not
  the exploitation half.
- Q: Where does Huang et al. 2025 (best-of-N hacks beyond a pool-size threshold) go? → A: Into `contrary`, as filed,
  with a bearing that it limits the finite-pool qualifier (large pools ranked by an imperfect score can still be
  exploited); it is not also a link.
- Q: Which contrary result is strongest for the note? → A: NotaGen (in-domain music: moderate DPO pressure raised the
  proxy and listener preference together), merged to `contrary` with `music_domain: true`; the note concedes it as a
  boundary condition (pressure level matters), alongside the existing Skalse and Sequence Tutor concessions.
- Q: Is the PESQetarian link admissible outside music? → A: Yes, as indirect (`music_domain: false`): it is a measured
  Goodhart case with an expert listening test; limits stated (speech, deliberate exploitation, 10 listeners).
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-5
  (`lit/review-round3-C13.json`..`review-round5-C13.json`), `lit/review-rereview-C04-C05-C06-C10-C11-C12-C13-C14.json`
  and the RP-150 red-team merges (`merged_from: "redteam-RP-150"`) later relabelled directness, replaced the
  true/false `music_domain` with a descriptive domain string (round 3: state the domain wherever the work is cited),
  moved or added entries and revised the argument note (`argument_note_revision`). The counts, placements and labels in
  this spec are this feature's revision-3 snapshot; FR-001/FR-002 are judged on the reviewed state the lead's
  `tools/integrate.py` produces. The 4-sentence `argument_note` limit applies to the note as first written by this
  feature; later revisions and red-team merges are governed by their review files.
- Q (checklist review 2026-12-03): Is every candidate decision logged, or only drops? → A: Every candidate decision
  (merge to links, merge to contrary, drop) gets one row in `lit/screening-C13.csv` whose `reason` names this
  feature's RP ID, and every registry call gets one line in `lit/search-log-C13.jsonl` whose `notes` name the RP ID.
- Q (checklist review 2026-12-03): How is SC-003 checked from recorded fields alone? → A: A merged entry (link or
  contrary) passes when it has a resolved identifier (`doi`, `openalex` or `arxiv`), `cache_file`, `cache_sha256`,
  `source_url`, a non-empty `locator` and `finding`, and a `music_domain` value (true/false as first written, or the
  descriptive string later review rounds substituted); merged contrary entries also carry `bearing`. The hash is
  confirmed by recomputing the sha256 of `docs/pdf/<cache_file>`; the decision is the RP-tagged screening row.
- Q (checklist review 2026-12-03): What if every candidate fails verification? → A: Nothing is merged; each candidate
  gets a logged drop; the reason keeps its counted links (3, so FR-001 and FR-002 still hold) and the note may not cite
  a dropped work; the feature still closes as implemented.
- Q (checklist review 2026-12-03): What if OpenAlex is unavailable? → A: The OpenAlex key is sent only as a bearer
  header and never printed or written; on HTTP 429 no keyless or anonymous OpenAlex call is made; identity checks and
  searches fall back to Crossref, DataCite, the arXiv API or Europe PMC, and the 429 is logged in
  `lit/search-log-C13.jsonl`.
- Q (checklist review 2026-12-03): What separates strong from moderate optimisation pressure? → A: Strong = iterated
  or unanchored optimisation against the proxy (RL or search without a KL or data term, extended training, large
  best-of-n pools); moderate = few rounds of fine-tuning anchored to a reference policy or data term, such as NotaGen's
  three CLaMP-DPO rounds. The note keeps the qualifier (US2, SC-004) when it states the pressure condition under which
  exploitation was shown.
- Q (checklist review 2026-12-03): Is placing Beirami et al. in links consistent with Skalse et al. in contrary? → A:
  Not fully; the round-3 review (`lit/review-round3-C13.json`) found both play the same role (bounding the
  finite-pool qualifier) and the lead moved Beirami et al. to `contrary` with `role` qualifier evidence, beside Skalse
  et al. The links placement in the Clarification above is this feature's revision-3 snapshot.
- Q (checklist review 2026-12-03): What if a scout-claimed venue cannot be confirmed in the registry? → A: The entry
  records the venue as "per arXiv header" (research.md D1); identity rests on the arXiv ID and OpenAlex or Crossref
  record; the merge is not blocked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The integration lead needs C13-R3 to rest on at least 3 verified full-text links, preferably with more music-specific
direct evidence, every scout candidate merged after verification or dropped with a logged reason, and contrary
evidence placed by its bearing, so that a reviewer asking "why say metrics can be exploited?" gets checkable,
representative evidence including the limits of that risk.

**Why this priority**: MidiGenesis ranks candidates by metrics; this reason sets how far metric-driven selection may
be trusted.

**Independent Test**: Read `lit/C13.json` reason C13-R3: every link and contrary entry has identity, full_text access,
locator, paraphrase, directness, `music_domain` (merged entries), sha256 and source URL; all 5 scout candidates appear
as link, contrary or logged drop.

**Acceptance Scenarios**:

1. **Given** a verified candidate showing a proxy rising while a target falls (Wu et al., PESQetarian), **When**
   merged, **Then** it enters links with `revision: 3`, `merged_from` and `music_domain`.
2. **Given** a verified candidate that bounds the risk for finite-pool selection (Beirami et al.), **When** merged,
   **Then** it is placed where its bearing on the narrowed wording puts it, and its entry states which part of the
   reason it supports.
3. **Given** a candidate filed as contrary (NotaGen, Huang et al.), **When** merged, **Then** it goes into `contrary`
   with a `bearing` that says how it limits or qualifies the reason.
4. **Given** a candidate that fails verification, **When** screened, **Then** it is dropped with a logged reason.

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

The note must explain how counted and newly merged links jointly entail the narrowed reason and concede the strongest
counterevidence (moderate-pressure optimisation that tracked listener preference; finite-pool results).

**Independent Test**: At most 4 sentences; names only counted or newly merged links; names the strongest contrary.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is rewritten, **Then** it passes the "why?" and "because" tests and
   keeps the strong-pressure qualifier.

### Edge Cases

- A candidate supports one half of a two-part narrowed reason (exploitation vs finite-pool qualifier): merged to
  links only if its finding supports the reason as worded; otherwise contrary with a bearing.
- Two candidates conflict (Beirami bound vs Huang threshold): both kept, each placed by bearing; the note states the
  joint reading (pool size matters).
- A candidate is in speech audio (PESQetarian): indirect, `music_domain: false`.
- A "direct" label from the scout disagrees with the umbrella definition: the umbrella definition decides.
- Concurrent edits to `lit/C13.json`: wait for "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C13-R3 MUST end with at least 3 verified full-text links (currently 3 counted).
- **FR-002**: C13-R3 MUST keep at least 1 direct link (currently 1, Sequence Tutor).
- **FR-003**: Every scout candidate for C13-R3 (4 in scout-eval, 1 in scout-contra) MUST be verified before merging:
  identity via OpenAlex or Crossref, cached PDF in `docs/pdf` with sha256 recomputed, locator read.
- **FR-004**: Verified candidates MUST be merged into `links` or `contrary` by bearing, all fields kept, with
  `revision: 3`, `merged_from: "scout-<name>"` and `music_domain`; no duplicates; no work in both lists.
- **FR-005**: Drops logged in `screening-C13.csv`; verification queries in `search-log-C13.jsonl`, tagged RP-088.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, and
  concede or answer the strongest counterevidence.
- **FR-007**: Merged entries stay unreviewed; feature ends "implemented, awaiting re-review".
- **FR-008**: Writes limited to `lit/C13.json`, `search-log-C13.jsonl`, `screening-C13.csv`, new PDFs in `docs/pdf/`
  and this feature directory; no git writes; quotes under 15 words; open access only; OpenAlex key only as bearer
  header.

### Key Entities

- **Reason C13-R3**: narrowed text, links, contrary, removed_links, argument note.
- **Scout candidate**: identity, locator, finding, proposed verdict (supports/contrary), scout; verification outcome.
- **Verification record**: identity result, PDF sha256, locator checked; logged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 scout candidates end as merged link, merged contrary or logged drop.
- **SC-002**: C13-R3 has at least 3 counted (reviewed) full-text links and at least 1 counted direct link; merged
  links and contrary entries are reported separately as awaiting re-review.
- **SC-003**: 0 merged entries lack identity, locator, sha256, source URL or `music_domain`.
- **SC-004**: The note has at most 4 sentences and names the strongest contrary result.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" gates implementation.
- Direct = mechanism tested on symbolic music or LLM music generation.
- `tools/integrate.py` is rerun by the lead.
