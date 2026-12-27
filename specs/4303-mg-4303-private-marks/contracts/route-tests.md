# Contract: one test and one planted fault for each route

**Canary song**: one track "Kanarienvogel 7319" with a figure that occurs nowhere else; bars 9 to 12 marked on two tracks and bars 17 to 20 on all tracks, with a section, a chord, a motif, a tempo change, a text event, a lock reason, a comment, a version reason and a stored critique that each hold their own canary word. A **twin song** differs from it only inside the marked parts.

**Every test** checks: (1) no canary word, and no figure of the canary, in the bytes the stand-in gets (system text, turns, tools, tool results) or in the answer; (2) canary song and twin give the same bytes; (3) the line for the person is right; (4) on refusal: 0 requests, 0 cost, code as in the contract; (5) a song without marks gives the bytes of today; (6) the local record names the number of parts left out and the mark fingerprint, without content. Each test runs with four songs: parts marked, whole song marked, marks unreadable, no marks. The stored critique is loaded where a route can use one (R1, R2, R8). For R2 the stand-in program also shows that it was started without file tools and outside the song's folder. Tests go the person's way: window offscreen, command line or MCP over stdio.

In stage 1 the expected result is a refusal in every row with a song, and for R3, R4 and R5 when they are asked from inside a marked song, so points 2 and 6 say only that both songs are refused alike and the refusal is recorded; stage 2 changes the rows marked with a letter.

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
| `private.route.new_song_window` | R3, **New song with AI** while a marked song is open | not refused; the request holds the typed sentence and nothing of the open song, not even its stored brief | the open song's brief is put in |
| `private.route.pasted_text` | R1, R3 to R6 with an unmarked song and words that hold the text of a marked one | refused (`private.text`) | the words aren't read |
| `policy.private_no_song` | every place that states "no song" | stands in a fixed list with its reason | Ask states "no song"; a check sends other words than its two fixed sentences |

Both R12 tests and the role-tool test take their list of tools from the running registry, so a new tool is tested without anyone adding it.

| Test | Shows | Planted fault |
|---|---|---|
| `private.marks.life` | the 13 steps of AC-7 | merge takes only one side's marks |
| `private.marks.damage` | at least 20 damaged forms count as private | an unknown kind is skipped |
| `private.marks.old` | files, fingerprints, request texts unchanged | document version 2 for all songs |
| `private.marks.old` (second part) | version 2 is refused by the reader as it was before this feature | version 1 with marks |
| `private.marks.history` | an older version or branch without the mark is protected; set and remove reach every branch | only the version's own marks are used |
| `private.marks.edits` | copy, move, insert, vary | a duplicate track isn't marked |
| `private.marks.other_song` | paste into another song, a new song made from this one | a paste brings no mark |
| `private.marks.rebuild` | compile, chart refresh and import that lose a marked track make the song private as a whole (AC-19) | a lost mark is dropped without a word |
| `private.marks.actors` | role, assistant, merge, automatic run can't clear a mark | the commit path doesn't compare |
| `private.gate.saved` | saved request, waiting task, resumed run, repeat of an uncertain request, batch | the check runs only when the request is written |
| `private.gate.running` | a mark set during a role's conversation stops it before its next request (AC-14) | the run keeps the marks it read at its start |
| `private.answer` | an answer, proposal or candidate of an AI can't change a marked part, also when it was sent before the mark was set (AC-6) | the acceptance compares locks only |
| `private.gate.retry` | a mark set while waiting for a rate limit stops the retry | the second check is missing |
| `private.gate.other_song` | a request made from song A isn't judged by the marks of song B | the marks of the open song are read |
| `private.gate.rule` | each case of the rule | a missing statement passes |
| `private.gate.no_fallback` | a refusal starts nothing else and costs nothing | the refusal counts as a provider failure |
| `private.window.line` | every place in send-gate.md, by mouse and keyboard | the line is missing in Regenerate |
| `private.window.marks` | set, see and remove marks (AC-1, AC-3) | removal without the question |
| `private.window.own_words` (stage 2) | a marked name in the person's sentence (AC-21) | the name of a marked section is missed |
| `private.window.sent_before` | earlier sends are named (AC-15) | only sends of this program start are named |
| `private.cli.person`, `private.cli.assistant` | list, add, remove | remove without the confirming word |
| `private.export.text`, `.import`, `.cli`, `.window` | fixed line, message, import question (AC-20) | the formatter drops the line |
| `private.docs` | public pages fit the program | the old sentence on private tracks |
| `private.clean` (stage 2) | the cleaned copy, item by item | a metadata key outside the allowed list stays |
| `private.speed` | SC-009 on 10,000 notes, reported | - (measured, not a pass or fail on a loaded machine) |

