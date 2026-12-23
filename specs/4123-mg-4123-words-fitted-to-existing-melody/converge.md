# Converge: MG-4123 (fix/lyric-fit, written 2026-12-23, not yet built or run)

Outcome: converged on the written code; no task appended. Every task box is open until the combined drop has built and
passed it (lead correction 2026-12-23). T011 (the run from the combined drop with the four planted
faults of quickstart.md) is the one open task. Checklists lyric-fit.md (21) and requirements.md (16) are open for the
reviewer, as committed.

| Item | Where it is met | Test (planted fault) |
|---|---|---|
| FR-001 fit with the MG-1476 setter, one version, nothing else changes | src/generators/lyric_fit.cpp:28 planLyricFit, :70 fitLyricToTrack; src/cli/studio/studio_lyric.cpp:53 cmdLyricFit (base revision or dry run, commit) | core.mg4123.cli ac1EightQuarters, refusals; core.mg4123.fit fourFour (notes replaced inside fitLyricToTrack) |
| FR-002 report: groups with bar and notes, share, left out, no marks, none set | src/generators/lyric_fit.cpp:8 LyricFit::lines; studio_lyric.cpp fitJson | core.mg4123.cli ac1/ac2/ac4 exact texts (left-out names dropped) |
| FR-003 window: part, words, Fit, Save, Close, same report, labels, Tab order | src/gui/lyric_fit_dialog.cpp:92 fit, :115 save, :74 tab order; src/gui/mainwindow.cpp:1022 Edit entry | test_mg4123_lyric_fit_dialog fitThenSave, emptyPart, labelsAndTabOrder, menuEntry |
| FR-004 kept across save and reopen, written as lyric events at the first note | src/midi/lyric_marks.cpp:47 decode, :69 appendLyricEvents; src/midi/smf.cpp:648 | core.mg4123.fit fourFour (JSON load; events skipped in compositionToSmf) |
| FR-005 no entry: same bytes | src/midi/smf.cpp:648 (no entry, no call); an entry that does not parse gives nothing | core.mg4123.fit fourFour (plain export, broken entry) |
| FR-006 strong places 4/4, 3/4, 6/8 | the setter (src/generators/lyric_prosody.cpp, unchanged) | core.mg4123.fit metresOfThree (every eighth strong) |
| SC-001 0 notes differ | musicUnchanged / tracksEqual over every part | core.mg4123.cli ac1 and lockedPart; core.mg4123.fit; the window test |
| SC-002 the two 4/4 report texts | LyricFit::lines | core.mg4123.cli ac1EightQuarters, ac2FourQuarters |
| SC-003 one FF 05 per set syllable; without them the bytes before | appendLyricEvents | core.mg4123.fit fourFour (withoutLyrics equals the plain export) |
| SC-004 'sun-ny 'day in 3/4 and 6/8 | the setter | core.mg4123.fit metresOfThree |
| AC-1 studio and one command, notes unchanged | studio_lyric.cpp; lyric_fit_dialog.cpp; parity golden "lyric fit" (tests/cli/studio/parity/parity_check.cpp:678: the CLI and the window's DocumentBridge::edit give the same score hash) | core.mg4123.cli (the --lyrics route, gen::applyLyric, planted on a copy and caught) |
| AC-2 share shown, left-out named | LyricFit::lines | core.mg4123.cli ac2, core.mg4123.fit fourFour |
| AC-3 saved and written as lyric events | lyric_marks.cpp, smf.cpp:648 | core.mg4123.fit fourFour |
| AC-4 3/4 and 6/8 | the setter | core.mg4123.fit metresOfThree |
| Edge: unknown part, bad words, no notes, over 4,096 onsets, locked part, replace, stale tick, stale base | lyric_fit.cpp refusals; appendLyricEvents skips a tick without a note start | core.mg4123.cli refusals, lockedPart; core.mg4123.fit refusals, fourFour (stale tick) |
| FR-007 in the plan editor: asks first, also with the plan attached | src/workspace/mgl_compile_guard.cpp:23-32; src/gui/mgl_editor.cpp:527 | core.mgl_compile_guard; test_mgl_advanced_panel fittedWordsNeedSecondApply (planted-4123-words-dropped-silent.patch) |
| FR-007 `plan apply`: exit 7, `--replace`, `warnings` | src/cli/studio/studio_plan.cpp:372, :416 | core.r6_studio_plan_apply fittedWordsGuard (same patch) |
| FR-007 without a question: said after | src/gui/composer_workbench.cpp:250, :272; src/gui/mgl_editor.cpp:565 | test_workbench_workspace loadPlanNamesTheDroppedWords (planted-4123-load-plan-silent.patch); test_mgl_advanced_panel fittedWordsWithoutWorkspaceAreNamed |
| FR-008 left-out syllables named | src/midi/smf.cpp:504 lyricLines, :667-677; src/export/package.cpp:1264-1267, :1318; src/export/production_midi.cpp:503 | core.mg4123.fit exportNamesMovedSyllables (planted-4123-left-out-syllable-silent.patch) |
| SC-005 four ways name part and words, 0 versions before the confirmation | as FR-007 | the four tests above |
| SC-006 exactly 2 of 5 named, 3 in the file | as FR-008 | core.mg4123.fit exportNamesMovedSyllables |
| US5 AC4 no words: as before | the guard's texts are untouched without words; droppedWordsText of nothing is empty | core.mgl_compile_guard (48-row table and the fixed text); replaceGuard in core.r6_studio_plan_apply; both window tests |
| Edge: long words, many parts, removed part, unreadable entry, both losses, no formatting | src/midi/lyric_marks.cpp shortText, :101 fittedWordsText; plain-text status labels | core.mg4123.fit wordsOfTheSong; core.mgl_compile_guard; both window tests (text format) |
| Edge: more than 50 left-out syllables on a part | src/midi/smf.cpp:504 lyricLines | core.mg4123.fit exportNamesMovedSyllables (52 syllables) |
| Edge: an export folder without its muted parts; a file per track | src/export/production_midi.cpp:503; src/export/package.cpp:1516 | the first: core.mg4123.fit; the second: gap, no test (LOW) |

## Notes and known limits

- US5 (2026-12-23) is written on fix/small-ends-before-gate and neither built nor run (T013-T018). The production folder's
  notes (studio_album_export.cpp:426) have no test of their own.
- `studio snapshot --out FILE.mid` gives no export report, so it names neither left-out syllables nor limited values
  (MG-4193); the composer session's approval and the MCP song proposals replace a song without this sentence (spec.md,
  Edge Cases).

