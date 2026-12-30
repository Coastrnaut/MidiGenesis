# Converge: MG-4184 (2026-12-24, group 11 builder, first look)

Commit read: 8d6b3e0d23 (integ/rolling tip, branch feat/group-11-plan-language). Build: slot 3, agent-ninja-release,
targets midigenesis and mg_core_tests. Outcome: converged by the builder's first look (no task appended); the converge
that counts is run by another agent on the joined commit. Logs: C:/GIT/MidiGenesis-tmp/group-logs/g11/ (t1.log, plants/).

Entry point for every row: `midigenesis mgl validate PLAN --value-ranges` = src/cli/main.cpp:3716-3718 (runMglCommand)
-> src/cli/mgl_cli.cpp:1498 (cmdValidate) -> :494 / :504 (printValueRanges) -> :371-385 -> src/mgl/value_ranges.cpp:132
(identicalOutputRanges) -> :59 (numbersOf). All tests below are registered, label tier_gate.

| Item | Code (file:line) | Test (ctest name) | Plant that turns it red |
|---|---|---|---|
| FR-001 REGISTER moved -6..+6, 13 whole values | value_ranges.cpp:73-91 (Number step 1, valid 0..127), :104-111 | core.value_ranges_register_register, cli.value_ranges_register, mgl.identical_output_ranges | planted-4184-register-left-out.patch: all three red |
| FR-001 a move past MIDI 0..127 ends the range | value_ranges.cpp:86-89 | core.value_ranges_register_register (kTop, C4..G9 gives -6..0) | planted-4184-past-127-compiled.patch stays green: a pitch past 127 has no name that compiles, so the result is the same with or without the guard; the guard is defensive, the behaviour is tested |
| FR-002 line text, printed only when A < B | value_ranges.cpp:155-157, :167-170 | core.value_ranges_register_register (exact line; tight plan gets none), cli.value_ranges_register (exact line) | register-left-out (above) |
| FR-003 last line `not tried:` from the grammar table | value_ranges.cpp:162-165; mgl_cli.cpp:381-383 | core.value_ranges_register_nottried (reads docs/mgl/grammar.md), cli.value_ranges_register (exact last line) | planted-4184-velocity-not-named.patch: both red |
| FR-004 plan, notes and exit code as today; writes nothing | printValueRanges takes a const Document; mgl_cli.cpp:384 returns 0 | core.value_ranges_register_same; cli.value_ranges_register (plan sha, MIDI sha, exit 0) | planted-4184-exit-code-changed.patch: cli.value_ranges_register red |
| SC-001 | as FR-001/002 | as above | register-left-out |
| SC-002 | as FR-003 | core.value_ranges_register_nottried | velocity-not-named |
| SC-003 | as FR-004 | core.value_ranges_register_same, cli.value_ranges_register | exit-code-changed (exit code half); the byte half has no product route that writes |
| US1/AC1-3, US2/AC1-2, US3/AC1 | as the FR rows | as above | as above |

Acceptance on the person's way (template fields):
- PATH `midigenesis mgl validate plan.mgl --value-ranges`. INPUT a plan whose LEAD has `REGISTER C3..C7` and a theme.
- SEES `track LEAD REGISTER C3..C7 moved by semitones 0: the same notes from -6 to 6 (13 values tried)` and, last,
  `not tried: CC, CHANNEL, ENGINE, ... VELOCITY`. STORED nothing (plan sha and compiled MIDI sha unchanged).
- KILL not applicable (nothing stored or sent). NOT no other line changes; exit 0. TEST cli.value_ranges_register.

T012 was open here; closed on 2026-12-30.

Not joined, for the lead: 10a2539d9d (2026-12-25) widens FR-003 from the grammar's keyword table to its rules (ENDING, KEY_CHANGE, SCALE and
others are missing in the line today), names undeclared PARAMs and tries the end of `ENERGY a TO b`. It changes code and a printed line.
