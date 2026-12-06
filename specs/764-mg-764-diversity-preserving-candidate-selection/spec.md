# Feature Specification: Diversity-preserving candidate selection

**Feature Branch**: `feat/mg-758-764-auto-loop`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-764 (R6-095), preamble S1. Diversity-preserving candidate selection. Selection preserves distinct alternatives by musical similarity (C14-R3) without trading away hard constraints, and cannot exploit recurrence (C13-R3). Acceptance: on constructed pools the archive holds distinct candidates (pairwise Jaccard below the stated threshold) and always includes the best feasible one; a planted exploit candidate (constraints met by verbatim looping) is rejected by the guard; greedy mode is a flag for the E29 ablation. Failure: the archive drops the best feasible candidate, keeps near-identical candidates, or selects the planted exploit."

## Context

The autonomous production loop (MG-758) picks one candidate song per iteration with a greedy rule: the candidate with
the most satisfied hard checks wins. A greedy choice collapses onto one musical idea and can be gamed: a song that
loops the same bars verbatim can satisfy constraints while being musically empty (paper reasons C13-R3, C14-R2, C14-R3).
This feature adds an **archive selection**: the loop keeps a small set of candidates that are both best on hard
constraints first and musically distinct from each other, repairs from the archive's best and keeps the rest as
fallbacks. A **recurrence guard** rejects any candidate whose exact recurrence is above the declared ceiling. A **greedy
flag** reduces the archive to the single best candidate, so experiment E29 can compare the two.

Basis: maximal marginal relevance (Carbonell and Goldstein 1998, doi:10.1145/290941.291025), one elite per niche
(Mouret and Clune 2015, doi:10.48550/arXiv.1504.04909), novelty with local competition (Lehman and Stanley 2011,
doi:10.1162/EVCO_a_00025). Musical similarity is the project's one transposition-invariant fingerprint library
(MG-687 all-voices fingerprints, Jaccard similarity); this feature adds no fingerprint of its own.

## Clarifications

### Session 2026-12-06

- Q: What archive size, MMR lambda and similarity threshold are used? → A: 4 candidates, MMR lambda 0.7, Jaccard threshold 0.6; frozen before E29.
- Q: How are unknown values treated? → A: R6-010 unknown policy (incomparable by default); never imputed as 0.
- Q: How does this relate to the GUI variant ranking (MG-506)? → A: Reuses its MMR idea on the loop's pools; the GUI ranking is unchanged.
- Q: Which feasible-first ordering is used? → A: Calls the R6-010 ranker interface (lexicographic feasibility, then Chebyshev) rather than its own ordering; only the diversity admission step is new.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep distinct alternatives without losing the best (Priority: P1)

An experiment runner or agent runs the loop with archive selection. From each pool of candidates the archive keeps up
to 4 songs: the best feasible one always, then further songs admitted by maximal marginal relevance only when they are
musically distinct (Jaccard similarity below 0.6 to every song already kept). A song with fewer satisfied hard checks is
never placed ahead of one with more.

**Why this priority**: it is the feature's core behaviour (C14-R3) and the archive is what later repairs draw on.

**Independent Test**: `core.r6_auto_select_archive` builds pools from the frozen R6-004 songs with planted
near-identical copies (an exact copy under a new revision, a transposed copy) and candidates of lower feasibility, and
checks the archive on each.

**Acceptance Scenarios**:

1. **Given** a pool with distinct songs and near-identical copies of the best, **When** the archive is built, **Then**
   it holds at most 4 songs, its first song is the best feasible candidate, and every pair of songs in it has a known
   Jaccard similarity below 0.6 (no near-identical copy is kept).
2. **Given** a pool whose best feasible candidate is also the most similar to the others, **When** the archive is
   built, **Then** that candidate is still kept, first.
3. **Given** a pool with candidates of different satisfied hard-check counts, **When** the archive is built, **Then**
   no kept song has more satisfied hard checks than a song kept before it.
4. **Given** the same pool in any order, **When** the archive is built twice, **Then** the same songs are kept in the
   same order.
5. **Given** the greedy flag, **When** the archive is built, **Then** it holds exactly the best feasible candidate.
6. **Given** a loop run with archive selection on a frozen song, **When** the run ends, **Then** it is accepted with
   the selector named `archive`, every staged song is the archive's best at that iteration, and the archive's other
   songs are reported as fallbacks.

---

### User Story 2 - The recurrence guard rejects looping exploits (Priority: P1)

A candidate that meets its constraints by looping the same material verbatim must never be kept or selected.

**Why this priority**: without the guard, search can buy satisfaction by repetition (C13-R3); a selection that keeps
the exploit means not done.

**Independent Test**: `core.r6_auto_select_guard` plants a candidate built from a frozen song whose bars repeat its
first bars verbatim, marks it as meeting every hard check, and checks that the archive and the selection reject it.

**Acceptance Scenarios**:

1. **Given** a pool containing the planted looping exploit with the best hard-check count and a recurrence ceiling,
   **When** the archive is built, **Then** the exploit is not kept, is listed as rejected with the code
   `orch.auto.select.recurrence`, and the best non-exploit candidate is first.
2. **Given** a current song and a pool holding only the exploit, **When** the selection runs, **Then** it keeps the
   current song (no pick) with the reason `guard`.
