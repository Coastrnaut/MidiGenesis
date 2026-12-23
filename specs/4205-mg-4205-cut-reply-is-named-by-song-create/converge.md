# Converge: MG-4205 (written, not yet built or run)

Branch fix/cut-reply-named. The code below has not been compiled or run yet; the second shared round builds it and runs
the regex at the end. Tests: `core.mg4205.cut_reply` = mode `cut` of tests/cli/studio/song/song_flow_check.cpp
(cutMode, :543), registered at tests/core/CMakeLists.txt:1530-1534. Lines are on the branch tip.

| Item | Where it is met | Test (planted fault) |
|---|---|---|
| FR-001 stop reason named | studio_provider.cpp:480-486 (`stop_reason`, `stop_reason_raw`, `cut` in the manifest); studio_song.cpp:304-311, :563, :590, :601, :677 (`plan.replies`); provider send result = manifest | song_flow_check.cpp:593 end_turn [replies left empty]; :604 none/unknown; :662 send normal |
| FR-002 cut refused first | studio_provider.cpp:481 (MaxTokens or `response.truncated`), :511-517 before the fence and JSON checks | :554 song create [stop reason ignored]; :604 empty and non-JSON cut; :622 cut repair reply; :662 send cut [stop reason ignored] |
| FR-003 text kept and named | studio_provider.cpp:506-511 (size and SHA-256 in the manifest, text to the caller only); studio_song.cpp:564-573, :601-605, :615-616, :626, :918 (`received`, `cut_reply`, message); studio_provider.cpp:613-627 (send error result) | :554 received and song status [received dropped]; :580; :662 run file has no reply text |
| FR-004 one code fence | studio_provider.cpp:264-297 (`oneFenceInner`), :521-529 (`fence_removed`) | :634 fenced plan [no fence step], prose and two fences [fence taken off around prose], broken plan in a fence |
| FR-005 settlement, one call | studio_provider.cpp settlement unchanged (a delivered cut is Completed); no resend path added | calls == 1 at :554, :580; calls == 2 at :622, :634 |
| FR-006 fallback after a cut | studio_song.cpp:607-609 (`cut` counts as a provider failure), :625-626 | :580 [received dropped] |
| SC-001 | as FR-002 and FR-003 | :554, :662 |
| SC-002 | as FR-001 | :593, :662 |
| SC-003 | as FR-004 | :634 |
| SC-004 | as FR-005 | :554, :580, :622, :634, :662 |
| AC-1 stop reason of every reply | FR-001 | :593, :622 |
| AC-2 max_tokens is cut, in song create and provider send [planted: the stop reason ignored] | FR-002 | :554, :662 |
| AC-3 received text kept and named | FR-003 | :554, :580, :662 |
| AC-4 one fence read and named | FR-004 | :634 |

Catalog: provider send output (studio_provider.cpp:865-870), song create output (studio_song.cpp:991-992) and song status
output (studio_song.cpp:1005) name the new fields. Docs: docs/cli/README.md (song create paragraph and provider
"Sending").

## Gaps

- Nothing has been compiled or run (T020). Planted faults are run then: each mutation named in brackets in cutMode
  must turn `core.mg4205.cut_reply` red.
- The album bible gets the same cut refusal through the shared dispatch; it has no new test. Its tests are in the
  regression regex.
- Transcripts: the studio command line has no transcript store (transcripts live in the Qt studio, src/qt/transcripts),
  so on this path the cut text is never stored in the song, whatever the transcript setting: a known limit.
- "Nowhere in the song" is proven by bytes: cli.mg4205.cut_privacy (tests/cli/studio/song/song_launch_check.cpp,
  cutPrivacy) makes an on-disk song, cuts a plan reply and a provider-send reply (run file written inside the song
  folder), and searches every file of the folder (database, -wal, exports, audit, attempts, run file) for a marker that
  stands only in the reply; a planted copy proves the scan finds it. The in-memory check of core.mg4205.cut_reply
  (stored drafts, song status) stays as a quicker guard.

## Lead correction 2026-12-22 (MG-4131 FR-014)

- The flow record's `cut_reply` keeps only {cut, stop_reason, bytes, sha256, turn}; the text is returned once in
  `received` (studio_song.cpp, the `facts` block after the turn loop). The message says the text is not kept in the song
  and to save the result to keep it. Test: cutMode's first block [planted: the first version, which stored the text].
- T021 done: `replyIsCut` (studio_provider.h/.cpp) is the shared check; cutMode tests it directly for
  `response.truncated`, max_tokens, end_turn and a timeout [planted: the response.truncated branch removed].
- docs/cli/README.md: the run file holds the prompt only for mock and replay (`payload_categories`, MG-1281), and that
  text never left the computer.

## Regex for the second shared round

`^core\.mg4205\.cut_reply$|^core\.r6_studio_song_|^core\.r6_studio_(provider_select|consent_flag|no_fallback)$|^core\.studio_mock_categories$|^cli\.r6_studio_provider|^core\.studio_provider_exit_table_|^core\.studio_budget_refused_proposals$|^backlog\.r8_326\.ac02$|^core\.r6_studio_catalog_|^cli\.studio_song_launch$|^cli\.mg4205\.cut_privacy$`

A new configure is needed: tests/core/CMakeLists.txt and tests/cli/CMakeLists.txt add a test each.
Records to regenerate (lead): the CLI reference and the command catalog (output schemas of provider send, song create
and song status).
