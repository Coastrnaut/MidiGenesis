# MG-1368 converge

Date: 2026-12-24. Code commit: 74b071e328 (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: DONE. Targeted run green after two test fixes (group22-green-t1.log, -t2.log).

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001 | src/qt/claude.cpp:103 (buildMessagesBody marks the declared turn's last text, tool_use or tool_result block; never a thinking block); src/ai/provider/cache_marks.cpp | backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach |
| FR-002 | src/qt/claude.cpp:103 (only turn n is marked) | backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach |
| FR-003 | src/ai/provider/toolloop.cpp:68 (stableContextTurn = last given turn, set once before the loop adds turns) | backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach |
| FR-004 | src/ai/consent/audit.cpp:617 (cache written only for a Claude call with caching on), include/midigenesis/ai/audit.h:53 | backlog.cap_0082.ac01_record |
| FR-005 | src/ai/consent/audit.cpp:218 (stable_turn enters requestHash only with caching on) | backlog.cap_0082.ac01_record, backlog.cap_0044.ac01_cache_setting (unchanged) |
| FR-006 | scripted providers only (both tests) | both tests |
| SC-001 | 3 calls, 3 markers each, 0 on added turns | backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach |
| SC-002 | 3 of 3 records name the marks; 0 with caching off | backlog.cap_0082.ac01_record |
| SC-003 | plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-1368-tail-marker.patch (and planted-1368-settings-not-recorded.patch) | tail-marker turned the body test red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants1-red.log); settings-not-recorded turned backlog.cap_0082.ac01_record red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log) |

Acceptance (seven fields):
```
PATH   no released path can be run without a live Claude call; the body is built by the Claude adapter (src/qt/claude.cpp) from the requests a scripted tool conversation hands it, offline
INPUT  a two-turn song context, two tool calls, caching on (and off)
SEES   the request body JSON: cache_control on system, last tool and the song-context turn only
STORED the audit record's optional "cache" field {prefix, kind, marked}; nothing with caching off
KILL   not applicable: nothing is paid or booked by this feature
NOT    caching off: no marker and no "cache" field; the bytes of MG-1330's off body
TEST   backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach and backlog.cap_0082.ac01_record (gate tier), adapter and audit wrapper called directly (no PATH yet: rule 4, counted as unmet for the user path)
```
Deviations and notes: the request hash of runs with caching on and a declared turn changes (stable_turn added; analyze U2, accepted: FR-005 covers only caching-off runs). Line numbers in tasks.md drifted (analyze I1). No visible or AI-sent text added. Checklist boxes are left to the outside reader.
