old: tests/r6/corpus/test_corpus_loader.py assertions: 49 new: tests/r6/corpus/corpus_loader_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/governance/CMakeLists.txt, same block; registered with mg_r7_converted_test on the mg_core_tests runner; TIMEOUT 300 and PASS_REGULAR_EXPRESSION "corpus loader: OK" kept)

Counting rule: one site per `self.assert*` call (49 sites); a call inside a loop (line 126 over the records, line 196
over prompts and attributes) is counted once; `assertRaises` blocks (141, 164, 175) count as one site each. Subject:
the old test imported scripts/experiments/corpus.py in process (`L.load`, `L.main`, `L.holdout_hash_ok`,
`L.single_reader_violations`); the new program runs `midigenesis_studio_core studio corpus read|census|attributes`
(MG-913) as subprocesses on the same fixture tree (corpus_fixture_tree), recomputes the holdout prompt hash with the
test-only sha256, and runs the single-reader scan tests/governance/r7/corpus_single_reader_test.cmake with `cmake -P`.
Rows where the refusal is now a CLI error envelope (exception class, exit code 2, `corpus: refused:` text) are
`equivalent` and say what differs. Every check runs (no stop at the first failure); "corpus loader: OK" only when all
pass.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 101 | record ids unique: `len(ids) == len(set(ids))` (new also requires the read to succeed and at least one record) | clean | LD-001 | equivalent |
| 103 | 4 cell records | clean | LD-002 | exact |
| 105 | accepted cell `(grade, reason, plan_sha256_ok) == ("bindable", None, True)` | clean | LD-003 | exact |
| 106 | cell label "recorded claude-opus-5-5 2026-12-01" | clean | LD-004 | exact |
| 107 | failed cell reason "status_failed" | clean | LD-005 | exact |
| 109 | A4 reason "a4_refinement_not_replayable" | clean | LD-006 | exact |
| 110 | A4 shares_plan_with the claude-direct-mgl cell | clean | LD-007 | exact |
| 112 | 3 call records | clean | LD-008 | exact |
| 113 | call #3 reason "no_result" | clean | LD-009 | exact |
| 114 | call #1 label "recorded claude-opus-5-5 2026-12-01" | clean | LD-010 | exact |
| 116 | census accepted_plans.by_arm == {claude-direct-mgl: 1, claude-tools: 1} | clean | LD-011 | exact |
| 117 | census hash_mismatches == [] | clean | LD-012 | exact |
| 119 | fx-claude duplicates_collapsed == 1 | clean | LD-013 | exact |
| 120 | a4 sharing_mgl_sha256_with_claude_direct_mgl == 1 | clean | LD-014 | exact |
| 122 | output caps (cap_stops, at_or_above_default, censored_below_default, calls_with_result) == (2, 1, 1, 2) | clean | LD-015 | exact |
| 124 | verdict_rt_c12_1 == "upheld" | clean | LD-016 | exact |
| 126 | FR-012: no record carries request_id (loop) | clean | LD-017 | exact |
| 134 | identical duplicate: the cell id appears once | planted | LD-018 | exact |
| 135 | identical duplicate: duplicates_collapsed == 2 | planted | LD-019 | exact |
| 141 | conflicting duplicate raises `L.ConflictingDuplicate` (now: the `studio corpus read` call is refused, envelope not ok) | planted | LD-020 | equivalent |
| 143 | exception text names "call:T/claude#1@" (now: the CLI error message names it) | planted | LD-021 | equivalent |
| 145 | `corpus.py records` exit 2 (now: the studio CLI exits non-zero) | planted | LD-022 | equivalent |
| 146 | stdout empty, nothing yielded (now: no result in the envelope) | planted | LD-023 | equivalent |
| 147 | stderr holds "corpus: refused:" (now: error code starts with studio.validation.corpus) | planted | LD-024 | equivalent |
| 154 | hash mismatch `(grade, reason, plan_sha256_ok) == ("unbindable", "mgl_sha256_mismatch", False)` | planted | LD-025 | exact |
| 156 | census hash_mismatches lists the changed plan path | planted | LD-026 | exact |
| 157 | accepted_plans.by_arm == {claude-tools: 1} | planted | LD-027 | exact |
| 158 | the mismatched cell id appears once | planted | LD-028 | exact |
| 164 | unknown source kind raises `L.UnknownSource` (now: the read is refused, envelope not ok) | planted | LD-029 | equivalent |
| 166 | exception text names "mystery" (now: the CLI error message names it) | planted | LD-030 | equivalent |
| 168 | `(rc, out) == (2, "")` (now: non-zero exit and no result in the envelope) | planted | LD-031 | equivalent |
| 169 | stderr names "mystery" | planted | LD-032 | exact |
| 175 | missing source path raises `L.UnknownSource` (now: the read is refused with no result) | planted | LD-033 | equivalent |
| 180 | unlisted_recorded_dirs == ["ev/MG-286/real-other"] | planted | LD-034 | exact |
| 187 | tuning sidecar ids P001..P030 | sidecars | LD-035 | exact |
| 188 | holdout sidecar ids P031..P040 | sidecars | LD-036 | exact |
| 189 | 30 tuning prompts with a key tonic | sidecars | LD-037 | exact |
| 190 | metres == {P021: 6/8, P028: 7/8} | sidecars | LD-038 | exact |
| 191 | 10 holdout prompts with a key tonic | sidecars | LD-039 | exact |
| 196 | every attribute source is "text" or "hint" (loop) | sidecars | LD-040 | exact |
| 197 | every key_tonic source is "text" (loop) | sidecars | LD-041 | exact |
| 198 | holdout sidecar holdout_hash_ok is true | sidecars | LD-042 | exact |
| 202 | `corpus.py attributes --check` exit 0 (now: `studio corpus attributes` ok, exit 0, outcome "equal") | sidecars | LD-043 | equivalent |
| 213 | planted hand edit: `attributes --check` exit 1 (now: outcome "differs") | sidecars | LD-044 | equivalent |
| 214 | output names prompt_attributes.json | sidecars | LD-045 | exact |
| 219 | `L.holdout_hash_ok(REPO)` is true (now: recomputed with the test-only sha256 over the LF-normalised prompts) | sidecars | LD-046 | equivalent |
| 227 | a changed holdout prompt makes `holdout_hash_ok` false (same recomputation) | sidecars | LD-047 | equivalent |
| 234 | `L.single_reader_violations(REPO) == []` (now: corpus_single_reader_test.cmake on the repository, no FAIL line and exit 0) | reader | LD-048 | equivalent |
| 244 | planted readers == [e02/split.py, e13/mine.py] (now: the FAIL lines of the cmake scan on the planted root) | reader | LD-049 | equivalent |
