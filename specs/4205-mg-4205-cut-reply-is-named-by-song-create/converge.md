# Converge: MG-4205

Branch fix/cut-reply-named. The code below was compiled and run on 2026-12-23 (section "Run"), with
the regex below. Tests: `core.mg4205.cut_reply` = mode `cut` of tests/cli/studio/song/song_flow_check.cpp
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

- Closed by the run of 2026-12-23 (T020): each mutation named in brackets in cutMode turns `core.mg4205.cut_reply` red.
- The album bible gets the same cut refusal through the shared dispatch; it has no new test. Its tests are in the
  regression regex.
- Transcripts: the studio command line has no transcript store (transcripts live in the Qt studio, src/qt/transcripts),
  so on this path the cut text is never stored in the song, whatever the transcript setting: a known limit.
- "Nowhere in the song" is proven by bytes: cli.mg4205.cut_privacy (tests/cli/studio/song/song_launch_check.cpp,
  cutPrivacy) makes an on-disk song, cuts a plan reply and a provider-send reply (run file written beside the song
  folder: the studio refuses an output file inside one), and searches the run file and every file of the song folder
  (database, -wal, exports, audit, attempts) for a marker that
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

## Reader's finding 2026-12-23 (FR-007, SC-005)

Read at b12b3fe1cf; run on 2026-12-23 (section "Run"). The line numbers of the table above are those of its own reading; the code of
FR-001..FR-006 has moved down by up to about 25 lines since and is otherwise unchanged.

| Item | Where it is met | Test (planted fault) |
|---|---|---|
| FR-007 without `--json` | src/cli/studio/studio_core.cpp:564-569 (`cutReplyBlock`), :609-610 (`emit`); set at src/cli/studio/studio_song.cpp:566 and src/cli/studio/studio_provider.cpp:642 | song_flow_check.cpp:614-664 [planted-4205-plain-error-silent.patch] |
| FR-007 with `--json`, and a later error | src/cli/studio/studio_core.cpp:572-577 (`withCutReply`), used at :1198 and :1286 | song_flow_check.cpp:665-680 [planted-4205-later-error-loses-text.patch] |
| FR-007 never on standard error, never in the song | the block goes to standard output only; the flow record is unchanged (FR-003) | song_flow_check.cpp:614-664; song_launch_check.cpp `cutPrivacy` (:273) |
| the message names both ways, and `response.truncated` without a text | src/cli/studio/studio_provider.cpp:422-426 (`cutReplyNote`) | song_flow_check.cpp:681-688 |
| US1/AC4, US2/AC3, SC-005 | as FR-007 | song_flow_check.cpp:614-664 |
| US1/AC5 | as FR-007, later error | song_flow_check.cpp:665-680 |
| Edge cases: 0 bytes; another error prints nothing | src/cli/studio/studio_core.cpp:566, :609 | song_flow_check.cpp:614-664 |

Gap: the album bible refuses a cut through the same dispatch but gives no text back in
either mode (T030).

## Run, 2026-12-23

Trial branch trial/reader-fixes-1 at 4b33fa6408 (main 496b67fb6a with this feature, two more reader fixes and
fix/midi-faults-reader), Windows Release. Logs in C:/GIT/MidiGenesis-tmp/trial-reader-fixes-1, patches in
C:/GIT/MidiGenesis-tmp/spec-handover. All 102 tests of the joint regex pass (test3.log), run again after the last planted
fault was taken back. The product guards and the full suite are the gate's.

| Task | Evidence |
|---|---|
| T020, T029, the regex above | its 17 tests: passed |
| T026, T027, T028 | core.mg4205.cut_reply and cli.mg4205.cut_privacy: passed |

| Planted fault (planted-4205-NAME.patch) | Result (plant-4205-NAME-test.log) |
|---|---|
| plain-error-silent | red, 4 checks |
| later-error-loses-text | red, 3 checks |
| stop-reason-ignored | red |
| truncated-not-cut | red, the direct check of `response.truncated` |
| received-dropped | red |
| replies-empty | red, 4 checks |
| no-fence-step | red, 3 checks |
| fence-around-prose | red, 1 check |
| text-stored-in-song | red in both core.mg4205.cut_reply and cli.mg4205.cut_privacy |

Found by the build and the first run, and fixed: a raw string of the catalog that ended at a bracket and quote inside its
own text (compile error), array entries of the test's results read by position, and the privacy test's run file, which it
wanted inside the song folder. Open: T030 (the album bible), noted only by the lead's word.
