# Converge MG-4430
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

Paths are under `src/` unless named otherwise. Every test named below is registered with the label `tier_gate` and Passed in
`.autonomy/evidence/MG-1807/20261224T082002Z/test-product.log`; none is in the gate's skip list. `ac..` = `backlog.mg4430.<name>`;
`qt` = `test_mg4430_limit_keeps_connection`; `settings` = `test_provider_settings`.
Entry points: studio AI settings page (local connection), Models panel, provider parameters Apply, and every local request through the
provider factory (which reads the stored settings).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | every settings save → `qt/providersettings.cpp:196` `saveProviderSettings` → :219-221 `withinRanges` (no fit check) | `ac limit_keeps_values`, `settings`, `qt` (tier_gate, Passed) | - | - |
| FR-002 | `qt/providersettings.cpp:160` `loadProviderSettings` → :182-189 (each value by its own range, no fit check) | `ac limit_keeps_values`, `settings` (tier_gate, Passed) | - | - |
| FR-003 | `qt/providersettings.cpp:145-149` (`withinRanges`: one value outside its range → 0), :183-184 | `settings` (tier_gate, Passed) | - | - |
| FR-004 | local request → connection config `qt/providersettings.cpp:341-347` (`contextTokens` carried) → `qt/llm.cpp:685-689` refusal before send | `settings`, `qt` (tier_gate, Passed) | "... exceeds the configured context length (N); nothing was sent" (`settings`) | - |
| FR-005 | Models panel refresh `gui/panels.cpp:1150-1154` → `qt/providersettings.cpp:151-158` `localLimitProblem` (only local, known context, limit ≥ context, no other gate reason) | `ac panel_names_both` (tier_gate, Passed) | "The output limit (N tokens) does not fit the local model's context length (M). A request that needs more than the context length is not sent. Set a lower limit here, or a larger context length in AI settings." (`ac panel_names_both`) | - |
| FR-006 | AI settings Save `gui/ai_settings_page.cpp:364` → `qt/ai_account.cpp:79-95` (fit checked only when the context length changed, :88-89) | `ac other_fields_saved` (tier_gate, Passed) | - | - |
| FR-007 | provider parameters Apply → `qt/provider_parameters.cpp:118-128` (limit lowered only when this Apply changed the context length) | `ac apply_keeps_limit` (tier_gate, Passed) | - | - |
| FR-008 | keys, ranges and defaults unchanged (`qt/providersettings.cpp:172-189`, :196-221) | `backlog.mg_4318.*` (26 tests, tier_gate, all Passed) | - | - |
| FR-009 | `docs/guides/ai-composer.md:1076-1080` (local model, step 4) | docs checks (CI); reader | "When it is stored as large as the context length or larger, also from another window or program, the values of the local model stay as you set them, and the status line of the Models panel names both numbers and what to change." (reader) | - |
| SC-001 | as FR-001, FR-002 | `ac limit_keeps_values` (tier_gate, Passed) | - | - |
| SC-002 | as FR-004 | `settings`, `qt` (tier_gate, Passed) | as FR-004 | - |
| SC-003 | as FR-005 | `ac panel_names_both` (tier_gate, Passed) | as FR-005 | - |
| SC-004 | as FR-008 | `backlog.mg_4318.*` (tier_gate, Passed) | - | - |
| SC-005 | 6 planted faults of quickstart.md, each naming its test | the tests above (tier_gate, Passed on the real code) | - | - |

## Gaps
None
