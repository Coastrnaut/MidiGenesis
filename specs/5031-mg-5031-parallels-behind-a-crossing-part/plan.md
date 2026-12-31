# Implementation Plan: a true parallel is found when a third part crosses it (MG-5031)

**Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

After the pairing by height, the metric reading also follows the parts and adds the parallels that the pairing misses.

## Technical Context

C++20, Qt-free core (`src/analysis`). No storage, no provider, no new option. Tests: `backlog.mg_5031.third_part_crosses` and `backlog.mg_5031.proposal_still_accepted` (new);
`backlog.mg_4190.*` and `core.r6_theory_voice_consistency` (the sum leaves out findings with `by_part`).

## Constitution Check

- Qt-free core: PASS. Offline, nothing sent: PASS.
- Earlier values stay: the formula of voice.parallel_perfect_rate, its observations and its baseline file aren't touched. PASS.
- Golden files: none changes. PASS. After the design: unchanged.

## Design

1. `parallelByPart` in src/analysis/metric_voice_findings.cpp: takes what each pitched track sounds at every onset, keeps the tracks with
   one pitch of their own at both onsets, and returns the pairs in parallel motion whose places in the height order changed (FR-001).
   A pair whose places stayed is already found by the formula's own pairing (FR-002).
2. `checkVoiceLeadingMetric` adds them as findings of the two existing rules, with `by_part` and the places before and after in the
   evidence (FR-003). `observations` and `counted` aren't touched (FR-004).
3. The sounding notes of each track are worked out once for the song, not at each onset.
4. Readers: `studio theory check` shows the findings. `voiceFindings` in src/workspace/merge_conflicts.cpp leaves the marked ones out;
   merges, AI proposals, AI runs and edits applied again all read through it (FR-006). src/analysis/voice_details.cpp reads only the
   leading tones.
5. docs/cli/README.md, row `studio theory check` (FR-005).
