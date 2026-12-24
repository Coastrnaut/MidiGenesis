# Converge: MG-1315 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commits on feat/group-19-studio-window: f9e721d221 (rule, notice, window), 66499e815b and
  5bc2f686c4 (the warned-songs memory is the studio session's, across its windows; the window test opens one window per
  song, as File > Open song folder does). Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t5.log (green); plants and red logs
  in C:/GIT/MidiGenesis-tmp/spec-handover/ (planted-1315-*, red-g19-roundA/B/C/D.log).
- Outcome: DONE. New visible string (not privacy or consent wording): "To move, back up or share this song, use File >
  Export Portable Archive...; keep the live song on a local disk." No golden change.

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, FR-004, SC-002 warning names the place and File > Export Portable Archive... | src/gui/studio_shell.cpp:457 (projectOpened) > :2596 noticeSyncedLocation > src/shell/synced_open_notice.cpp:37 onOpened; action src/gui/notification_area.cpp:81 | test_mg1315_synced_open_notice (tier_gate); backlog.cap_0029.ac01_warn_project_synced_cloud_folder |
| FR-002, FR-003, FR-008, SC-001 once per song per session, memory only | src/gui/studio_shell.cpp:2588 (syncedOpenThisSession, process memory) | both tests |
| FR-005 same rules as the new-song check | src/composer/quickstart.cpp:195 locationRisk | backlog.cap_0029.ac01 |
| FR-006, SC-004 local and .mgproj: none | studio_shell.cpp:2598 (not attached: return); synced_open_notice.cpp:37 (isWorkspace) | both tests |
| FR-007 nothing blocked | the notice is posted after the open | test_mg1315_synced_open_notice (song attached) |
| FR-009, SC-003 planted folders; planted warn-every-open rejected | temporary folders named OneDrive and Dropbox | plants below |

Planted faults (each red, green after revert): planted-1315-warns-every-open, planted-1315-own-rule (a second rule in
place of locationRisk), planted-1315-not-posted, planted-1315-per-window-memory (memory per window),
planted-1315-action-not-run (the notice's action does nothing).

Acceptance (research template):

```
PATH      window: the studio opened on a song folder (MainWindow with a song folder, offscreen), then File > Export
          Portable Archive... through the notice's action
INPUT     song folders <tmp>/OneDrive/Songs/A.mgworkspace, <tmp>/Dropbox/B.mgworkspace, <tmp>/Local/C.mgworkspace
SEES      a banner warning "... 'OneDrive' is a synchronised folder ..." with the action "Export Portable Archive..."; for
          B "'Dropbox' is a synchronised folder"; for C nothing
STORED    nothing (the memory of warned songs is process memory; no setting or song row is written)
KILL      not applicable: nothing is stored or sent (a new process warns again, FR-008)
NOT       A opened a second time in the session: no second notice; C: no notice
TEST      test_mg1315_synced_open_notice (gate tier) opens the real window; backlog.cap_0029.ac01 the rule
```

Task boxes: T007 and T009 stay open as written. The wiring lives in the studio shell (src/gui/studio_shell.cpp), not in
mainwindow.h (the group rule allows no new declarations there), and the window test is test_mg1315_synced_open_notice;
the classic .mgproj case is covered by the core check (isWorkspace false), not by the window test. T001 and T011 wait for
the final merge of integ/rolling.
