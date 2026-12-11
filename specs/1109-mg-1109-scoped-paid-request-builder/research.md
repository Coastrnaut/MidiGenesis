# Research: MG-1109

R1. Builder location. Decision: pure builder in mg_core (`src/evolution/scoped_request.*`), operations in
`tools/evidence/kit/ops/scoped/`. Rationale: hashing and goldens test without any provider or workspace; Qt-free
rule holds; matches design-gap-routes 2.3. Alternative: all in tools/evidence (rejected: the builder would not be
reachable from `mg_real_run` without linking the evidence tool).

R2. Repair text reuse. Decision: the bench compile-error text (comparative_benchmark.cpp:602-604) is a constant in
the builder; a test reads the bench source and asserts the literal pieces are byte-equal. Rationale: FR-011 (no
bench diff). Alternative: refactor into a shared function (rejected: changes the bench file).

R3. `extractMgl()` reuse. Decision: call the public declaration (comparative_benchmark.h:164) read-only.

R4. Canonical JSON. Decision: the mg_core JSON writer with sorted keys, compact, LF; the same canonical form as
MG-1042/MG-1044 hashing. Blanking replaces each slot value (strings, and for `hints` the values only) by "".

R5. Scope payload. Decision: `instructionPayload(song, instruction, base_sha256)` on the locked base, built once per
brief; its bytes are stored with the request. Rationale: design-gap-routes 2.1 version-label rule.

R6. Lock-free copy. Decision: a recorded workspace operation `kit.scoped.copy_unlocked` creating a cell-local
branch with an empty lock table; the branch is tagged `ablation` and excluded from candidate lists and promotion.
Rationale: 4.3 rule; no product lock rule changes.

R7. Refusal code. Decision: copy `Result::error().code` of the plan path verbatim into `refusal_code`; never call
through MCP (authoring_tools.cpp renames to `mcp.compile.locked`). Rationale: T4.

R8. Model, effort, size. Decision: from the MG-1079 study profile; refuse mismatches and `request_too_large` before
send (spec Clarifications).
