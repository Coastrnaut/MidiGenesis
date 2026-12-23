# Quickstart: MG-4260

No step contacts an AI. All answers come from stand-ins in the tests.

1. Build the tests and run the programs (from the build's folder, offscreen for Qt):
   `ctest -C Release -R "ai_verbs|test_api_verb_route|test_simple_mode|proof_d|transcript" --output-on-failure`
2. Expected: all pass. First list the names with `-N`; an empty list isn't a pass.
3. Planted faults, one at a time; the named test has to fail:

| Fault | Test |
|---|---|
| in the check of a new song, put every finding into `diagnostics` | `core` ai verbs: short row; `shortRowSongIsAppliedWithItsRemark` |
| in the panel, don't open the answer's text after a refusal | `refusedSongShowsWholeAnswer` |
| in the answer box, let `mayDrop` always say yes | `closingAsksBeforePaidAnswerIsLost` |
| in the panel, don't pass the route's file to the box | `routeFileIsNamed` |
| in the check of edits, compare the number of findings | `core` ai verbs: edits with a short row |

4. By hand, optional: studio with Claude Code as the AI, make a new song, look for the line that names the file.
