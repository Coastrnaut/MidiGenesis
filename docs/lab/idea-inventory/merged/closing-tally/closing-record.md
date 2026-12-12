# Full review: closing record

- MAIN_SHA: be1282b8ae5e32a914469a02dd8df9c008520f7f. It is the merge of review/ledger-final3, f3adbbdff.
- REVIEW_SHA: 17a3ed0176b9df978bc9bd0eafe369b07ee0506f, the review/discovery inputs folded.
- Research promotion reference: 0ca728fb8, research/split-ledger. It changes docs/lab/paper/ledger.json only (RP-259..RP-777).
- Files on main: .autonomy/ledger.json, README.md status line, backlog.md, plan.md, feature-evidence.md, owner-review.md, ledger-append.json, docs/lab/paper/ledger.json. No review artifact.

## Engineering ledger
- 3,427 ids: pass 1,014, blocked 3, pending 2,410. No existing id changed state.
- No recorded, passed or Round 6 manifest record changed in any field.
- 2,147 new ids, MG-1287..MG-3433. key-to-mg.tsv maps every batch key to its id. By batch:
  - alloc-final.tsv: 1,990 rows.
  - alloc-recorded.tsv: 21 ids for residuals on gate-recorded MGs (rule 8).
  - alloc-extra.tsv: 90 ids for work the fold had dropped (anti-join).
  - alloc-r6manifest2.tsv: 46 ids for residuals on Round 6 manifest records.
    - Those records must keep their manifest acceptance and notes (governance.round6_migration).
    - MG-776's residual id has no predecessor link, per holdout rule HF-013.
- 339 acceptance amendments on pending ids (amend-final3.tsv).
- Trace notes on pending or new ids only: notes-final3.tsv (553) and notes-r6trace.tsv (46).
  - Notes aimed at recorded records moved to the new id carrying that MG's work. Where there was none, they're in no-trace-recorded-notes.tsv.
- Anti-join: 0. Every item with a verdict is traced in the ledger, or listed in no-trace.tsv with a reason.
- Checks on f3adbbdff, gated mg_ledger: validate "ledger valid", lint 0, evidence, owner-review, backlog --check.
  - Governance/docs ctest: 473 of 474 pass. The one failure is governance.r6_evidence_build_record (EBR-007, pre-existing on main, waived).

## Lead fixes applied during the finish (scripts in closing/)
- fill-empty-ac.awk: 123 empty acceptances filled from the reviewed residual or the promise text.
- fix-amend.py: 47 empty amend texts filled; amends on gate-recorded or absent targets moved to new ids.
- relocate-notes.py: notes off frozen records.
- fix-r6manifest.py: Round 6 manifest records.
- trace.py: anti-join placement.

## Open lists
- Owner-decision blockers: on the allocated ids, as `blocker: owner decision`. See fold-report.
- Rebind candidates: R-IDEA-43812 to MG-625, R-IDEA-40222 to MG-702, 4005 to the evidence build-record test. Listed, not applied.
- research-only.tsv: removed from engineering.
- Conflicts: 693, informational only. The stricter-verdict rule decided each, and the losing verdict is noted in full-review.tsv.

## Correction 2026-12-12 (Codex 11.7.185)
- no-trace.tsv: 280 rows, 280 distinct item ids. Reconciliation:
  - 174 have a frozen target (gate-recorded or Round 6 manifest record). Every one is named in the 89 notes of no-trace-recorded-notes.tsv (overlap 174 of 174), so their trace lives there, not in the ledger.
  - 106 have no ledger trace by design: 48 companion evidence only (Codex handoff-2), 31 fits with no ledger change (RP, DRAFT or PG targets), 19 provisional already_met, 6 holdout_sealed, 2 research_only.
  - Since this correction, 1 of the 280 (NA-0602) is traced on main as MG-3443.
- no-trace.tsv now has typed columns: item_set, item_id, verdict, source, target, reason. The verdict cell holds a verdict token only.
- Nine rows were fixed. Two Codex handoff-2 rows had their assertion text sitting in the verdict cell:
  - NA-0602 is now partial on MG-609, with the residual allocated as MG-3443.
  - NA-0866 is now covered on MG-887.
  - RR15-0018 and RR18-0007 are not_delivered, with pending destinations MG-1096 and MG-1159. They were wrongly listed as provisional already_met.
  - Five rows had reviewer prose in the verdict cell. The prose now goes in the reason.
- Also realigned: 12 more misaligned Codex handoff-2 covered rows on main reported partial or new_r8_needed. Each residual was added as acceptance on its Round 8 id (main c50aa4b24): MG-2410, 2589, 2603, 2678, 2695, 2710, 2711 and 2770.
