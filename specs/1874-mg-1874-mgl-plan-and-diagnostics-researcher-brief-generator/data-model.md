# Data model: MG-1874

- Choice: name (plan|tempo|tonic|mode|character), digest (hex sha256), index (0-based), value (string).
- mg.brief.generate/1: schema, grammar_sha256, k, choices[5], fields (text).
- mg.brief.check/1: schema, pass (bool), failed (rule ids in order V1..V8), applied, not_applicable, reading_checks_not_run.
