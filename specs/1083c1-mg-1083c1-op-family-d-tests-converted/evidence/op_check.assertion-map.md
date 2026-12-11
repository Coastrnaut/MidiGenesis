# Assertion map: tests/r6/r7/op_check.py -> r7_op_harness (MG-1083c1)

Old side: tests/r6/r7/op_check.py at b0fc5a311. New side: tests/r6/r7/op_harness.cpp (`mg_core_tests r7_op_harness`).
Subject unchanged on both sides: `mg_evidence op` (new tool) compared with the pre-MG-963 studio.py of the
evidence.r7_oracle_runner export (oracle). Expected source: H = hand-written constant in the test source, O = the
oracle's own output, C = a fixed comparison self-check (no input). Reach: the mutants of evidence/mutation-run.cmake
whose new run reports the id (see evidence/mutation-log.txt); "subject-only" ids check the evidence tool's absolute
output and are reached only by a change of mg_evidence itself (the oracle mutants cannot change them; the tool-constant
treatment of MG-1083b SC-003).

| Id | Old line | Old check | New check | Expected | Reach |
|----|----------|-----------|-----------|----------|-------|
| OP-001 | 133, 175 | `check(label, o, n)` for every labelled step of both() (record(), replay steps, scaffold steps) | `both()` -> `check("OP-001", ...)`, same labels and same_outputs rule (CRLF as LF, stderr skipped on oracle exit 1) | O | m_verified, m_chain_broken, m_replayed, m_provider, m_unverified, m_scaffold, m_lint |
| OP-002 | 267 | plan.json of session p equal | compareTrees OP-002 filtered to plan.json | O | m_plan_json |
| OP-003 | 268 | planted changed document detected | same constants through sameOutputs | C | self-check |
| OP-004 | 269 | planted changed exit code detected | same constants | C | self-check |
| OP-005 | 278 | session files (SESSION_FILES) equal for s and p | compareTrees OP-005 with the same eight names | O | m_session_json, m_plan_json |
| OP-006 | 282 | blob names equal | sorted blobs/ keys compared | O | m_blob |
| OP-007 | 305 | session.json keys within {bin, program, root, entry} | same set | H | subject-only |
| OP-008 | 310 | no `sk-ant-` and no home/repo/bin/work path (lowercased, three spellings) in recorded files other than session.json | same needles | H | subject-only |
| OP-009 | 313 | no absolute path (ABSOLUTE regex) in those files | absoluteHits(): the same pattern as a scanner (drive letter not after alnum; rooted `/` or `\\` at line start or after `\s"'=([,`) | H | subject-only |
| OP-010 | 329 | verify outputs equal on the five tampered copies per session | check OP-010 on each copy | O | m_verified, m_chain_broken |
| OP-011 | 333 | untouched copy verifies (outcome `verified`) | same; the new verify output of the comparison call is reused (old called the tool a second time; verify is read-only) | H | subject-only |
| OP-012 | 336 | flipped/reordered/dropped/appended copies give `chain_broken` | same | H | subject-only |
| OP-013 | 337 | planted changed transcript byte detected | treeDiff constants | C | self-check |
| OP-014 | 406 | replayed transcript.jsonl, chain-head.txt, replay-scratch/replay-report.json equal | compareTrees OP-014 with the same three names | O | m_verified, m_replayed, m_provider, m_unverified |
| OP-015 | 412 | s-tampered refused with `op.replay.unverified` | same code | H | subject-only |
| OP-016 | 416 | s-blob `replay_mismatch` with step field `files`; s-provider `replay_mismatch` with field `provider` | same | H | subject-only |
| OP-017 | 418 | untouched s replays (`replayed`) | same | H | subject-only |
| OP-018 | 419 | planted changed replay report detected | treeDiff constants | C | self-check |
| OP-019 | 475 | freezing demo3 leaves demo unchanged (add-only), per tool | same tree comparison per tool | O/H | subject-only for the new tool; the old tool's add-only is the oracle's |
| OP-020 | 489 | experiment files equal between the tools | compareTrees OP-020 | O | m_scaffold, m_lint |
| OP-021 | 493 | a lock for the valid draft, per tool | same | H | subject-only |
| OP-022 | 494 | planted changed scaffold byte (CRLF vs LF) detected | treeDiff constants | C | self-check |
| OP-023 | 502 | lint rules exactly the five, files exactly run.py, helper.py, seeded.py (new tool's lock) | same sets | H | subject-only |
| OP-024 | 506 | the two `freeze lintdemo` stdout lists equal between tools (two entries) | same | O | m_lint, m_scaffold |
| OP-025 | 508 | the two lintdemo freeze outputs differ (repository domain) | same | O | subject-only |
| OP-026 | 512 | a changed lint finding (line + 1) detected | canon(lint) vs moved through sameOutputs | C | self-check |
| OP-027 | 102 | missing MG_R7_ORACLE_RUNNER stops the run (exit 1, message naming it) | Exit{1, ...} on stderr | H | contract (harness-cli.md) |
| OP-028 | 108 | each re-pointed oracle line present exactly once | count == 1 per line, Exit{1} | H | contract |
| OP-029 | 529 | `--bin` required except for new-experiment | Exit{1} | H | contract |
| OP-030 | 185 | planting the runner root fails loudly | Exit{1} with freeze.py output | H | contract; the root equality is shown in evidence/root-compare.txt (FR-008) |

Dropped assertions: none. Additional new behaviour: none (the pass line, FAIL lines and exit codes are the old ones;
the problem text now starts with its id).

## Mutation results (evidence/mutation-log.txt, -2, -3)

52 old/new verdict pairs, 52 agree: the unmutated export and 11 mutants x 4 cases (mutation-log.txt: base and 8
mutants; mutation-log-2.txt: m_session_json and m_blob, plus a first m_plan_json whose CMake escape made the oracle a
syntax error, so every case failed on both sides; mutation-log-3.txt: m_plan_json as intended). m_secret (the refusal
message text) changes no compared output on either side (the message is not in the op output) and reaches no id; both
sides pass. Every oracle-reachable id (OP-001, 002, 005, 006, 010, 014, 020, 024) is caught by at least one mutant.
