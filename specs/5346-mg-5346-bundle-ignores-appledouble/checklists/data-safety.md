# Data Safety Requirements Checklist: A bundle export isn't stopped by a Mac's hidden files beside its own files

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [x] CHK001 Is it defined exactly which hidden files don't count? [Clarity, Spec §FR-001]
- [x] CHK002 Is every other `._` entry given a rule, with examples? [Completeness, Spec §FR-002, §US2]
- [x] CHK003 Is it stated what tells a Mac's file from a person's file of the same name? [Clarity, Spec §Clarifications]
- [x] CHK004 Is it stated that the rule is asked again before and after the exchange of the folders? [Coverage, Spec §FR-003, §Edge Cases]
- [x] CHK005 Does the rule agree with MG-4876, and is the album export named as left out? [Consistency, Spec §Background, §Assumptions]
