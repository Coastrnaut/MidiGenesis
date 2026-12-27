# Outside converge: MG-4340 (edits, copies, answers and files keep the private mark)

- Date: 2026-12-24
- Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z)
- Batch: batch-04 (outside converge, decision 446 A3, 5b)
- Outcome: converged
- Gaps: 0

Every test below has labels `private,tier_gate` and Passed in gate 2 (C:/GIT/MidiGenesis-tmp/spec6-logs/gate2/conv/gate2-results-02.tsv).

| Item | Caller from entry point | Gate test | User-facing text (checked?) | Gap |
|---|---|---|---|---|
| FR-001 | any edit in the window or `ws`/`studio` commands stores a version through src/workspace/service.cpp:355-377 (`KeepPrivateMarks`) -> src/core/private_marks_follow.cpp:82 (marks follow inserted/deleted bars) | private.marks.edits; private.marks.life | n/a | none |
| FR-002, SC-001 | same commit path (service.cpp:355-377); song without a workspace: src/gui/document.cpp (MG-4303/4340 follow on each version); window tells new private places: src/gui/mainwindow.cpp:863 `sayNewPrivatePlaces` | private.marks.edits (at least 10 kinds); private.window.copied | "copied part is marked" notice (checked by private.window.copied) | none |
| FR-003 | copy into another song / new song from this one: src/core/private_marks.cpp (copy functions) via src/pianoroll/edit.cpp and src/arrange/song_from_source.cpp | private.marks.other_song | n/a | none |
| FR-004, SC-002 | plan/chart text: src/mgl/format.cpp:495 `withPrivateLine`; window plan view keeps the line: mainwindow.cpp:2558 | private.export.text | fixed line "from a song with private parts" (checked) | none |
| FR-005 | window export: mainwindow.cpp:2590 `privateFileLine()`; CLI exports: src/cli/studio/studio_core.cpp, src/cli_ws/ws_cli.cpp, src/cli/studio/studio_album_export.cpp, candidate export src/orchestration/candidates/candidate_export.cpp | private.export.cli; private.export.window; private.export.rescued | "holds private parts / no protection" message (checked) | none |
| FR-006 | window: mainwindow.cpp:2629-2642 `askAboutPrivateParts` (mark private as a whole or Cancel = stop); CLI: `ws` import src/cli_ws/ws_cli.cpp:1504 -> src/workspace/midi_reimport.cpp:70-90 (without `--mark-private` it stops, code `private.import`) | private.export.import; private.export.window | question text and `private.import` refusal (checked) | none |
| FR-007 | service.cpp:355-377 refuses `private.marks_changed` / `private.part` from an AI, role or assistant | private.answer; private.marks.actors | refusal code (checked) | none |
| FR-008 | unmarked songs stay version 1, no line (src/core/private_marks.cpp) | private.marks.old; private.export.text; existing golden/hash tests in the product suite (Passed) | n/a | none |
| SC-003 | planted-fault patches C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-*.patch | not a registered test; no red log named | n/a | none for FR/SC callers; T012 (apply each PF, name the red log) is still open |

Known limits (from the author's converge, still true in the code): a copy keeping fewer than three notes of a marked figure in order is
not recognised as a copy; the recovery copy keeps only the on-screen marks when the song folder can't be read at that moment.
tasks.md boxes are all open (none ticked by this reader). No Convergence phase appended.
