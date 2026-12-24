# Outside converge: MG-3946

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point: studio window Album dock (src/gui/studio_shell.cpp:1027-1028: `new AlbumPanel(...)`, `setTransport(w_->transport())`)
-> track list current row (src/gui/album_panel.cpp:93) fills `albumBoundaryList` (:86) -> boundary row chosen (:98) ->
playBoundary: device check :92/:366 -> analysis::boundaryPlayRange :377 -> transport claimAndLoad :384 -> play; range end /
lost ownership :417.

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 named boundary list | :86 (accessible "Section boundaries of the selected track") | test_album_range_playback (tier_gate) Passed (rowsMatchTheCoreReport) | row texts checked |
| FR-002 row k plays the core range | :98 -> :377-384 | same, Passed | - |
| FR-003 stop at range length | checkRangeEnd (timer) | same, Passed | "Stopped: another part of the studio is using the player." (:417) checked |
| FR-004 first/last bar and clamp shown | playBoundary status | same, Passed | checked |
| FR-005 device check before loading | :92 default (QMediaDevices::defaultAudioOutput), :364-366 | same, Passed (noDeviceLoadsNothing: 0 loads) | "Not played: no audio output device is available. ..." checked |
| FR-006 writes and sends nothing | read-only song/album reads | same, Passed | - |
| FR-007 rebuild on version/album change | panel refresh | same, Passed | - |
| SC-001..SC-003 | as above | test_album_range_playback Passed | - |
| SC-004 old album panel test | - | test_album_panel (tier_gate) Passed | - |

Earlier task T012 (focus alone chooses nothing, ChosenRowList) is present and tested (focusChoosesNothing). No money,
consent or egress path. No gap.
