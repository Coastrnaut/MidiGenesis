# Converge: MG-1620 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commit 67f56cb1f7 on feat/group-19-studio-window (core check and studio window test; the window
  message), plus the journey's oversized view step (eac71c0bec). Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t5.log
  (green); plants and red logs in C:/GIT/MidiGenesis-tmp/spec-handover/ (planted-1620-*, red-g19-roundA/B/C.log).
- Outcome: DONE. Visible text (not privacy or consent wording): "The view of this song was not saved (<code>); the song
  itself is not affected." (the shell's viewNotSavedMessage, shown in the status bar). No stored field added (FR-005), no
  golden change.

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, SC-001 both oversized paths refused with the message | src/gui/studio_shell.cpp:2616 (text size, shell.view.too_large) and :2626 (service refusal) > :2602 showViewNotSaved; src/shell/view_session.cpp:118; src/workspace/service.cpp:434 setViewPreference | backlog.cap_0225.ac02_oversized_preference_refused_song_saved; test_mg1620_view_refusal (tier_gate) |
| FR-002, SC-002 song unchanged, earlier view kept | service.cpp:434 (refused before any write) | backlog.cap_0225.ac02_oversized_preference_refused_song_saved |
| FR-003 saving still works | the song save path after a refusal | both tests |
| FR-004, SC-004 the studio shows it once per view | studio_shell.cpp:2602 (refusedView_) | test_mg1620_view_refusal; backlog.cap_0225.ac02_studio_view_refusal_shown_once |
| FR-005 no stored change | no schema change | core check reads the stored view back |
| SC-003 planted faults | see below | — |

Planted faults (each red, green after revert): planted-1620-refusal-drops-view, planted-1620-silent-drop,
planted-1620-trim, planted-1620-exclusive-limit, planted-1620-shown-every-save, planted-1620-message-empty.

Acceptance (research template):

```
PATH      window: the studio's view save (StudioShell::saveViewSession, called on close and by the view timer), offscreen
INPUT     a song with 258 hidden tracks; a view whose saved text is over 4096 bytes
SEES      status bar "The view of this song was not saved (shell.view.too_large); the song itself is not affected."
STORED    the song's versions saved before and after the refusal; the earlier view row unchanged
KILL      the part journey (test_group19_studio_journey) kills the studio after a stored write, restarts, and shows the
          view message again on the reopened song; nothing older is written back
NOT       the refused view is not stored, trimmed or partly saved; the message is not repeated for the same view
TEST      test_mg1620_view_refusal (gate tier); test_group19_studio_journey
```

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, FR-002, FR-003, FR-005, SC-001, SC-002 | service.cpp setViewPreference; view_session.cpp | backlog.cap_0225.ac02_oversized_preference_refused_song_saved (t1.log:206), core.shell_view_session (t1.log:207) |
| FR-004, SC-004 both causes, once each | studio_shell.cpp showViewNotSaved | test_mg1620_view_refusal (t2.log:52), backlog.cap_0225.ac02_studio_view_refusal_shown_once (t2.log:28) |
