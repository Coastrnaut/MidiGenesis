# Research: MG-471 Provenance badges

Sources S845 (new), S842, S624 (reused); notes in docs/round3/research/mg-471-provenance-badges.md.

## R1 Kinds

- Decision: person, Claude, Qwen, local model (trained models), algorithmic (native engine), mock, replay, unknown
  provider, system.
- Rationale: S845 separates human-made, algorithmic (non-trained) and trained-model content and records the AI system
  and its version separately; scripted mocks and replays have no IPTC term, so they get explicit kinds.
- Alternatives: one "AI" badge (hides the algorithmic/model split).

## R2 Precedence

- Decision: replay > mock > algorithmic (offline profile, no audit rows) > provider kinds; conflicting provider kinds ->
  unknown provider. A mock flag anywhere (candidate or a linked row) downgrades to mock.
- Rationale: constitution V; S842 warns explanations can raise over-reliance - never upgrade.

## R3 Reuse

- Decision: extend MG-455 `ProposalDetail` with the structured linked audit rows (it already gathers them for text);
  badges derive from the detail. S624 (PROV-DM: entities attributed to agents through recorded activities) supports
  deriving attribution from the recorded generation activity (audit row), not from configuration.
