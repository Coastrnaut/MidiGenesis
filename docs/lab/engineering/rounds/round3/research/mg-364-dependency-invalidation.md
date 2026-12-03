# MG-364 Dependency invalidation: research notes

Round 3 research note. New source S633 is registered in docs/lab/engineering/research/sources.json and source-register.md (read live
on 2026-11-30 as a read-only page fetch; claims paraphrased). The footprint and lock definitions are reused from
MG-206 and MG-202; S520 (optimistic offline lock, MG-327) remains the basis for stale refusal at approval time.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S633 | GNU make manual | 2.3 How make Processes a Makefile | A target is remade when missing or when a prerequisite is newer; rules the goal does not depend on are skipped. | Declared read sets per task (harmony bars, motifs, locks, notes, constraints, plan) let a change mark only dependent work stale. | Invalidate everything on any change; hash every input. | `test_dependency_invalidation` changeMatrix, candidatesLabelledDurablyAndNotOffered. |

Design notes: default read sets follow the MG-358 kinds (form and review read everything; harmony reads plan,
constraints and locks; motif adds harmony; bass, rhythm, orchestration and expression read harmony, all motifs, locks,
notes and constraints of their region). A candidate also depends on the cells it changed. Labels are append-only
events; the MG-357 lifecycle is unchanged and nothing is re-dispatched here.

Limitations: read sets are declared, so an undeclared dependency is not detected; default sets are deliberately broad
for that reason. Section changes are treated as plan changes. No claim is made about musical quality.
