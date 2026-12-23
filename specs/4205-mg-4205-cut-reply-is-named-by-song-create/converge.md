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

- The failure `response.truncated` is refused as cut in the code (studio_provider.cpp:481), but no test covers it: the
  mock provider has no fault that gives that code, and adding one changes mg_core's fault schedule, which is outside this
  id. It is named as task T021.
- Nothing has been compiled or run (T020). Planted faults are run then: each mutation named in brackets above must turn
  `core.mg4205.cut_reply` red.
- The album bible gets the same cut refusal through the shared dispatch; it has no new test. Its tests are in the
  regression regex.

## Regex for the second shared round

`^core\.mg4205\.cut_reply$|^core\.r6_studio_song_|^core\.r6_studio_(provider_select|consent_flag|no_fallback)$|^core\.studio_mock_categories$|^cli\.r6_studio_provider|^core\.studio_provider_exit_table_|^core\.studio_budget_refused_proposals$|^backlog\.r8_326\.ac02$|^core\.r6_studio_catalog_|^cli\.studio_song_launch$`

A new configure is needed: tests/core/CMakeLists.txt adds a test.
Records to regenerate (lead): the CLI reference and the command catalog (output schemas of provider send, song create
and song status).
