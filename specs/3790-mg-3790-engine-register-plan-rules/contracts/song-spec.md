# Contract: `midigenesis mgl spec`

`midigenesis mgl spec SPEC.json [--plan PLAN] [--prompt spec|plan] [--brief TEXT] [--json]`

- Without options: checks SPEC and prints its findings and the limits of its engines.
- `--plan PLAN`: also checks PLAN against SPEC.
- `--prompt spec --brief TEXT`: prints the two texts (system, user) that ask for a spec; no SPEC file is read.
- `--prompt plan`: prints the two texts that ask for the plan of SPEC; refused while SPEC has findings.
- Nothing is sent and no file is written. Exit codes: 0 no finding, 5 findings, 2 wrong use, 3 unreadable file.

Rules of a spec: `spec.format`, `spec.text` (links, paths, code), `spec.length` (total 32 to 160 bars), `spec.section_length`, `spec.loop`,
`spec.harmony` (a section type without a loop, or a chord that does not parse), `spec.engine`, `spec.register` (range of the role),
`spec.engine_limit` (register narrower or section shorter than the engine needs), `spec.energy` (chorus not above verse),
`spec.contrast` (no texture change).

Rules of a plan, in the order of the 7 plan rules: `plan.spec.follow`, `plan.spec.harmony`, `plan.spec.part`, `plan.spec.melody`,
`plan.spec.contrast`, `plan.spec.statement`, `plan.spec.text`. A plan that the validation refuses has the finding `plan.spec.invalid`
with the code of the validation.
