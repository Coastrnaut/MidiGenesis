# Data Model: AI provenance mark

## AiProvenanceMark
- `models`: sorted unique model labels ("unknown model" when an agent version has none); commas replaced by spaces.
- `roles`: sorted unique agent roles ("none recorded" in the text when only approvals carried providers).
- `appVersion`: "MidiGenesis <version>".
- `revisionToken`: the exported revision token (`w1-...`).
- `text()`: `MidiGenesis AI provenance: AI-assisted; models=<..>; roles=<..>; app=<appVersion>; revision=<token>`.

## Derivation result
- `std::optional<AiProvenanceMark>`: empty when no model-written version exists (reason reported by the CLI:
  `no_model_written_version`).
