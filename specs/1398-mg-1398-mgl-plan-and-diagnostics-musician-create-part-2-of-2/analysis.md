# Analysis: MG-1398

## 2026-12-13

Checked again after the code was written.

Checklist: 6 of 6 items in decompile.md and 16 of 16 in requirements.md read against the spec; all are met, no tick
changed. Two sentences to keep in mind for the code: FR-002 asks for exactly the project's song, so any difference
counts, not only a changed note; and SC-002 speaks of a changed note, which the test must really plant.

Analysis: FR-001 T001, T003; FR-002 T002, T003; FR-003 T004; FR-004 T005; FR-005 T001, T008; SC-001 and SC-002 T006. 5
of 5 requirements have a task and every named file exists. One point for the convergence: T006 is ticked and names a
one-note change. 0 critical, 0 high, 1 medium (T006, to be checked against the test file), 0 low.

Converge: 5 requirements, 3 scenarios and 3 edge cases read in project.cpp, decompiler.cpp, mgl_cli.cpp and the test.
Two gaps, both closed. T006 was ticked for a one-note change, but the test only changed the title; it now changes one
pitch as well. A song compiled with --follow-chords, --drum-feel, --engine-mode or --base gets its notes instead of
its plan, which is right, since the plan alone would give another song; but the message told the musician that the
song had been edited. It now names those options. The changed test was never run; the planted change was tried on a
made-up text only, not on a real project file.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own. Covered before in
mgl.decompile.plan_level_roundtrip: FR-001 (the kept text equals the formatted plan), FR-002 (same plan back, same
MIDI file), FR-003 with a changed title, a changed note and an option that no plan keeps, FR-004. That the notes are
exact is held by test_mgl_decompiler (richRoundtrip, generatedSongsRoundtrip, compileFixturesRoundtrip,
midiRoundtrip). Missing until today, now added: FR-003 a project without a plan gets no remark, and the edge case of a
plan that no longer compiles; FR-005 the plan stands in the header line only, and a project without a plan has no such
entry. The recorded project hashes hold the rest of FR-005. No fault in the code was found. Written, not run.
