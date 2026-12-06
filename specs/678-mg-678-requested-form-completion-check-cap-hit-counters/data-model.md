# Data model (MG-678)

- CapHitCount {hits, refused, approved}, keyed by call class (string, `unlabelled` default) then dimension name (requests | input_tokens | output_tokens | total_tokens | cost | duration).
- PlanShareLine {dimension, limit, used, remaining, share, plan, over}; PlanPrecheck {roles >= 1, calls, lines}.
- RequestedForm {status complete | incomplete | not_checked, stop_reason, fields[{field sections | length | tempo, status delivered | missing | not_stated, requested, delivered}]}.
