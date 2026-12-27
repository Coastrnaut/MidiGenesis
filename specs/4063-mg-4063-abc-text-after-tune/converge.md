# Converge: MG-4063 (2026-12-22)

Code read on fix/recheck-import-1 at d5a083e7d2. Tests ran from the shared build q-try-9ad061f557 (integ/w1-batch-q-try)
and, for the planted fault, from one slot-5 build of plant/recheck-import-1 92d62c1d3e (switch MG_PLANT_4063); logs
plant_none.log, plant_MG_PLANT_4063.log and q1.log in the slot 5 scratch folder. Outcome: tasks appended (T009, T010).

| Item | Met by (file:line or test, the assertion read) | Result |
|---|---|---|
| FR-001 empty line after K: ends the tune | src/mgl/abc_reader.cpp:185-188 (trimmed raw row empty and inTune sets afterTune), :195-199 (nothing after it read); note_import_check.cpp:318-320 (a), :324-327 (b, CRLF) | met |
| FR-001 tune ending before music refused with the line of the empty line | abc_reader.cpp:760 refuses "the tune has no notes" at here(), the last line read, not the empty line; note_import_check.cpp case (e) checks the text only | gap: T009 |
| FR-002 text lines left out and counted, first line named | abc_reader.cpp:197 countLeftOut("line(s) of text after the tune"); note_import_check.cpp:320 and :333-336 (3 lines, line 8, T: line counted, %% not); mgl_import_abc_end.cmake:16, :29-35 | met; a % comment after the end is not tested (T010) |
| FR-003 X: after the end refused with its line, nothing written | abc_reader.cpp:196 field('X', ..., true); note_import_check.cpp second/secondText cases (line 8, line 9); mgl_import_abc_end.cmake:47-58 (exit 4, message, line, no .mgl or .mgproj) | met |
| FR-004 a comment-only line does not end the tune | abc_reader.cpp:185 tests the raw row before the comment strip at :193-194; note_import_check.cpp case (c) (5 notes, no after-tune note) | met |
| FR-005 tunes without text import as before | case (a) planOf(text) == planOf(plain); mgl_import_abc_end.cmake:40-44; the existing ABC cases of note_import_check (backlog.cap_0220.ac01) and cli.mgl_import pass unchanged | met |
| FR-006 rule in docs/mgl/README.md | docs/mgl/README.md:205-206 | met |
| FR-007 offline, one test through mgl import, planted text-as-notes refused | cli.mgl_import_abc_text_after_tune (tests/mgl/CMakeLists.txt:115-117), no provider; mgl_import_abc_end.cmake:62-65 and note_import_check.cpp case (f) | met |
| SC-001 0 extra notes, 1 named note | note_import_check.cpp:320 endsTune (5 notes and the named note); mgl_import_abc_end.cmake:32 (compile prints notes=5) | met |
| SC-002 same plan text for all existing inputs | backlog.cap_0220.ac01 and cli.mgl_import pass in q-try-9ad061f557 | met |
| SC-003 2 of 2 multi-tune inputs refused with the X:2 line, no file | mgl_import_abc_end.cmake:49-58 | met |
| SC-004 planted text-as-notes refused | verdict cases above; product fault in the planted build: backlog.cap_0220.ac01 failed at note_import_check.cpp:320, cli.mgl_import_abc_text_after_tune failed; with no switch both passed | met |
| US1/AC1 | as SC-001, command line and core | met |
| US1/AC2 | as FR-005 | met |
| US1/AC3 | note_import_check.cpp case (c) (core only; the command line reads the same reader) | met |
| US2/AC1, US2/AC2 | as SC-003 | met |
| Edge: header empty line | case (d2) | met |
| Edge: spaces and tabs only, trailing empty lines only, % comment after the end | not tested | gap: T010 |
| Constitution: Qt-free core, offline | the change is in src/mgl (mg_core); no network | met |

The checklists of this id were ticked by script earlier on 22 December; a reader still has to judge them.
