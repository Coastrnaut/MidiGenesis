# Data model: MG-834 (R6-258)

## ProposalAuthor (orchestration, Qt-free; on SessionProposal)

| Field | Type | Meaning |
|-------|------|---------|
| kind | `offline_engine` \| `provider` \| `person` | who produced the proposal's content |
| provider | string | provider name of the role step (provider kind only) |
| model | string | model label reported by the role step ("" = not reported; the session model is used) |
| mock | bool | the provider is a scripted mock (protocol test, not a real model) |

`label()`: "offline engine" | "person" | "<provider> <model>" (model "unreported" when empty).
JSON in the coordinator's `toJson()` proposal object: `"author": {"kind", "provider", "model", "mock", "label"}` (new key;
earlier keys unchanged).

Rules: lead composer plan -> provider iff its provenance used the provider (source model or mock, no fallback reason);
tool-loop propose-tool proposals -> provider; every other role proposal -> offline engine; `submit` -> person unless the
caller passes an author.

## Recorded approval provider (ws::ProviderRef on the approved version)

| Author kind | profile | model |
|-------------|---------|-------|
| offline engine | `offline` | `offline-engine` |
| person | none recorded | none |
| provider | the session's provider profile (e.g. `claude`, `local-compatible`, `mock`) | author model, else session model |

## PromotionSummary (orchestration, Qt-free; optional out-parameter of promoteDraft)

| Field | Type | Meaning |
|-------|------|---------|
| fastForward | bool | main had not moved since the merge base; draft content taken exactly |
| taken | size | items taken from the draft (`StagedMerge::applied`), 0 for fast forward |
| droppedLocked | size | draft note changes not taken because locked on main |
| baseRevision | RevisionId | merge base (common ancestor) |

## FullSongReport additions (mg.fullsong.report/1, additive)

| JSON key | Type | Meaning |
|----------|------|---------|
| `critique_detail` | string | stop detail of the critique loop ("" when rounds = 0) |
| `rounds_run` | int | critique rounds evaluated (kept or rolled back) |
