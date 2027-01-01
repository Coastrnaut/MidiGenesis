# Contract: Surfaces section (backlog.r8_287.ac02)

Document: docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md

```
## Surfaces

| Surface | Name and where it opens | Scripts or reason |
|---|---|---|
| `dock:<id>` | <name: place> | NR6, HC4, AX1 |
| `dialog:<id>` | <name: place> | out of scope: <one line> |
```

Check (`mg_repo_check accessibility-review`; "## Surfaces" is added to kSections):
- every catalogue item of kind page, dock, panel or dialog appears once;
- every id in the table exists in the catalogue;
- each named script is a `### NRn`, `### HCn` or `### AXn` heading;
- each surface not covered by NR1..NR5 or HC1..HC3 has an NR, an HC and an AX script, or a reason;
- AX scripts say the scanner is the owner's own install and contain no URL;
- statuses stay pending (existing rule).
New self-test cases: surface missing; unknown id; new surface without an AX script; empty reason; Surfaces section removed (the MG-540 state).
CTest: `backlog.r8_287.ac02` runs `mg_repo_check accessibility-review` with PASS_REGULAR_EXPRESSION "accessibility review: OK". Planted fault: the self-test case "Surfaces section removed" must be refused (`governance.accessibility_review_negative`).
