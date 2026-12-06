# Local preference modeling (MG-283)

Qt-free API: `include/midigenesis/analysis/preference.h` (namespace `mg::pref`). Tests:
`tests/unit/test_preference_model.cpp`. The MG-093 listening sessions and the MG-094 `PreferenceModel` are unchanged.

## What it does

- **Local store** of pairwise comparisons: two item ids, an outcome (first preferred, tie, second preferred), an
  optional genre and a provenance: `user` (choices made on this machine, for example imported from a local blind
  A/B session with `importListeningSession`) or `synthetic` (labelled test fixtures).
- **Genre preferences**: ratings from -2 (avoid) to +2 (prefer); 0 removes a rating.
- **Regularized Bradley-Terry ranking** (`fitBradleyTerry`): P(i preferred over j) = sigma(s_i - s_j) (Bradley &
  Terry 1952, register S039). Ties count half a win each way. The log-strengths s carry an L2 penalty
  (default 0.1), so the fit is unique and finite even when one item always wins; Newton steps on the penalized
  log-likelihood; strengths are centred (mean 0). Standard errors come from the inverse penalized information
  matrix; `low`/`high` = strength -/+ 1.96 SE are approximate ranges, not guaranteed confidence intervals.
  Fits can be restricted to one genre's comparisons.
- **Candidate ranking** (`rankCandidates`): score = strength + weight x genre rating (default weight 0.25).
  Unknown candidates get strength 0. The ranking is marked provisional unless the fit is sufficient.
- **Reset and export**: `reset()` forgets everything, `resetGenre(g)` forgets one genre's comparisons and rating;
  `exportJson()` / `importJson()` (schema `midigenesis.preferences` v1) and atomic `saveLocal(path)` /
  `loadLocal(path)`.

## Honesty and privacy

- **Sufficiency** is always reported: `none` (no comparisons), `insufficient` (fewer than 20 comparisons, a
  disconnected comparison graph, an item with fewer than 2 comparisons, or no convergence; reasons listed) or
  `sufficient`.
- **Data label**: `no data`, `local user comparisons`, `synthetic fixture only (not a human preference)` or
  `mixed user and synthetic comparisons (not a pure human preference)`. A fit without user comparisons is never
  a learned human preference.
- **No human preference data exist in this repository.** All test data are synthetic and labelled; the A/B bridge
  test records choices only to exercise the import path and nothing is persisted or reported as a result.
- **No remote upload**: the module is part of the network-free core, exports carry `"upload": "never"` and only
  the documented keys, and files are written only to the local path the caller chooses.

## Verification fixtures

- Two items, 3 wins to 1, negligible penalty: strength difference ln 3 (closed form) within 0.001.
- 8 items with known strengths, 3 000 synthetic comparisons (seed 283): fitted order equals the true order
  (Kendall tau 1.0; the test requires >= 0.9).
- Penalty 1.0 shrinks the separation-only difference below the penalty-0.01 value; both are finite.

## Errors

`pref.bad_options`, `pref.bad_comparison`, `pref.too_large` (more than 300 items per fit or 100 000 comparisons),
`pref.bad_genre`, `pref.bad_store`.
