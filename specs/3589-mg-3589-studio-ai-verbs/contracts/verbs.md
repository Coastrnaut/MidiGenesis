# Contract: verb layer (Qt-free)

`Result<VerbRequest> buildVerbRequest(const VerbInput&)`
- `ai.verb.context_overflow` when text bytes exceed the route limit (MG-3588 FR-017).
- `ai.verb.no_chart_source` for section_edit/global_change on a song without chart text.
- `ai.verb.chart_stale` for section_edit/global_change when the chart's expanded events differ from the song's current
  events (lanes and bars named); Ask sends MGL text of the current notes instead, with a stale-chart line.
- returns a VerbQuestion instead of a request while an ambiguity or conflict is unresolved.

`Result<VerbCheck> checkVerbReply(const VerbRequest&, const Song& base, std::string_view reply)`

| Reply | Result |
|---|---|
| decline text (no chart) | `declined` |
| chart that does not read | diagnostics; Apply disabled |
| unknown occurrence or lane | `ai.verb.unknown_target` |
| context bars differ | `ai.verb.context_mismatch` |
| change outside the scope (notes, CC, bend) | `regen.outside_scope` |
| locked note or lane changed | `regen.lock_violation` |
| equal to base | `ai.verb.no_op` |
| field not permitted (global) | `ai.verb.field_not_permitted` |
| valid | candidate fields (result, scope, added, removed) for MG-3590 |

Apply: reserve → commit (base token) → confirm; stale → `candidate.stale`; failure → release. Undo restores the base
score hash.