- US2 AC2 "the next version": the window test runs on an unattached document (one undo step); the attached path
  (StudioDocument::apply, then DocumentBridge::edit) is proven by the parity golden case, not by the window test.
- A fit keeps an attached plan (lead correction 2026-12-23): sameMusic leaves lyric.track.* out
  (src/workspace/plan_bridge.cpp withoutLocks); test checkFittedWordsKeepAttached in
  tests/core_standalone/workspace_plan_bridge_check.cpp (core.workspace_plan_bridge_standalone) [planted: the entries kept
  in the comparison]. Known limit: the hook mark still detaches the plan.
- Records to regenerate from the drop are listed in tasks.md (implement notes).

## Regex

`^core\.mg4123\.|^test_mg4123_lyric_fit_dialog$|^core\.melody\.lyrics_stress_alignment$|^backlog\.cap_0223\.ac06_lyric_prosody_from_brief$|^core\.r6_studio_catalog_|^governance\.r6_cli_parity|^cli\.r6_parity_golden$|^core\.shell_levels$|^governance\.r8_resources_digests$|^governance\.interface_index$|^governance\.r6_cli_docs$|^(governance|docs)\.r6_studio_action_audit$|^core\.midi_|^core\.r6_studio_edit_ops$|^core\.workspace_(plan|document|workbench)_bridge_standalone$|^test_composer_workbench$|^core\.mgl_compile_guard$|^core\.r6_studio_plan_apply$|^test_mgl_advanced_panel$|^test_workbench_workspace$|^(core|cli)\.midi_value_limits$`

A new configure is needed (new sources and two tests in tests/core/CMakeLists.txt; the window test is picked up by the glob).
