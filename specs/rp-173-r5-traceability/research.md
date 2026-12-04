# Research: RP-173

## R1 Feature attribution of tests
- Decision: a test file belongs to feature MG-6NN if it mentions `MG-6NN`, if tests/CMakeLists.txt has an `add_test` within 12 lines after a comment naming MG-6NN that references the file or its check target, or if the feature's tasks.md/plan.md names the path under tests/.
- Rationale: Round 5 checks cite their MG id in a header comment or CMake comment (37 MG-6NN mentions in tests/CMakeLists.txt).
- Alternatives: link-graph attribution (rejected: every core check links all of mg_core).

## R2 Citation parsing
- Decision: match `FR-NNN`, `SC-NNN` and ranges `FR-002..FR-008`, `FR-001..005`, `FR-001-003`, `FR-003/004`, `FR-001 to FR-003`; expand ranges.
- In files citing more than one Round 5 MG id, attribute a citation to the nearest preceding MG id mention (or same line).

## R3 Direct vs indirect
- Decision: direct needs an id citation with an assertion within 40 lines (or a file-header coverage list), or a distinctive term within 3 lines of an assertion in an attributed test; indirect covers citations without assertions, unasserted term hits, and asserted term hits in non-attributed tests; none otherwise.
- Limitation: term matches may overstate coverage; hand verification samples direct rows only.

## R4 Untested modules
- Decision: include-graph reachability from test files (#include of a src header, resolved by basename and by path suffix). A .cpp counts as referenced if its header is referenced. Python/CMake tests that run CLI binaries reference CLI commands by name instead.
- Alternative: link reachability (no signal).

## R5 Risk tiers
- Tier 1 keywords: determinism/seed/hash, lock, privacy/redact/credential/consent/dpapi, fallback, offline/network/provider/http/egress.
- Tier 2: persist/save/load/store/journal/checkpoint/archive/revision/ledger/migrat/schema/atomic.
- Tier 3: cli, mcp, gui, dialog, panel, export, view.
- Tier 4: other. Top items reviewed by hand.
