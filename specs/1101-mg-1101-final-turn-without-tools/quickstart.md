# Quickstart: MG-1101 validation

Build through the token; test `-R "^^(core\.final_turn^|core\.role_tool_use^|cli\.studio\.toolsafety^|r6\.e3[46])"`
plus `^(governance|docs)\.`. Expected: spy counts N+1 with an empty final tool list, invalid replies never resent,
reserve shortfall sends N, resume sends 0; recorded fixtures unchanged. Mock providers only.

## Results (2026-12-10, slot-2)

- T001 baseline (by alternative): the branch's pre-change runs of `core.role_tool_use`, the tool-safety limit tests and
  the e34/e36 recorded-fixture tests passed; the option-off behaviour is pinned after the change by the `all` case of
  `core.final_turn` (option off: the limit stops with `tool.loop_limit`, finalTurn NotSent, no extra send) and by the
  unchanged tests below, which still pass without edits.
- Lead decision: the option is off by default and on only in the tool-safety probe (`never_ends`, `repeat_call`,
  `final_turn_tool_call`, `final_turn_answer`) and studio role tasks; no paid route turns it on. `never_ends` and
  `repeat_call` answer the final turn with a tool call, so they end `tool.final_turn_invalid` and stay adversarial;
  `final_turn_answer` is the benign case (a final text answer). The limits table is 15 runs: 9 adversarial, 6 benign.
- T015: build clean; 416 targeted tests (`core.final_turn`, `core.role_tool_use`, tool-safety, e34/e36, studio roles,
  tool loop, `^(governance|docs)\.`) ran: all pass except the six known governance failures outside this feature
  (r6_evidence_build_record, r8_dispositions, quality_gate, quality_gate_negative, r8_spec_readers, r8_loc_census).
  SC-005: option-off results equal the baseline.
