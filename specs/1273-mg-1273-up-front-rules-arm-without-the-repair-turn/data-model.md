# Data model: MG-1273

Run plan `mg.plan.rule_arms/1`: schema, provider_calls (0), rule_text_sha256, rule_text_identical (bool), rule_lines
(int), arms: [{arm: "repair", max_repair_turns: 1, rules_in: "repair_turn", first_request_sha256,
baseline_first_request_sha256}, {arm: "upfront", max_repair_turns: 0, rules_in: "first_request", first_request_sha256}].

Arm outcome: arm, sends, repair_turns, accepted (bool), refused_code ("" or orch.rule_arms.not_mock).