## The patches of stage 1

Folder `C:/GIT/MidiGenesis-tmp/spec-handover/`, each `planted-4303-<name>.patch`. The fault column of the tables above is the goal of stage 2 where a row is left out; in stage 1 the fault of a route is that it says "no song".

| Patch | Test that must fail |
|---|---|
| `gate-rule` | private.gate.rule, private.route.unknown |
| `route-r1-ask-left-out` | private.route.r1_ask (and r2_cli, which asks with the same verb) |
| `route-r1-edit` | private.route.r1_edit |
| `route-r2-cli-preview-only` | private.route.r2_cli |
| `route-r3-create` | private.route.r3_create |
| `route-r4-compose` | private.route.r4_compose |
| `route-r5-generate` | private.route.r5_generate |
| `route-r6-region` | private.route.r6_region |
| `route-r7-roles-text` | private.route.r7_roles_text, private.route.r7_role_tools |
| `route-r7-window` | private.route.r7_window |
| `route-r8-critique` | private.route.r8_critique |
| `route-r9-plan-file` | private.route.r9_plan_file |
| `route-r10-batch` | private.route.r10_batch |
| `route-r11-check` | private.route.r11_check |
| `gate-no-layer` | private.route.unknown and every test that goes through the chain |
| `gate-saved` | private.gate.saved, private.gate.running, private.gate.retry, private.gate.other_song |
| `gate-retry` | private.gate.retry |
| `gate-no-fallback` | private.gate.no_fallback |
| `route-r12-song` | private.route.r12_song |
| `route-r12-late` | private.route.r12_song |
| `route-r12-files` | private.route.r12_files |
| `marks-edits` | private.marks.edits |
| `marks-life` | private.marks.life |
| `marks-damage` | private.marks.damage |
| `marks-old-songs` | private.marks.old |
| `marks-old-program` | private.marks.old |
| `marks-history` | private.marks.history |
| `marks-rebuild` | private.marks.rebuild |
| `marks-actors` | private.marks.actors |
| `marks-other-song` | private.marks.other_song |
| `answer` | private.answer |
| `export-text` | private.export.text |
| `export-import` | private.export.import |
| `export-cli` | private.export.cli |
| `export-window` | private.export.window |
| `export-rescued` | private.export.rescued |
| `cli-person` | private.cli.person |
| `cli-assistant` | private.cli.assistant |
| `window-marks` | private.window.marks |
| `window-sent-before` | private.window.sent_before |
| `window-line` | private.window.line |
| `window-copied` | private.window.copied |
| `route-r12-list` | private.route.r12_song |
| `cli-line` | private.route.r8_critique |
| `docs-old-sentence` | private.docs |
| `new-song-brief` | private.route.new_song_window |
| `text-words` | private.gate.rule, private.route.pasted_text |
| `text-create` | private.route.pasted_text |
| `text-tool-answer` | private.gate.rule |
| `no-song-new-caller` | policy.private_no_song |
| `no-song-other-words` | policy.private_no_song |
| `text-nothing-leaves` | test_provider_studio |
| `text-introduction` | mcp_texts_check and the interop tests |
| `text-consent` | test_consent_dialog |

A planted fault is a small change made in a working copy, run, saved as a log and taken back. The log and its line are named in the task.
