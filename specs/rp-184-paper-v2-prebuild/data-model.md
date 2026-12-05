# Data model: RP-184

- **Reason** (80): id `Cnn-Rk`; direct, counted (round 2 table); conceded (bool); design_property (bool); reason grade
  A-D; claim grade now; family entries; listing entries; class `family` (16), `listing-only` (49), `unmapped` (15).
- **Claim** (20): id; cap (none, B, C); rests_on_design (bool); grade now; grade by rule = worst reason grade, capped.
- **Entry** (42): id; title; weight; family (reason or none); moves (equals family for all 42); listed reasons;
  support predicate; methods; fallback; optional arm (bool); frozen support/null/contrary texts; registered sha256.
- **Outcome record** (filled after R6-090): entry; outcome (support, null, contrary, not_estimable, not_run); raw p;
  Holm-adjusted p; predicate on adjusted p (bool); claim-table status; fallback used (bool); E39 label (robust, mixed,
  fragile, none); E26 reproduced (bool).
- **Reason state** (computed): links added (direct, indirect), conceded flag, fallen flag, narrowing applied flag ->
  reason grade by rule.
- **Placeholder**: token; schema root; field path; producing entry or feature; section used in.
- **Deviation**: date; rule id; reason; grade by rule; grade used; approver (research lead).

State transitions of a reason: `current` -> (apply each mapped entry's effect) -> `state` -> grade by rule. A reason
with no mapped entry stays `current` ("unmoved by Round 6").
