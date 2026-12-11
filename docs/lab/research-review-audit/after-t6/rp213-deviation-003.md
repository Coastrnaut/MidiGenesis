# RP-213 deviation 003 (2026-12-10, before any case ran)

Source: the non-writer check check-deviations-002.md, item R-2. Written by the research lead.

- **R-2 (E1): fixed.**
  - One definition of "differs" applies to controls and cases alike. A component differs when its value moves by more than 1e-9, or when its status changes between known and unknown.
  - In a control, a status change counts as flagged, as note 002 says.
  - In a case, a status change is a violation, reported in its own column "status changed". It is never merged into the value violations.
  - The writer's choices that the check kept stay unchanged: "became unknown counts as flagged" and the identity (no-change) control.

| Item | Severity | Disposition |
|---|---|---|
| R-2 | major | fixed |
