# Outside converge: MG-4342

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (2)

Entry points: the public pages (docs/guides/privacy-security.md, docs/guides/ai-composer.md, docs/mcp/README.md, docs/cli/README.md,
docs/architecture/threat-register.json). Program texts: Tools > Settings... > AI settings (src/gui/settings_window.cpp:331) -> "What is sent and
to whom" src/gui/ai_settings_page.cpp:445 -> `describeWhatIsSent` src/ai/consent/privacy_summary.cpp:76-77 (line `private_parts`); consent
question of the Claude API and model servers: src/gui/consentdialog.cpp:25 -> `describeConsentRequest` src/qt/consent.cpp:41; consent of the
`studio api` route: src/gui/api_verb_transport.cpp:47 -> `consentText` src/ai/api_verb_route.cpp:109-111; MCP server introduction
src/mcp/protocol/server.cpp:50-62 (answer of `initialize`, :279, :288).
Tests: `private.docs` (tests/private_marks.cmake:71-74; tests/core_standalone/private_docs_check.cpp; labels private,tier_gate; Passed);
`test_consent_dialog` (tier_gate; Passed; tests/gui/test_consent_dialog.cpp:90 `kLimits`); `test_api_verb_route` (tier_gate; Passed;
tests/gui/test_api_verb_route.cpp:348); `core.privacy_summary` (tests/orchestration/CMakeLists.txt:118; tier_gate; Passed).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 privacy guide states stage 1 and the limits; other pages link; threat register names the gate; no stage 2 | n/a (doc only): the five pages above | private.docs: required sentences per page (13 on the privacy guide, incl. "It does not encrypt the file.", "has no place for a mark", "an export can open everything"); threat register "A song with any private mark is refused on every AI route"; forbidden stage-2 sentences on every page of docs/guides, docs/mcp, docs/cli, docs/architecture, README.md, docs/README.md; private,tier_gate; Passed | the page sentences; yes | no |
| FR-002 program texts say the same; "private part" only for marks; consent sentence | settings: privacy_summary.cpp:76; consent: consent.cpp:41, api_verb_route.cpp:111; MCP introduction server.cpp:50-62 says nothing about private marks | private.docs (summary line "refused as a whole", one line per provider); test_consent_dialog (`kLimits` holds "A song with a part marked private is never sent."); test_api_verb_route :348; Passed. No test for the rule that e-mail addresses, paths and keys are not called "private part" | "A song with a part marked private is never sent."; yes. "Not sent: a song in which a part is marked private. AI work on such a song is refused as a whole, also with a model on this computer."; yes | yes: the server introduction (plan touch-point "introduction of both servers", T003) has no words on private marks; the change waits as C:/GIT/MidiGenesis-tmp/spec-handover/MG-4342-server-intro.patch, not in fc642405e1 |
| FR-002a no AI-settings text says nothing leaves while an uncovered route can send | privacy_summary.cpp for Offline/Mock (shown by ai_settings_page.cpp:445) | core.privacy_summary :41-47: "Nothing is sent to an AI provider: " with "does not cover Claude Code", and no "nothing leaves this computer" for Offline; tier_gate; Passed | "does not cover Claude Code"; yes | no |
| FR-003 unused library parts not named as protection; their headers say so | n/a (doc/code comment): include/midigenesis/ai/context_scope.h:15, excluded_bars.h:9, bar_diff_request.h:9 | private.docs: each header names `ai/private_gate.h`; forbidden "privateRegionsNeverShared", "private tracks and regions are never shared" on every public page; Passed | - | no |
| FR-004 a test fails when a page returns to an untrue promise | the `never` list in private_docs_check.cpp | private.docs; Passed | - | no (its proof is SC-003) |
| SC-001 every page of the table changed or named as true | n/a (doc): the five pages | private.docs; Passed | - | no |
| SC-002 every sentence on private parts covered by a test or a plain limit | n/a (doc) | private.docs, test_consent_dialog, test_api_verb_route, core.privacy_summary, and the private.* route tests (48 cases, all Passed) | - | no |
| SC-003 the planted old sentence makes the test fail | n/a (process): C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-docs-old-sentence.patch exists | no recorded run (not in C:/GIT/MidiGenesis-tmp/big-gate-1223/work/plants/results.tsv; T006 open) | - | yes: plant never run |
| US1/AC1-AC3 | as FR-001, FR-002 | private.docs, test_consent_dialog | as FR-001, FR-002 | (counted above) |
| Edge: a page not in the table mentions private tracks | the `never` check walks every public folder (private_docs_check.cpp:90-99) | private.docs; Passed | - | no |

## Gaps

1. FR-002: the MCP server introduction does not tell an assistant that a song with a private mark is refused (private.refused) and what that
   does not cover. The text and its test change are written as MG-4342-server-intro.patch but are not in the gated commit (T003 open).
   Privacy: a text gap only; the refusal itself is gated by the private.* route tests.
2. SC-003: the planted fault planted-4303-docs-old-sentence.patch has no recorded run (T006 open).

Both gaps are covered by open tasks (T003, T006), so no Convergence phase was appended. All task boxes T001-T007 are unticked although
private.docs passed in gate 2.

## Earlier converge (author's, kept)

# Converge: MG-4342 the pages and texts say what is true

Read at af83ffc220, stage 1. **Nothing is built and no test has run**: the files pass the compiler's syntax check, one by one. So no row says "passed";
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
