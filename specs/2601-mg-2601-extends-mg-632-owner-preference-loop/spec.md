# Feature Specification: Owner preference loop: takes bound to order positions and a learned taste model (MG-2601)

**Feature Branch**: `feat/r7-g135-roles`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Extends the passed MG-632 owner preference loop. AC1: uncertainty shown in the candidate chooser. AC2: takes
bound to order-file positions. AC3: a learned taste model applied to new candidates.

## Terms

- **Take**: one listening variant of an MG-632 package (its variant id).
- **Order file**: a factory order (schema `mg.factory.order/1`) listing positions, each with a 1-based `position`, a
  `run` name and a `cell` number.
- **Binding**: a take paired with one position of the order file.
- **Ranked take**: a take with its MG-632 Bradley-Terry strength, standard error, comparison count and preferred-over-
  average value.
- **Uncertainty interval**: strength +/- 1.96 standard errors for a ranked take; for a prediction, the 95% prediction
  interval of the predicted strength.
- **Feature vector**: a fixed, named list of numbers describing a candidate (for example metric values); every take and
  every new candidate uses the same names in the same order.
- **Taste model**: a linear model learned from the ranked takes that predicts a strength from a feature vector.

## Clarifications

### Session 2026-12-22

- Q: How is the 95% prediction interval computed? → A: predicted strength +/- 1.96 x sqrt(s^2 + x' C x), where s is the
  residual spread (residual sum of squares over takes used - features - 1) and C = s^2 (X'X + I)^-1 on the standardized
  features with intercept unpenalized.
- Q: On what scale is the planted taste compared with predictions? → A: MG-632 strengths are centred (mean 0 over the
  compared takes), so planted strengths are centred by the same mean over the rated takes before comparison; coverage
  must reach at least 70% of new candidates on the fixture.
- Q: How are bindings given? → A: as a list of {take, position} pairs (JSON `bindings` array), in any order; position
  refers to the order file's `position` field, never to a list index.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bind takes to order positions (Priority: P1)

The owner ranked a listening package made from factory takes. Each take came from one position of the factory's order
file. The owner wants the ranking to name the position, run and cell of each take, so a preference can be traced to the
exact take that produced it.

**Independent Test**: a package of 6 takes, an order file of 8 positions and bindings for all 6; the bound ranking names
each take's declared position, run and cell.

**Acceptance Scenarios**:

1. **Given** bindings for every take to distinct positions, **When** the ranking is bound, **Then** every ranked take
   carries the declared position, run and cell, and its strength, standard error and weight equal the MG-632 ranking.
2. **Given** bindings listed in a different order from the package's variants, **When** bound, **Then** each take still
   carries its own declared position, never the position at its list index.
3. **Given** a binding to a position the order file does not list, **Then** the binding is refused (`pref.bind.position`).
4. **Given** two takes bound to the same position, **Then** refused (`pref.bind.position`, naming the position).
5. **Given** a binding for an unknown take, a take bound twice, or a take without a binding, **Then** refused
   (`pref.bind.take`).
6. **Given** a malformed order file (wrong schema, missing fields, duplicate positions), **Then** refused
   (`pref.bind.order`).
7. **Given** no bindings at all, **Then** the MG-632 ranking and its JSON are unchanged.

### User Story 2 - Learned taste applied to new candidates (Priority: P1)

The owner wants the preferences already given to rank new, unheard candidates, so the chooser can put the likely
favourites first, while making clear these are predictions and not listening.

**Independent Test**: a synthetic-test sheet sampled from a planted true taste (strength = a known linear function of
two features); the model learned from it orders new candidates in the same order as the planted taste.

**Acceptance Scenarios**:

1. **Given** a ranked sheet and a feature vector per compared take, **When** the model is learned, **Then** it records
   the feature names, their means and spreads, one weight per feature, the residual spread and the number of takes used.
2. **Given** new candidates with feature vectors, **When** predicted, **Then** each gets a predicted strength, a 95%
   prediction interval of positive width and a preferred-over-average value, sorted by predicted strength (ties by id).
3. **Given** a planted taste, **Then** the predicted order of new candidates agrees with the planted order (Spearman at
   least 0.8 on the fixture) and the centred planted strength lies inside the interval for at least 70% of them.
4. **Given** a sheet with synthetic-test provenance, **Then** every prediction is labelled predicted from synthetic-test
   ratings; with owner-run provenance it is labelled predicted from owner-run ratings; in neither case does it count as
   owner listening.
5. **Given** a take without a feature vector, a candidate missing a feature, an extra or differently named feature, or a
   non-finite value, **Then** refused (`pref.taste.features`).
6. **Given** fewer compared takes than features + 2, or an MG-632 fit that is not sufficient, **Then** refused
   (`pref.taste.insufficient`).

### User Story 3 - Uncertainty for the chooser (Priority: P2)

The candidate chooser shows how sure each ranking is. This feature supplies the data: each ranked take and each
prediction carries its uncertainty interval, low and high, in its JSON and text. Drawing it in the studio's chooser
window is a separate split for the studio window slot.

**Acceptance Scenarios**:

1. **Given** a bound ranking or a prediction list, **Then** every entry has `low` and `high` with low <= value <= high
   and low < high.
2. **Given** a take that was never compared, **Then** it has no interval and is listed as not compared.

### User Story 4 - Planted faults are caught (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the check program's oracles, **When** run against five planted behaviours (bindings taken by list order
   instead of the declared position, a reused position accepted, a model that ignores the features, a sign-flipped model,
   zero-width prediction intervals), **Then** each is reported as caught and the program fails if any passes.

### Edge Cases

- A perfect fit (residual spread 0): the interval uses the mean MG-632 standard error of the compared takes as the
  residual spread, so no interval has zero width.
- One feature only: allowed; the model is a single weight.
- A feature with zero spread across the takes: refused (`pref.taste.features`, naming it), since it cannot be learned.
- A candidate equal to a rated take: it is predicted like any other candidate; its listening rank is not changed.
- An order file with more positions than takes: allowed; unbound positions are listed as unbound.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Bindings pair every take of the package with exactly one position of a valid order file; refusals as in
  US1-3..6.
- **FR-002**: A bound ranking (schema `mg.listening.bound_rank/1`) carries per take the MG-632 values plus position, run,
  cell, low and high; it lists unbound positions.
- **FR-003**: Without bindings, the MG-632 ranking and its JSON are unchanged.
- **FR-004**: The taste model is a ridge regression (penalty 1.0 on standardized features) of the MG-632 strengths of
  compared takes on their standardized feature vectors.
- **FR-005**: Predictions (schema `mg.taste.predictions/1`) give predicted strength, low, high (95% prediction
  interval, formula in Clarifications), preferred-over-average, sorted by predicted
  strength then id.
- **FR-006**: Predictions are labelled with the source provenance, never count as owner listening, and write nothing.
- **FR-007**: Refusals: `pref.taste.features`, `pref.taste.insufficient` as in US2-5..6.
- **FR-008**: A Qt-free check program with an independent oracle and the five planted behaviours of US4; synthetic-test
  sheets only, no provider and no files written.

### Key Entities

- **TakeBinding**: take id, position.
- **BoundRanking**: package id, provenance, entries (MG-632 weight, position, run, cell, low, high), unbound positions.
- **TasteModel**: feature names, means, spreads, weights, intercept, residual spread, takes used, provenance.
- **TastePrediction**: candidate id, predicted strength, low, high, preferred-over-average.

## Success Criteria *(mandatory)*

- **SC-001**: On the fixture every take names its declared position, run and cell, including with bindings listed out of
  order.
- **SC-002**: Every refusal of US1 and US2 is produced with its code on its fixture.
- **SC-003**: On the planted taste, the predicted order agrees with the planted order (Spearman at least 0.8) and at
  least 80% of planted strengths fall inside their intervals.
- **SC-004**: All five planted behaviours are caught.

## Assumptions

- Feature vectors are supplied by the caller (for example from metric values); choosing which metrics is not part of this
  feature.
- The studio chooser display, and CLI or MCP commands for binding and prediction, are later splits; this feature is the
  Qt-free core.
- The MG-632 fit options (ridge, minimum comparisons) are reused unchanged.
