# Acceptance Requirements Quality Checklist: MG-3628

**Purpose**: Requirements quality for independent acceptance and the stage-4 sound decision (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

## Thresholds and identity

- [x] CHK001 Are the pass thresholds stated numerically, including how exact ties are treated? [Clarity, Spec FR-2, Edge cases]
- [x] CHK002 Is it explicit that both gains are measured against both the step and the trusted original? [Completeness, Spec FR-2, Scenario 2]
- [x] CHK003 Are the identity rules (hook intervals and timing, 15 ms non-hook limit, attack identity) stated with numbers? [Clarity, Spec FR-3]
- [x] CHK004 Is independence defined (separate process, files on disk, recorded contract only)? [Clarity, Spec FR-1]

## Sound decision

- [x] CHK005 Are the audibility thresholds of decision 110 written out? [Completeness, Spec FR-5]
- [x] CHK006 Is the outcome with missing host evidence defined as pending, distinct from pass and measured failure? [Consistency, Spec FR-6, SC-3]

## Records and coverage

- [x] CHK007 Are the separate title states named and is the installed state protected? [Completeness, Spec FR-7, SC-3]
- [x] CHK008 Are each non-pass verdict and its cause covered by a named fixture? [Coverage, Spec SC-1, SC-2]
- [x] CHK009 Is the one-ID rule and the handling of corrections stated? [Clarity, Spec FR-4]
- [x] CHK010 Are dependencies on MG-3621, MG-3624, MG-3625, MG-3607, MG-3627, MG-3608 and F27 documented? [Dependencies, Spec Assumptions]
