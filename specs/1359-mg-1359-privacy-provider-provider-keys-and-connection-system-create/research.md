# Research: MG-1359

## R1 Is the rule already on main?
- Decision: yes for the start-screen journey (local searched first, local default button, Claude only by choice,
  settings default offline); the existing localJourney proves the request path but not the defaults.
- Evidence: src/gui/ai_connection.cpp:586-626 and the LocalModelOfferDialog constructor; providersettings.h:50;
  tests/gui/test_ai_connection_e2e.cpp:505.

## R2 Where the proof lives
- Decision: a new slot in the existing e2e program, registered under the backlog name with a slot argument.
- Rationale: reuses the loopback and Claude stand-ins; the pattern of program-plus-slot ctests exists
  (tests/qt/CMakeLists.txt:969, the gui.r6_connect_* tests).
- Alternatives: a new program with copied stand-ins (rejected: duplicate scaffolding); the r6_connect_flow program
  (rejected: its detection is scripted and it has no loopback server for the brief request).

## R3 Role routing
- Decision: out of scope; role tasks follow the person's per-role routing choices (MG-484), which already never fall back
  or switch silently.
