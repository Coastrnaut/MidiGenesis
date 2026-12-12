# Research: MG-1117

## R1 Target
- Decision: pinned literature records, not the merged outline.
- Rationale: the outline (`assertionoutline.md`, e.g. `### C15-R1`) has citation keys and shortened findings; the check compares `work_key`, full quote and locator.
- Alternatives: parse the outline (rejected: loses strictness, would change results).

## R2 Delivery of pinned bytes
- Decision: byte-unchanged fixture copies plus `pins.json`.
- Rationale: no git at run time, works in shallow CI clones; tests/ inputs are out of the docs count.
- Alternatives: `git show` at run time (rejected: shallow clones, process dependency in repo_check).
