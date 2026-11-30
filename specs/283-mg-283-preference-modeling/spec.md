# Feature Specification: MG-283 Preference modeling

**Feature Branch**: `worktree-agent-a1d3e992cc6fb61ad` (spec directory `283-mg-283-preference-modeling`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-283 Preference modeling: Extend local A/B feedback, user genre preferences, regularized ranking and reset/export. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Synthetic preference ranking tests and no remote upload. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker.

- Q: Which comparisons count as "user" data? → A: only choices entered on this machine through a local A/B session or direct entry; imported stores keep the provenance they carry. Test code never creates user comparisons except to exercise the A/B import bridge, and no repository document reports user preference results.
- Q: What regularization default and uncertainty measure are used? → A: L2 penalty 0.1 on log-strengths (unique, finite optimum even with perfect separation); standard errors from the inverse penalized information matrix, with strength +/- 1.96 SE as an approximate range (labelled approximate, not a confidence guarantee).
- Q: How is "no remote upload" demonstrated? → A: the preference module contains no network code (core architecture check), exports carry `"upload": "never"` and only documented keys, and saving writes only to the local path the caller passes.
- Q: How does the genre bonus scale? → A: score = strength + weight x rating with default weight 0.25 on the log-strength scale; ratings are -2..2 and 0 removes the rating.
- Q: What are the size limits? → A: at most 300 items per fit (the Newton solve is cubic in items), 100 000 comparisons per store, ids up to 128 characters, genres up to 64 characters.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rank pieces from my own A/B choices (Priority: P1)

A producer listens to pairs of candidate pieces in the existing local blind A/B sessions and picks the one they
prefer (or calls a tie). Those choices, and any they enter directly, are kept on their machine. The system fits a
regularized paired-comparison ranking (Bradley-Terry) of the candidates with an uncertainty range for each,
and says plainly whether there is enough data: "none" without choices, "insufficient" with too few choices, a
disconnected set of comparisons or items compared too rarely, otherwise "sufficient". A ranking fitted only from
synthetic test data is labelled as such and never presented as a learned human preference.

**Why this priority**: It is the core of preference modeling and of the acceptance criterion.

**Independent Test**: from labelled synthetic comparisons drawn from known strengths, the fitted ranking
recovers the known order (Kendall tau >= 0.9 over 8 items and 3 000 comparisons); a two-item case matches the
closed-form answer (3 wins to 1 -> strength difference ln 3).

**Acceptance Scenarios**:

1. **Given** no comparisons, **Then** the fit reports sufficiency "none", data label "no data" and an empty ranking.
2. **Given** only synthetic comparisons, **Then** the data label says "synthetic fixture only (not a human preference)".
3. **Given** comparisons forming two unconnected groups, **Then** sufficiency is "insufficient" and the reason names the disconnected graph.
4. **Given** the same input twice, **Then** identical results.

---

### User Story 2 - Tell the system which genres I like (Priority: P2)

The producer rates genres from -2 (avoid) to +2 (prefer). Candidate rankings combine the fitted strength with a
small bonus or penalty for the candidate's genre. Comparisons can also be tagged with a genre and fitted for that
genre only.

**Acceptance Scenarios**:

1. **Given** a +2 rating for ambient and a small fitted gap favouring a techno piece, **When** ranking with genre weight 0.5, **Then** the ambient piece ranks first.
2. **Given** comparisons tagged techno and ambient with opposite preferences, **When** fitting per genre, **Then** each genre's ranking follows its own comparisons.
3. **Given** a rating outside -2..2, **Then** `pref.bad_genre`.

---

### User Story 3 - Reset and export my data, with nothing uploaded (Priority: P1)

The producer can forget everything, forget one genre, export the store to a local file and import it again.
The export states that it is never uploaded; the preference code has no network access at all.

**Acceptance Scenarios**:

1. **Given** a store, **When** exported and imported, **Then** the result is identical; unknown provenance or invalid entries are refused with `pref.bad_store`.
2. **Given** reset, **Then** no comparisons and no genre ratings remain; **given** a genre reset, **Then** only that genre's comparisons and rating are removed.
3. **Given** the export, **Then** it carries `"upload": "never"` and only the documented keys.

### Edge Cases

- Perfect separation (one item always wins): the regularized fit stays finite.
- A single tie: equal strengths.
- An item compared with itself, an outcome other than 1/0/-1, or ids longer than 128 characters: `pref.bad_comparison`.
- More than 300 items or 100 000 comparisons: `pref.too_large`.
- Invalid fit options (non-positive regularization, iterations outside 1..1000): `pref.bad_options`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A comparison MUST record two item ids, an outcome (first preferred, tie, second preferred), an optional genre and a provenance ("user" for choices entered on this machine, "synthetic" for labelled fixtures).
- **FR-002**: The store MUST import the resolved choices of an existing local A/B listening session as user comparisons.
- **FR-003**: The fit MUST maximize the Bradley-Terry log-likelihood (ties count half each way) with an L2 penalty on log-strengths, report centred strengths, approximate standard errors and 95% ranges, iterations, convergence, connectivity, comparison counts by provenance and the unpenalized log-likelihood.
- **FR-004**: Sufficiency MUST be "none" without comparisons, "insufficient" with reasons when fewer than the minimum comparisons (default 20), a disconnected comparison graph, an item with fewer than the minimum per item (default 2) or no convergence, otherwise "sufficient".
- **FR-005**: The data label MUST distinguish no data, local user comparisons, synthetic-only (not a human preference) and mixed data.
- **FR-006**: Genre ratings (-2..2) MUST be stored, listed in rating order and combined into candidate rankings as `strength + weight x rating`; a ranking is marked provisional unless the fit is sufficient. Fits MAY be restricted to one genre's comparisons.
- **FR-007**: The store MUST support full reset, per-genre reset, local export/import (versioned schema with `"upload": "never"`) and atomic local save/load.
- **FR-008**: A labelled synthetic generator MUST draw comparisons from given true strengths with a fixed seed; its output is always provenance "synthetic".
- **FR-009**: Errors: `pref.bad_options`, `pref.bad_comparison`, `pref.too_large`, `pref.bad_genre`, `pref.bad_store`.
- **FR-010**: No network code, no upload path, no GUI toolkit; the MG-094 preference model and listening sessions are unchanged.

### Key Entities

- **Comparison**, **GenrePreference**, **PreferenceStore**, **PreferenceFit** (with ItemStrength), **CandidateRanking**.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Known-order recovery with Kendall tau >= 0.9 on the 8-item synthetic fixture; the two-item closed form matches within 0.001.
- **SC-002**: 100% of fits without user comparisons carry a label stating they are not a human preference; no fit with zero comparisons reports a ranking.
- **SC-003**: Export/import round trips are identical; exports contain only documented keys and `"upload": "never"`.
- **SC-004**: Every invalid input listed in the edge cases is refused with its typed error.

## Non-Goals

- No collection of human preference data, no claim of a learned human preference, no remote sync or upload.
- No change to MG-094 metric-weight learning.

## Assumptions

- Bradley & Terry (1952), register S039, gives the paired-comparison model; the regularized Newton fit and uncertainty approximation are standard numerical practice, implemented independently.
