# Research: MG-216 Independent critic

## Decision 1: Findings are metric localizations, nothing more

- **Decision**: every finding is an MG-272 flagged slice of a registered metric; no new measure, no aggregate quality
  score.
- **Rationale**: the registry already documents formulas, units, confidence rules, unknown conditions and register
  sources per family (S001, S002, S003, S004, S006, S007, S009, S010, S018, S020, S023, S035, S036 as mapped for
  MG-216); localization supplies bars, tracks, typical values and supporting notes. A critic that only reports
  measurements cannot overclaim.
- **Alternatives**: rule-based "mistake" detectors (the theorist and specialists already provide them, and the critic
  must be independent of those roles); a model critic (optional commentary only, never the source of findings).

## Decision 2: Independence by construction

- **Decision**: the critic's input type holds only the score, the intent constraints and explicit context; the
  snapshot itself is never passed.
- **Rationale**: an independent reviewer should judge the result, not its authors' explanations; the type makes this
  checkable and testable (same score -> same critique regardless of history).

## Decision 3: No listening claims

- **Decision**: texts are generated from numbers; a listening-claim detector guards every output and provider
  commentary; the basis line states that no audio was rendered or heard.
- **Rationale**: acceptance "no claim of hearing audio"; MG-269 audio descriptors exist but describe renders, not the
  critic's score review.

## Decision 4: Interoperability

- **Decision**: `toCritique` emits the MG-281 v1 critique so MG-217 and critic-guided search can consume it.
