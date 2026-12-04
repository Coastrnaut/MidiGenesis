# Research: RP-178

- Decision: run copies of the Release programs from `out/rp178/bin/` with Qt on PATH.
  Rationale: the build folder holds no Qt DLLs (they come from PATH); copying keeps the shared build output untouched.
  Alternatives: running from build/ directly (rejected: FR-010 forbids writes there and a gate may relink it).
- Decision: launch the studio window only as `QT_QPA_PLATFORM=offscreen` with `timeout 120`.
  Rationale: `midigenesis_studio.exe --help` opened a window and printed nothing (observed 2026-12-04 by the lead;
  recorded as a lead for area 6). Alternatives: driving the visible window (rejected: disturbs the owner's desktop).
- Decision: redirect `APPDATA`/`LOCALAPPDATA`/`USERPROFILE` to a scratch profile per area.
  Rationale: first-run flows must start from an empty profile and must not change the owner's settings.
- Decision: mock providers only; a flow that needs a real model is audited from code and tests (spec edge case).
- Decision: dedup source list = `docs/lab/engineering/rounds/round6/round6-plan.md` (Round 6),
  `docs/lab/engineering/rounds/round7/backlog.md` (Round 7), and the four queued chores.
- Decision: the studio test programs (`mg_qt_tests.exe`, `mg_studio_tests.exe`) may be run read-only from the copy
  with `-platform offscreen` to observe behaviour; they are not modified.
