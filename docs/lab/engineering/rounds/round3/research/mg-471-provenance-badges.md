# Research notes: MG-471 Provenance badges

Sources: S845 (new); S842, S624 (reused) (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S845 IPTC Photo Metadata User Guide (Applying Metadata to AI-generated Images; Guidance for using Digital Source Type) | Separate human-made, purely algorithmic and trained-model content; record the AI system and its version in their own fields | Badges distinguish person, native algorithms and trained models (Claude, Qwen, other local model) and show model and version as recorded; mocks and replays get their own kinds | One "AI" badge; naming the provider from its endpoint | `core.agentviz_provenance_badges` |
| S842 Microsoft HAX Guideline 11 (local explanations; present properties of outputs) | Explain individual outputs by their properties; explanations can raise over-reliance | A badge states how a result was produced as recorded and never upgrades a mock or replay to a model | Badge from configuration (profile) instead of the recorded exchange | `core.agentviz_provenance_badges` (mock/replay/mixed rows) |
| S624 W3C PROV-DM (entities, activities, agents; attribution through generation) | Attribution follows from the recorded activity that generated an entity | The badge comes from the audit rows linked to the result (the generating exchange), reused from the MG-455 detail | Re-deriving from settings | `core.agentviz_provenance_badges` (detail keeps the linked rows) |

Design notes (project decisions):

- Precedence never upgrades: replay > mock > algorithmic > provider kinds; mixed provider kinds -> unknown provider.
- "Qwen" only from a recorded model label containing "qwen" on a local-compatible row (owner's tested local model).
- The MG-455 proposal detail keeps its linked audit rows as records (`auditRecords`), so the badge reuses one lookup.

## Limits

- A badge cannot prove which model a provider really served; it shows what was recorded.
- Version splitting is a labelling convenience (date or "@"/":" suffix), not a version registry.
- The badge label widget is not docked in the Studio 2.0 shell yet; task cards show the badge text.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The tests show the behaviour exists, not that it is
usable or musically good.
