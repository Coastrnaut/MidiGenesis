# MG-1717 run evidence

Slot 6, branch feat/r7-g047-mgl, Release (agent-ninja-release), 2026-12-22.

- Probe before the change (old binary): 11 of 14 commands exit 4 on an unterminated string; fuzz exit 0, spec --plan
  exit 5, fix-preview exit 5 (mgl.fix.none).
- backlog.cap_0261.ac01_lex_failure_exits_4: Passed. 14 of 14 commands exit 4 and print mgl.lex.unterminated_string;
  planted check: on the valid plan none prints a mgl.lex code.
- backlog.cap_0261.ac02_genre_used_or_named_fallback: Passed ("a techno song" uses preset techno; "a punk song" names
  "punk" and the default preset used instead). No product change (MG-3743 behaviour).
- backlog.cap_0261.ac03_section_parameter_local: Passed (0 of 4 track-section cells outside B changed; B changed;
  planted track-level PARAM caught in 2 cells). No product change.
- The lex failure used is an unterminated string: a non-ASCII byte could not be written by the CMake script portably.
