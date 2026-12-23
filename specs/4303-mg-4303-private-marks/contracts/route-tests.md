# Contract: one test and one planted fault for each route

**Canary song**: one track "Kanarienvogel 7319" with a figure that occurs nowhere else; bars 9 to 12 marked on two tracks and bars 17 to 20 on all tracks, with a section, a chord, a motif, a tempo change, a text event, a lock reason, a comment, a version reason and a stored critique that each hold their own canary word. A **twin song** differs from it only inside the marked parts.

**Every test** checks: (1) no canary word, and no figure of the canary, in the bytes the stand-in gets (system text, turns, tools, tool results) or in the answer; (2) canary song and twin give the same bytes; (3) the line for the person is right; (4) on refusal: 0 requests, 0 cost, code as in the contract; (5) a song without marks gives the bytes of today. Tests go the person's way: window offscreen, command line or MCP over stdio.

In stage 1 the expected result is a refusal in every row with a song; stage 2 changes the rows marked with a letter.

| Test | Route | End state | Planted fault that must fail |
|---|---|---|---|
| `private.route.r1_ask` | R1 Ask over the Claude API | left out (G) | the text is built from the full song |
| `private.route.r1_edit` | R1 Section edit, Global change | refused | the check for chart text is skipped |
| `private.route.r2_cli` | R2 Ask, Section edit, Global change over Claude Code, with a stand-in program | as R1 (G) | marks are read at the preview only, not at the send |
| `private.route.r3_create` | R3 and its repairs | unchanged; brief from a marked song refused | the brief from a song says `no_song` |
| `private.route.r4_compose` | R4 | unchanged | title or key taken from the full song |
| `private.route.r5_generate` | R5 | unchanged | as R4 |
| `private.route.r6_region` | R6 Regenerate, Vary, Revise | refused in a marked place; neighbours left out (G) | a note that starts before the range and sounds into it is kept |
| `private.route.r7_roles_text` | R7 first text and repairs | left out (H) | a repair names the locked private track |
| `private.route.r7_role_tools` | R7 every song tool of every role | left out or not offered (H) | `song.metrics` measures the full song |
| `private.route.r8_critique` | R8 | left out (H) | a stored critique from before the mark is used |
| `private.route.r9_plan_file` | R9 | refused | the fixed line in the file is ignored |
| `private.route.r10_batch` | R10 | unchanged; text from a marked song refused | the example chart says `no_song` |
| `private.route.r11_check` | R11 | unchanged | the check has no statement (must be refused) |
| `private.route.r12_files` | R12 `midigenesis_mcp`, every tool and resource | refused | `workspace.list_projects` gives the name |
| `private.route.r12_song` | R12 `midigenesis_ws_mcp`, every tool | left out or refused (I) | `song.history` gives reason and scope |
| `private.route.unknown` | any new entry | refused | the gate lets a missing statement pass |

Both R12 tests and the role-tool test take their list of tools from the running registry, so a new tool is tested without anyone adding it.

| Test | Shows | Planted fault |
|---|---|---|
| `private.marks.life` | the 13 steps of AC-7 | merge takes only one side's marks |
| `private.marks.damage` | at least 20 damaged forms count as private | an unknown kind is skipped |
| `private.marks.old_songs` | files, fingerprints, request texts unchanged | document version 2 for all songs |
| `private.marks.old_program` | version 2 is refused by the reader as it was before this feature | version 1 with marks |
| `private.marks.history` | an older version or branch without the mark is protected | only the version's own marks are used |
| `private.marks.edits` | copy, move, insert, vary | a duplicate track isn't marked |
| `private.marks.actors` | role, assistant, merge, automatic run can't clear a mark | the commit path doesn't compare |
| `private.gate.saved` | saved request, waiting task, resumed run, repeat of an uncertain request, batch | the check runs only when the request is written |
| `private.gate.retry` | a mark set while waiting for a rate limit stops the retry | the second check is missing |
| `private.gate.no_fallback` | a refusal starts nothing else and costs nothing | the refusal counts as a provider failure |
| `private.window.line` | every place in send-gate.md, by mouse and keyboard | the line is missing in Regenerate |
| `private.speed` | SC-009 on 10,000 notes, reported | - (measured, not a pass or fail on a loaded machine) |

A planted fault is a small change made in a working copy, run, saved as a log and taken back. The log and its line are named in the task.
