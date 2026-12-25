# Converge: MG-1294 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commits on feat/group-19-studio-window: f10df587da (clarify), e559e683bb (check), 8875aa2c01
  (the stand-in server's namespace). Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t5.log (green).
- Outcome: DONE. A check only: the realise command's output, schema and bytes are unchanged (FR-007); no visible text, no
  golden change.
- Planted faults: the spec puts them in the check itself (FR-004): a planted route that realises and then sends one
  request to the stand-in, and one whose attempt the policy refuses; both must fail the measurement and do, in every run
  (see the NOT line below). There is no provider code on the
  realise path to plant a fault in; the planted routes add a send around the same measured window.

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, FR-002, SC-001 realise offline, playable | `midigenesis_ws studio snapshot` (the workspace host, src/cli/studio) | backlog.cap_0008.ac01_realise_score_offline_without_provid (RUN_SERIAL, MG_NO_LIVE_CALLS=1) |
| FR-003 deltas around the realise only | tests/cli/studio/export/realise_offline_check.cpp:227 realise() | same |
| FR-004, SC-002 planted routes caught | realise_offline_check.cpp:191 plantedSend | same |
| FR-005, FR-006, FR-009 planted inputs, fake key never shown, work folder only | realise_offline_check.cpp:87 plantedHost (in-memory key vault) | same |
| FR-007, SC-003 bytes unchanged, two runs identical | ac01_mgl twice | same |
| FR-008 the name | tests/cli/CMakeLists.txt:2065 | same |
| SC-004 under 2 minutes, no network beyond 127.0.0.1 | printed duration | same |

Acceptance (research template):

```
PATH      command: midigenesis_ws studio snapshot on an MGL score and on a song workspace (the real binary's host)
INPUT     a planted song workspace and an MGL score; a fake key in an in-memory ring; recorded consent; a stand-in on 127.0.0.1
SEES      "ac01_mgl exit=0 playable=yes notes=1158 attempts=0 lookups=0 objects=0 connections=0 verdict=pass" (also
          ac01_mgl_again, ac01_project, ac01_offline) and "realise_offline_check: OK" (log g19/t1294v.log)
STORED    song.mid in the work folder only; byte-identical on a second run
KILL      not applicable: nothing is sent or booked
NOT       plant_send: attempts=1 objects=1 connections=1 "verdict=fail: attempts, objects, connections"; plant_refused
          "verdict=fail: attempts"; the fake key appears in no output or file
TEST      backlog.cap_0008.ac01_realise_score_offline_without_provid (gate tier)
```
