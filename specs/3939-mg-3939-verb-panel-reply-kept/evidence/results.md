# MG-3939: test run and planted faults, with amendment 001

23 December 2026, Windows, Release, branch feat/mg-4260-3939-one-answer-rule. The version of 22 December was a run of another build under the
rule before amendment 001; it is in Git.

## Tests

Revision 5c8867df9606848c20cbacc303fad571f8f66f01, clean tree, 53 of 53 passed. Log: `C:/GIT/MidiGenesis-tmp/spec6-logs/one-answer/full53.ctest.log`;
the single cases are in `full53-cases.log` beside it. The tests of quickstart.md that were in this run:

| Test | Result | Seconds |
|---|---|---|
| `test_verb_reply_kept` | passed, 31 of 31 (cases, rows, start and end) | 13.49 |
| `core.brief_personal` | passed | 0.42 |
| `core.proof_e_flow` | passed | 0.83 |
| `test_ai_verbs_gui` | passed | 3.17 |
| `test_api_verb_route` | passed | 2.43 |
| `test_brief_personal_gui` | passed | 0.55 |
| `test_proof_e_gui` | passed | 3.08 |
| `test_simple_mode` | passed | 14.42 |

## Planted faults

Each fault was a switch in one build of the same revision and was on for one run. The switches are not on the branch. Logs:
`C:/GIT/MidiGenesis-tmp/spec6-logs/one-answer/planted/ID.log`; the changes are in `planted.patch` beside that folder.

| Fault | What is changed | For | What failed |
|---|---|---|---|
| a3 | `mayDrop` always says yes | AC-2, SC-003 | `refusedReply` (3 API rows), `unsavedReplyIsAskedAboutBeforeTheNextSend`, `newSongThatCannotBeStored`, `mainWindowAsksBeforeClosing`, `savedReplyAsksNothing`, `privatePartsAreOnlyInTheWindow`, `deleteTheReply` and 7 more; `closingAsksBeforePaidAnswerIsLost` in `test_simple_mode` |
| a4 | the panel doesn't tell the box the route's file | FR-003 | `refusedReply` (3 Claude Code rows), `savedReplyAsksNothing`, `deleteTheReply`; `routeFileIsNamed` in `test_ai_verbs_gui` |
| a5 | the line about private parts stays empty | FR-006 | `privatePartsAreOnlyInTheWindow` |
| a6 | the API route writes the reply to a file | AC-4, SC-004 | `core.api_verb_route`; `refusedReply` (3 API rows), `failedCallWithText`, `unreadableReply`, `privatePartsAreOnlyInTheWindow`, `archiveHoldsNoReply`, `briefReplyIsNamed` (2 API rows) |
| a8 | the panel doesn't show the answer of a failed call | FR-002 | `failedCallWithText`, 3 cases of closing; `test_mg4048_verb_reply_refused` (2 cases) |
| a2 | the answer's text isn't opened after a refusal | FR-002 | 4 cases of `test_ai_verbs_gui` |

## Owed

- A panel that forgets the text of a refused reply (fault 1 of quickstart.md, SC-005) was planted only in the code of 22 December, where all six rows
  of `refusedReply` failed. a2 and a8 are near it, but neither makes the six rows fail. It has to be planted once in the new code.
- `core.api_verb_route` was not among the 53 tests; it ran here only with a6 and a9, where it had to fail. It has to pass once at the new tip,
  and so have `test_cli_send_preview`, `test_claude_cli_studio_route` and the other "brief" tests of quickstart.md.
- Everything again after the repairs of MG-4260 T050 to T057.