3. **Given** a recurrence ceiling and a candidate whose recurrence is unknown, **When** the archive is built, **Then**
   the candidate is rejected (unknown is not treated as below the ceiling).
4. **Given** a candidate already flagged by the loop's own recurrence check, **When** the archive is built, **Then** it
   is rejected even if no ceiling is given to the selector.

### Edge Cases

- Empty pool: the archive keeps only songs already held from earlier calls; the selection keeps the current song.
- A song with no pitched notes has an unknown fingerprint: its similarity to others is unknown, so it is not admitted
  as a distinct alternative (never imputed as similarity 0); it can still be kept when it is the best feasible one.
- Ties in the feasibility order are broken by the Chebyshev score, then by revision text, so results never depend on
  pool order; inside the loop's selector the current song goes first among candidates with an equal objective (before
  the revision tie-break), so a tie never displaces it.
- Invalid settings (archive size outside 1..16, lambda outside 0..1, threshold outside 0..1, ceiling outside 0..1) are
  refused by the loop with `orch.auto.loop.options` before any step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Archive selection MUST order candidates feasibility-first through the R6-010 ranker interface: lexicographic
  feasibility (more satisfied hard checks, then fewer guard violations), then the R6-010 Chebyshev worst-shortfall
  score (as the loop's MG-761 objective computes it), then revision text for ties. It adds no ordering of its own; only
  the diversity admission step is new.
- **FR-002**: The best candidate in that order (after the guard) MUST always be kept, first.
- **FR-003**: Further candidates MUST be admitted greedily by maximal marginal relevance, score = lambda x relevance -
  (1 - lambda) x (highest similarity to a kept song), relevance = (satisfied hard checks + 1 - Chebyshev score) /
  (hard checks + 1) (both parts in 0..1, so relevance is in 0..1), and only from the highest feasibility tier not yet exhausted, so diversity never puts a
  song with fewer satisfied hard checks ahead of one with more.
- **FR-004**: A candidate MUST NOT be admitted when its similarity to any kept song is unknown or at least the threshold
  (default 0.6). Similarity is the Jaccard similarity of the all-voices transposition-invariant fingerprints (MG-687).
- **FR-005**: The archive MUST hold at most the archive size (default 4) songs; defaults are archive size 4, lambda 0.7,
  threshold 0.6, frozen before E29. Unknown similarity or recurrence values follow the R6-010 unknown policy (incomparable, never
  imputed as 0).
- **FR-006**: The recurrence guard MUST reject a candidate flagged by the loop's recurrence check, or, when a ceiling is
  set, whose exact recurrence (MG-671) is above the ceiling or unknown; rejected candidates are listed with the code
  `orch.auto.select.recurrence` and never kept or selected.
- **FR-007**: The greedy flag MUST reduce the archive to the single best candidate (archive size 1, no diversity step).
- **FR-008**: Used as the loop's selector (`archive`), the selection MUST merge the current song and the iteration's
  pool into the archive, pick the archive's best when it is a pool candidate strictly better than the current song
  under the FR-001 order (a tie is no improvement; the current song goes first among equal objectives) (else keep the current song with reason
  `not_better`, or `guard` when every pool candidate was rejected), and report the remaining archive songs as fallbacks.
- **FR-009**: Results MUST be deterministic: the same pool in any order gives the same archive.
- **FR-010**: The feature MUST work offline: no provider call, no network, 0 USD; it is part of the Qt-free core.
- **FR-012**: The selection MUST NOT read the seam metrics (E29 held-out guards, MG-758 FR-013): changing a candidate's
  recorded seam values never changes the archive (red-team M3, reversible lead decision 2026-12-06).
- **FR-011**: The admission step reuses the MMR idea of the GUI variant ranking (MG-506); that ranking and the default greedy selection of the loop MUST stay unchanged.

### Key Entities

- **Archive**: up to N kept candidates, best first; each entry has its revision, satisfied count and the reason it was
  admitted (`best` or `mmr`).
- **Archive report**: the kept revisions, the rejected candidates with codes (`orch.auto.select.recurrence`,
  `near_duplicate`, `similarity_unknown`, `archive_full`, `duplicate_revision`), and the pairwise similarities of the kept songs.
- **Archive settings**: archive size, lambda, threshold, optional recurrence ceiling, greedy flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every constructed pool, 100% of archives contain the best feasible candidate in first place.
- **SC-002**: On every constructed pool, 0 pairs of kept songs have a Jaccard similarity of 0.6 or more, and 0 planted
  near-identical copies are kept.
- **SC-003**: The planted looping exploit is kept or selected 0 times, across all pools and the selection call.
- **SC-004**: The greedy flag gives an archive of exactly 1 song on every pool.
- **SC-005**: Shuffled pools give identical archives in 100% of tries.
- **SC-006**: The two named tests `core.r6_auto_select_archive` and `core.r6_auto_select_guard` pass offline at 0 USD.

## Assumptions

- Candidate pools come from the frozen R6-004 songs (tests/fixtures/r6/main) with planted near-identical and looping
  candidates; no recorded LLM data is used.
- The loop currently offers one repair candidate per iteration, so the archive accumulates across iterations; a
  future multi-candidate repair step uses the same interface.
- Unknown values follow the R6-010 policy: incomparable, never imputed as 0.
- The experiment E29 itself is out of scope; this feature provides the flag it compares.
