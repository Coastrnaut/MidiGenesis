old: tests/r6/e13/test_e13_loader_parity.py assertions: 10 new: tests/r6/e13/e13_loader_parity_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/r6/experiments.cmake, included inside the Python3_FOUND block of tests/governance/CMakeLists.txt; registered with mg_r7_converted_test on the mg_core_tests runner; TIMEOUT 300 and PASS_REGULAR_EXPRESSION "r6_e13_loader_parity: OK" kept; the M7 oracle properties of tests/evidence/entries/m7 stay attached to the name)

Counting rule: one site per `c.expect(` call (10 sites). Subject: the registered E13 run by the repository runner
`python -I scripts/experiments/run_experiment.py` (frozen with freeze.py) on the planted root, as before; since MG-947
the entry is migrated (step list plus `mg_evidence entry analyze --entry E13`). The old test also imported the
pre-migration analysis.py from the oracle export and corpus.py in process (`classify`, `parity`, `analyze` with a
patched `classify`, `single_reader_violations`); the new program replaces those calls by `mg_evidence entry analyze
--entry E13 --mode dry` on copies of the run folder (unchanged, and with one cap-hit call record dropped from the
recorded `studio corpus read` reply and its listing sha256 updated, as MG-947's equivalence test plants it), the AST
`file_reads` by a line-based C++ text form of the same call list and `.autonomy` rule over the repository's
scripts/experiments/e13 (the oracle export is not available to the C++ test), and the single-reader scan by
tests/governance/r7/corpus_single_reader_test.cmake run with `cmake -P`. Those rows are `equivalent`. Every check runs;
"r6_e13_loader_parity: OK" only when all pass.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 50 | "AC1 parity ok": census_parity ok true and differences [] | parity | LP-001 | exact |
| 52 | "AC1 per-source counts equal the census": by_source == {sid: {kind: [n, n]}} | parity | LP-002 | exact |
| 59 | "the loader's own records are in parity": in-process `parity(classify(records))` ok (now: mg_evidence analyze of the unchanged run copy exits 0 with census_parity ok) | falsifier | LP-003 | equivalent |
| 64 | "AC2 a dropped cap hit is named": differences == [{source, kind call, table n-1, census n}] (now: from mg_evidence on the copy whose read reply lost one cap-hit call record) | falsifier | LP-004 | equivalent |
| 80 | "AC2 contrary": analyze with the patched classify gives outcome contrary and a reason naming parity (now: the same mg_evidence result on the dropped copy) | falsifier | LP-005 | equivalent |
| 86 | "AC3 E13 code opens no file": AST file_reads of every analysis .py is empty (now: the C++ text form over scripts/experiments/e13/*.py, at least one file scanned) | reads | LP-006 | equivalent |
| 87 | "AC3 E13 reads records through the R6-220 loader": analysis.py holds "import corpus" (now: the repository's analysis.py, not the oracle export) | reads | LP-007 | equivalent |
| 91 | "AC3 planted reads detected": 2 reads in the planted copy (now: the C++ text form of file_reads) | reads | LP-008 | equivalent |
| 96 | "the loader's single-reader rule also flags the planted evidence path" (now: the FAIL lines of the cmake scan on the planted root) | reads | LP-009 | equivalent |
| 98 | "repository: no scripts/experiments file names the evidence" (now: the cmake scan on the repository) | reads | LP-010 | equivalent |
