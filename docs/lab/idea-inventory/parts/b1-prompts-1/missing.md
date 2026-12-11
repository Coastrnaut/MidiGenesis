# Part b1-prompts-1: missing and partly done ideas

Scope: docs/lab/round6/prompts.md lines 1-8900 at 58868b246 (preamble, index, sections R6-001 to R6-141). Ids R-IDEA-1000..1131. Full rows are in ideas.tsv.

## Evidence pipeline built but not recorded

- R-IDEA-1064..1071, R-IDEA-1074 (R6-076 run-all, R6-077 journal, R6-078 self-check, R6-079 bundle, R6-080 clean room, R6-081 lineage, R6-082 tables, R6-083 drift check, R6-090 evidence pack). The commands and their tests exist (scripts/experiments/README.md:9 and :19, tools/evidence/tables.h, tools/evidence/release.cpp). Their ledger records MG-786, 789, 790, 791, 795, 796, 821, 824 and 826 are still pending. They wait for the run on the frozen evidence build, not for more code.

## Agent working rules kept only in the prompt

- R-IDEA-1113: build at below-normal priority with 8 jobs, the `call exit` wrapper and the test-count check before the final run. The priority rule is in CLAUDE.md, but nothing checks the test count (`ctest -N` total equal to the named tests). A small check in the gate or premerge step would catch a feature whose regex matches fewer tests than it names.
- R-IDEA-1116: the blocker rule (stop after three failed repairs of the same failure, with resume instructions). CLAUDE.md parks real blockers but does not have the three-attempt limit.
- R-IDEA-1117: the fixed final report format. It is only a template, and no tool reads or checks it.

## Optional extensions outside the Round 6 pass

These were deferred on purpose. Each one needs an owner decision, a download, rights or spend.

- R-IDEA-1125: a cross-toolchain or second-machine arm for the E01 determinism census and the clean-room check. Linux and macOS CI exist now, so a registered cross-platform E01 arm may be cheap to add later.
- R-IDEA-1126: a power-cut arm for E08. Only process kill is simulated.
- R-IDEA-1127: a third-party MIDI reader as a third comparison method for E07.
- R-IDEA-1128: OS packet capture (pktmon or ETW) for the egress checks. This needs elevated rights. Polling the connection table out of process stays the primary method.
- R-IDEA-1129: a detached owner-key signature on the evidence bundle. The bundle is hashed but not signed.
- R-IDEA-1131 (partly done): live Claude or Qwen providers through the studio CLI, and live arms for E29 and E34. The studio CLI still refuses real providers. Paid runs happen only in the separate real_validation lanes.
