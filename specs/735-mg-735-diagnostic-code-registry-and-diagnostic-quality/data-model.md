# Data model: MG-735

- **DiagnosticCodeInfo**: code (unique), stage (one of the 18 stages in plan.md), severity (error | warning | note),
  hint (always | sometimes | never), rule (production name or rule family), templ (message template, `{x}` for
  variable parts), unreachable (empty or reason; prefix `dead:` when no emitter exists).
- **DiagnosticSeed**: code, kind (plan | jsonschema | migrate | format | tx | midi), templ (text with `[[...]]` span and
  `{v}`), values (variant values), pointer (JSON kinds: offending pointer with `{v}` allowed), offending (optional
  explicit offending text when it differs from the span text).
- **CensusRow**: code, stage, severity, seeded, reached, q[4] hits, q[4] scored, malformed count.
- **CensusReport**: rows, per-stage rows, warning/note rows, unreachable list, unreached list, hint disagreements,
  malformed seeds; `markdown()` and `json()` deterministic.
