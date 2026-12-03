# Feature Specification: Evidence C04-R1 (role prompts partition a task)

**Feature Branch**: none (research ledger task RP-050; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-050 "Evidence C04-R1" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C04:
"Specialized agents may improve multitrack coordination under matched inference budgets." Reason C04-R1 (narrowed):
"Because role prompts partition a task into subproblems that a single undifferentiated prompt handles less completely
(evidence from text, code and symbolic-music agents, not budget-matched)."

## Context and baseline

- Ledger baseline: 3 verified links, 0 direct. Progress after round 2 (`lit/C04.json`, `claim-evidence-matrix.csv`):
  4 counted links (ComposerX, ChatDev, Self-collaboration, SPP), 1 direct (SPP, text-task mechanism test), argument note
  present.
- Round-2 review (`lit/review-round2-C04-C05-C06-C13.json`): the note is "acceptable with one overstatement"; SPP is
  one call but a long simulated dialogue, so it partitions "without extra agents or calls", not "at no extra budget".
- Contrary already recorded: CoComposer (single GPT-4o agent above ComposerX on automatic aesthetics) and Tran and Kiela
  2026 (single agents match multi-agent systems at equal thinking budgets).
- Unreviewed scout candidates (revision 3): `lit/candidates/scout-hci/C04-R1.json` (AI Chains; AI Song Contest; Novice-AI
  Music Co-Creation), `lit/candidates/scout-llm/C04-R1.json` (Towards a Science of Scaling Agent Systems;
  Single-agent or Multi-agent Systems? Why Not Both?; personas in system prompts do not help; AgentVerse) and
  `lit/candidates/scout-contra/C04.json` (Scaling Agent Systems and Single-or-Multi offered as contrary).

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Are the human co-creation music studies (AI Song Contest, Novice-AI Music Co-Creation) "direct" for C04-R1? → A:
  No, indirect: they test people partitioning music generation across models or voices, not role prompts given to a
  language model; the entry records them as music-domain analogues with a qualitative or user-study method.
- Q: Where does a candidate go when the scout filed it as support but its finding cuts against the reason (Scaling
  Agent Systems, Single-or-Multi, personas in system prompts)? → A: Into `contrary` only, never both lists; a partial
  positive (e.g. gains only on decomposable tasks) is stated in the contrary entry's bearing.
- Q: How is a work offered by two scouts (scout-llm and scout-contra) merged? → A: Once, in the list its bearing
  decides, with `merged_from` naming the scout whose entry was kept and a note naming the other.
- Q: May C04-R1 exceed 4 links when scouts offer more? → A: Yes, the lead's brief says merge every verified candidate;
  each new link's entry states what it adds (direct study or a different method), and the lead's re-review decides
  what counts under the umbrella's "fourth link" rule.
- Q: What does the round-2 SPP fix change? → A: Only the argument note wording ("without extra agents or calls"; SPP
  uses longer generations); the SPP link fields stay as reviewed.

### Session 2026-12-03 (lead decisions at "proceed")

- Q: Which definition of "direct" applies to C04? → A: Lead decision: the round-2 review labels win; for C04-C06 "direct" means the mechanism tested in LLM agents or applications (not only music). Existing labels are kept, not relabelled. Every merged link also gets `"music_domain": true/false`, and the argument note states the music-domain gap.
- Q: Do the unchecked reviewer checklists block implement? → A: No. Lead decision: they stay open for the independent reviewer and are waived as an implement gate.
- Q: Where is the PDF cache? → A: `docs/pdf/`; `out/paper-cache` is only a legacy fallback.
- Q: What form does `no_direct_search` take? → A: A one-line string; the full query trail goes in `lit/search-log-C04.jsonl`, tagged with the RP id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The paper's integration lead needs C04-R1 to rest on at least 3 verified, full-text links, with the scout candidates
either merged after the worker's own verification or dropped with a logged reason, so that a reviewer asking "why do
you say role prompts partition a task?" gets checkable, representative evidence.

**Why this priority**: C04 is the claim most exposed to the counterargument that gains come from extra inference;
unverified or mis-sorted candidates would weaken it further.

**Independent Test**: Read `lit/C04.json` reason C04-R1: every link has identity fields as resolved, access full_text,
locator, paraphrase, directness, cache sha256 and source URL; every scout candidate appears as a merged link, a
contrary entry or a logged drop in `screening-C04.csv`.

**Acceptance Scenarios**:

1. **Given** a scout candidate whose identity, cached PDF hash and locator all check out, **When** it supports the
   partitioning mechanism, **Then** it is merged into links with `revision: 3` and `merged_from: scout-<name>`, all its
   fields kept.
2. **Given** a candidate whose finding cuts against the reason (e.g. budget-matched results where agents lose),
   **When** merged, **Then** it goes into `contrary`, not `links`, even if the scout filed it as a link.
3. **Given** a candidate that fails identity, PDF or locator verification, **When** screened, **Then** it is dropped
   and the reason is logged in the screening file.
4. **Given** a candidate already present under C04-R1 (same study, any version), **When** merging, **Then** it is
   skipped.

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

The integration lead needs C04-R1's argument note to explain how the counted and newly merged links jointly entail the
reason, apply the round-2 reviewer fix, and concede the strongest counterevidence.

**Why this priority**: The owner's assertion-outline definition requires argumentation and answered counterarguments,
not a citation list.

**Independent Test**: The note has at most 4 sentences, names only counted or newly merged links, uses "without extra
agents or calls" for SPP, and names the strongest contrary result (budget-matched single-agent parity) as answered or
conceded.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is rewritten, **Then** it passes the "why?" and "because" tests for
   the narrowed reason and says nothing about multi-agent superiority at matched budgets.

### Edge Cases

- A scout candidate is the same study as an existing link or contrary entry under another C04 reason: may be added
  under C04-R1 only if its finding bears on partitioning; duplicates within C04-R1 are skipped.
- A scout labels a contrary finding "direct" support (Scaling Agent Systems, Single-or-Multi): its bearing decides the
  list, not the scout's label.
- A user-study finding (human co-creation tools) shows partitioning helps people, not prompts: merged as an indirect
  link whose limitations say so.
- A work is offered by two scouts: merged once (see Clarifications).
- The cached PDF is missing or its hash differs: the candidate is not merged until a lawful open-access copy is cached
  and hashed; no paywall bypass.
- Another agent edits `lit/C04.json` concurrently: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C04-R1 MUST end with at least 3 verified full-text links (currently 4 counted); 3 is a target, not a cap.
- **FR-002**: C04-R1 MUST keep at least 1 direct link (lead decision: mechanism tested in LLM agents or applications; round-2 review labels win; `music_domain` recorded separately)
  where one exists; if none exists after merging, a `no_direct_search` trail of at least 6 queries over 2 or more
  sources MUST be recorded.
- **FR-003**: Every scout candidate for C04-R1 (scout-hci, scout-llm, and scout-contra entries bearing on R1) MUST be
  verified by the worker before merging: identity via OpenAlex or Crossref (arXiv ID through OpenAlex), the cached PDF
  in `docs/pdf` with its sha256 recomputed, and the locator read in the full text.
- **FR-004**: A verified candidate MUST be merged into `links` or `contrary` by its bearing, keeping all its fields,
  with `revision: 3` and `merged_from: "scout-<name>"`; works already present under C04-R1 MUST be skipped; a work
  offered by two scouts MUST be merged once; no work MUST appear in both `links` and `contrary`.
- **FR-005**: A candidate that fails any check MUST be dropped and the reason logged in `screening-C04.csv`; every
  verification query MUST be logged in `search-log-C04.jsonl`.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, apply
  the round-2 fix for SPP, and concede or answer the strongest counterevidence.
- **FR-007**: Merged links MUST stay unreviewed (no verdict written by the worker) until the lead's independent
  re-review; the feature ends "implemented, awaiting re-review".
- **FR-008**: Writes MUST be limited to `docs/lab/paper/lit/C04.json`, `search-log-C04.jsonl`, `screening-C04.csv`,
  new PDFs in gitignored `docs/pdf/`, and this feature directory; no git writes, no master-artifact edits.
- **FR-009**: Quotes MUST be under 15 words; open access only; no provider spend; the OpenAlex key only as a bearer
  header, never printed or written.

### Key Entities

- **Reason C04-R1**: text, revised text, status (narrowed), links, contrary, argument note, optional
  `no_direct_search`.
- **Scout candidate**: work key, identity fields, locator, finding, directness, scout name; verification outcome
  (merge to links, merge to contrary, drop with reason).
- **Verification record**: identity source and result, PDF path and sha256, locator checked; logged in the search log
  and screening file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of C04-R1 scout candidates (9 entries across 3 files, 7 distinct works)
  end as merged link, merged contrary or logged drop.
- **SC-002**: C04-R1 has at least 3 verified full-text links and at least 1 direct link (or a no-direct trail of at
  least 6 queries over 2 sources).
- **SC-003**: 0 merged entries lack identity fields, locator, sha256 or source URL.
- **SC-004**: The argument note has at most 4 sentences and names the strongest contrary result.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" message gates implementation; another agent is editing `lit/C04.json` in Phase A.
- Scout candidates are unreviewed leads, not evidence, until the worker verifies them and the lead re-reviews them.
- Human co-creation studies (AI Song Contest, Novice-AI Music Co-Creation) test partitioning of music work by people
  using models; whether they count as "direct" follows the round-2 rule (mechanism tested in LLM agents or applications); music studies get `music_domain: true`.
- `tools/integrate.py` is rerun by the lead, not by this feature.
