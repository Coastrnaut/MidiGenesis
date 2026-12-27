# Contract: brief progression and `mgl validate --brief`

Brief JSON (`midigenesis.brief/1`): optional `"progression": ["i","VI","III","VII"]` (1..64 strings, 1..16 bytes each).
`midigenesis mgl validate PLAN --brief BRIEF [--json]` adds notes:
- `mgl.sem.brief_progression_bar` (name "progression bar differs from the brief")
- `mgl.sem.brief_no_progression` (name "progression not stated")
Notes never change the exit code. MG-1966's declaration codes are unchanged.
