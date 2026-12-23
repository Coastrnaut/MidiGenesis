# Converge: MG-4342 the pages and texts say what is true

Read at 61dfbbc215, stage 1. **Nothing is built and no test has run**: the files pass the compiler's syntax check, one by one. So no row says "passed";
a row says where the code and the test that will show it are, or names the gap. The patches of the planted faults are
`C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-*.patch` (MG-4303, contracts/route-tests.md).

| Item | Code | Test | State |
|---|---|---|---|
| FR-001, US1/AC1, US1/AC2, SC-001 | docs/guides/privacy-security.md ("Private parts"), docs/guides/ai-composer.md, docs/mcp/README.md, docs/cli/README.md, docs/architecture/threat-register.json (T32) | `private.docs` | in the code; not run; the same sentences were compared by a script without a build, none missing |
| FR-002, US1/AC3 | src/ai/consent/privacy_summary.cpp:72, src/mcp/protocol/server.cpp:61 | `private.docs`; the privacy summary and MCP text tests | in the code; not run |
| FR-003 | include/midigenesis/ai/context_scope.h:6, include/midigenesis/ai/excluded_bars.h:3, include/midigenesis/ai/bar_diff_request.h:5 | `private.docs` | in the code; not run |
| FR-004, SC-003 | tests/core_standalone/private_docs_check.cpp, patch `docs-old-sentence` | `private.docs` | written; not applied to a build |
| SC-002 | the sentences of the pages | the tests of MG-4303 and MG-4338 to MG-4341, or a plain limit | in the code; not run |

## Gaps

- None beyond the build. The threat model page is generated from the register after the build.
