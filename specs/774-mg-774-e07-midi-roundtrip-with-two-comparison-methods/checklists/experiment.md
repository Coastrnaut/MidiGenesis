# Experiment and Recorded-Data Requirements Checklist: E07

**Purpose**: requirements quality of MG-774 before tasks (audience: the autonomous feature agent and the lead at merge;
depth: merge gate; scope: this feature, out of scope per P2)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Preregistration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does plan.md `Registered analysis` copy E07's primary metric, analysis plan, stopping rule, exclusion rules and seeds and pinning unchanged? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are weight, family, moves, methods, fallback and support predicate cited from the entry rather than restated? [Traceability, Plan §Registered analysis]
- [x] CHK004 Are all outcome classes defined with dispositions, including why `null` is not used and that `not_run` is a blocker? [Completeness, Spec §FR-006]
- [x] CHK005 Is the pre-freeze MusicXML deviation (RP-169 U1) stated with where it is recorded? [Traceability, Spec §FR-007]
- [x] CHK006 Is every place where the product cannot do what the entry names (decompile path, licence label) stated as a reported mismatch rather than silently dropped? [Consistency, Spec §Assumptions]

## Measures

- [x] CHK007 Are both comparison methods defined precisely enough to compute (what is compared, how differences are counted)? [Clarity, Spec §FR-003]
- [x] CHK008 Is "unreported difference" defined measurably against the drop report (target, track)? [Measurability, Spec §FR-005]
- [x] CHK009 Are the red-team cases RT-C08-2 and RT-C19-2 defined with their upheld rule? [Clarity, Spec §FR-004]
- [x] CHK010 Is the primary's denominator (notes exported over the census) clear? [Clarity, Spec §FR-004]
- [x] CHK011 Are the census units and seeds concrete? [Completeness, Spec §FR-002, Assumptions]

## Recorded data

- [x] CHK012 Is the recorded-plan source (loader, sha256 check, label with model and date) stated? [Traceability, Spec §FR-008]
- [x] CHK013 Is it stated that missing recorded sources or cells are listed and never synthesised? [Completeness, Spec §US2-3]
- [x] CHK014 Is it stated which recorded cells enter (accepted plans only) and how failed cells are treated? [Clarity, Gap]
- [x] CHK015 Is it stated that providers are never pooled? [Consistency, Spec §FR-008]
- [x] CHK016 Are the two X8 plans identified concretely enough to be listed first? [Clarity, Spec §US2]

## Evidence, constraints and acceptance

- [x] CHK017 Are evidence file paths named? [Traceability, Spec §FR-009]
- [x] CHK018 Are exit codes bound to the R6-061 table with verdicts in result.outcome, and exclusions pre-declared? [Consistency, Spec §FR-010]
- [x] CHK019 Are offline, privacy and no-download constraints stated? [Non-Functional, Spec §FR-011]
- [x] CHK020 Is every acceptance scenario traceable to `research.r6_e07` and the dev runs labelled never of record? [Traceability, Spec §SC-004, Divergence note]
- [x] CHK021 Is the Qt-free core constraint and the LLM authorship label of the R6-004 songs stated? [Constraint, Spec §Assumptions]
