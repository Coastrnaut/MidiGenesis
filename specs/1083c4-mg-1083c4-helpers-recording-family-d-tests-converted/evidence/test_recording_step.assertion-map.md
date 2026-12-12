# Assertion map: tests/r6/r7/test_recording_step.py (research.r7_recording_step)

Old file: tests/r6/r7/test_recording_step.py at 54068e442 (lines unchanged by the residual mode of 05a0d28e3).
New: tests/r6/r7/recording_harness.cpp (RS ids) and the residual tests/r6/r7/test_recording_step.py --run (RR ids).
Expected values: H = hand-written in the new source, F = the run's own files, B = the evidence tool's comparison file.

| Old line | Old check | New id | Side | Expected |
|---------:|-----------|--------|------|----------|
| 52 | planted re-freeze exit 0 | RS-001 | compiled | H (exit 0) |
| 56 | planted dry run exit 0 | RS-002 | compiled | H (exit 0) |
| 71 | calls = studio_calls = listing = files >= 4 | RS-003 | compiled | H (>= 4), F |
| 74 | manifest recorded block count and index | RS-004 | compiled | H (`recorded/index.jsonl`), F |
| 76 | manifest index_sha256 | RS-005 | compiled | F (sha256 of the index) |
| 78 | no new _sha256 identity field | RS-006 | compiled | H |
| 82 | listing path `recorded/call-NNNN.json` and call number | RS-007 | compiled | H (format) |
| 83 | listing seq = attempt seq | RS-008 | compiled | F |
| 84 | listing run id = block run id | RS-009 | compiled | F |
| 85 | listing sha256 = file sha256 | RS-010 | compiled | F |
| 86 | attempt envelope_sha256 = listing sha256 (null when empty) | RS-011 | compiled | F |
| 87 | listing argv = [program, studio, args...] and exit | RS-012 | compiled | H (`studio`), F |
| 89 | no absolute path in argv | RS-013 | compiled | H (rule) |
| 90-91 | a recorded file is a JSON envelope (json.loads raised) | RS-014 | compiled | H |
| 92 | call order info, info, stats paired, stats proportion | RS-015 | compiled | H |
| 95 | outcome support, read_back = listed = listing | RS-016 | compiled | H (`support`), F |
| 97 | no technical failure | RS-017 | compiled | H |
| 98 | two statistics input files | RS-018 | compiled | H (2) |
| 117-141 | five refusals: read_recorded refuses with the reason | RR-001 | residual | H (reason words) |
| 139 | Context.recorded logs one technical_failure line | RR-002 | residual | H (line shape) |
| 142 | the clean copy reads | RR-003 | residual | F |
| 150 | identical call logs give None | RR-004 | residual | H |
| 153 | planted extra call reported at position 2 | RR-005 | residual | H |
| 156 | planted reordered call reported at position 2 | RR-006 | residual | H |
| (new) | the residual ran and printed its OK line | RS-019 | compiled | H (pass line) |
| 176 | equiv run exit 0 | RS-020 | compiled | H (exit 0) |
| 182 | verdict identical, or only the chore C37 addition | RS-021 | compiled | H (C37 rule), B |
| 189 | call lines without seq equal, >= 1 | RS-022 | compiled | B (both run folders) |
| 190 | new side recorded every call | RS-023 | compiled | B |
| 193 | equiv run left run folders | RS-024 | compiled | H |
| 214-219 | pass line `r7_recording_step: OK (...)` | pass line | compiled | H (byte-equal) |

RS-000 (new): a harness exception (for example the planted freeze in the shared port raising) is reported as a failure
instead of a crash; the old test crashed with a traceback (also a failure).

## Reach

From evidence/mutation-log.txt (T008, runner mutants of run_experiment.py in scratch clones) and
evidence/mutation-log-partd.txt (T009, paired expected-value mutants of part d). Every tree agrees (same verdict on both sides).

| Mutant | Old | New | New ids reached |
|--------|-----|-----|-----------------|
| base | pass | pass | - |
| m_listing_path | pass | pass | - (not reachable from the dry run: both sides tolerate it) |
| m_listing_hash | pass | pass | - (as above) |
| m_index_hash | pass | pass | - (as above) |
| m_argv | pass | pass | - (as above) |
| m_hash_refusal | fail | fail | RR-001, RR-002, RS-019 |
| m_tf_source | fail | fail | RR-002, RS-019 |
| m_reordered | fail | fail | RR-006, RS-019 |
| PR1 verdict word (paired) | fail (1) | fail (1 of 48) | RS-021 |
| PR2 call order (paired) | fail (1) | fail (1 of 48) | RS-015 |

The four surviving runner mutants survive on both sides alike: no check the old test had is lost.
