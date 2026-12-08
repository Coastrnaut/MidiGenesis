old: tests/r6/mgl/taxonomy/test_mine_diagnostics_redaction.py assertions: 15 new: tests/r6/mgl/taxonomy/mine_diagnostics_redaction_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/governance/CMakeLists.txt, same block; registered with mg_r7_converted_test on the mg_core_tests runner; TIMEOUT 300 kept; still no pass pattern, judged by exit code)

Counting rule: one site per `self.assert*` call (15 sites); a call inside a loop (53-57 over the three canary places,
66-67 over the two outputs, 74-80 over the report and table) is counted once. Subject: the old test ran
scripts/experiments/corpus.py `taxonomy` in process (`L.main`) on the planted fixture root; the new program runs
`midigenesis_studio_core studio corpus taxonomy` (MG-913) as a subprocess on the port taxonomy_fixture.cpp. The
network check reads corpus.py as text (its import lines, the old module list) and also scans the `studio corpus`
sources for network headers. Rows whose exit code, scan or output form changed are `equivalent`. Every check runs;
exit 0 only when all pass.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 53 | canary run refused with exit 2 (loop) (now: envelope not ok, exit 5) | canary | RD-001 | equivalent |
| 54 | the refusal names the record id (loop) | canary | RD-002 | exact |
| 55 | the refusal names the field (loop) | canary | RD-003 | exact |
| 56 | the canary is absent from stdout and stderr (loop) | canary | RD-004 | exact |
| 57 | the out folder is not created (loop) (now: the folder is made first and must stay empty) | canary | RD-005 | equivalent |
| 62 | clean run exit 0 (now: envelope ok and exit 0) | freetext | RD-006 | equivalent |
| 66 | no free message text (FREE_TEXT, "unexpected Identifier", "RISE", "provider timeout", "unregistered planted code") in t.json or t.md (loop) | freetext | RD-007 | exact |
| 67 | no MGL plan line in t.json or t.md (loop) (now: a per-line keyword test instead of the MGL_LINE regex) | freetext | RD-008 | equivalent |
| 69 | role_gate locators == ["31:1", "33:1"] | freetext | RD-009 | exact |
| 70 | duplicate_name locators == ["lines 9-11"] | freetext | RD-010 | exact |
| 74 | the committed report and table exist (loop) | committed | RD-011 | exact |
| 77 | no canary of L.CANARIES in them (loop) (now: CANARIES copied by hand into the test) | committed | RD-012 | equivalent |
| 78 | no MGL plan line in them (loop) (now: the per-line keyword test) | committed | RD-013 | equivalent |
| 80 | no "REGISTER", "(hint:", "unexpected Identifier", "leaves the range" in them (loop) | committed | RD-014 | exact |
| 90 | corpus.py imports no network module (now: a text scan of the import lines instead of an AST walk, plus no network header in the studio corpus sources) | network | RD-015 | equivalent |
