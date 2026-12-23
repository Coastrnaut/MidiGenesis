# Did the 20,000-character limit cut any text in the paid runs?

Research lead, 2026-12-23, 04:54 EST. Question from engineering (MG-4314). Code read at the build of the runs, 3190b5597e. Only numeric fields and file sizes were read, no prompt, reply or raw request log.

**The limit was active.** Every paid API request went through the privacy filter with its default: the instructions and each message are cut after 20,000 characters, and " [truncated]" is added (`src/ai/privacy.cpp:498-516`, `src/qt/provider_factory.cpp:313-317`, `tests/tools/real_validation.cpp:1340`). No record says when that happened.

**Answer: no song request was cut, as far as the records show.**

| Text | Longest possible or measured | Basis |
|---|---|---|
| instructions of the song and test commands | 8,162 characters | `system_prompt_chars` in the result files |
| first request for a song plan, whole | about 8,300 characters | `first_input_tokens` of the stored dry runs (4,475 to 4,578; two characters per token plus 400) |
| second to fourth request for a plan | about 5,400 tokens each | 852 songs with recorded tokens: 1 request 5,048 to 5,143 tokens, 2 requests 10,309 to 10,987, 4 requests 21,436 to 22,357 |
| song context of a role | 8,192 bytes | default, set by no caller (`role_context.h:25`) |
| answer of a tool | 16,000 characters | `toolloop.h:55` |
| request for one section (fullsong) | a few hundred characters, plus the issues of a repair | `full_song_workflow.cpp:169-187` |
| earlier answer in a repair of the comparison test (bench) | not recorded; the longest stored plan has 6,720 bytes | stored .mgl files |

**Not excluded:** a rejected answer in the comparison test that was longer than 20,000 characters, about three times the longest stored plan. It would have been cut when it was sent back for repair. No record would show it.

**Songs made with Claude Code** (the f200 lanes) are not affected: that route has had a limit of 1,048,576 characters since its first version (002fc471ac).

No sentence in the papers changes.
