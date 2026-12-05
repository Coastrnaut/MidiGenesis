# Research: MG-869 (reduced)

## R1 Where the remaining Python and PowerShell lives (inventory at c325a0463)
- Decision: classify every tracked .py/.ps1 into permanent places, MG-866 folders, MG-869b files and MG-869c (port)
  files; nothing unexplained.
- Rationale: the guard must pass on the tree while making every pending file visible.
- Alternatives: allowlist tests/scripts/ as a folder (rejected: new harnesses would slip in; owner C++-first rule).

## R2 premerge_check.py
- Decision: stays until MG-869b (lead decision, reversible).
- Rationale: `scripts/ledger.py lint` imports it for frozen-part findings; deleting it breaks `ledger.py lint` and the
  lint differentials that MG-869b converts.
- Alternatives: delete now and make the lint differentials verdict-only (rejected: that is MG-869b's conversion work).

## R3 repo_files.py
- Decision: private copy in tests/r6/holdout_sealed/ (MG-866 folder).
- Rationale: its only importer is an MG-866 harness; scripts/ gets clean now, MG-866 removes both.

## R4 Retired-test record
- Decision: new page retired-checks-mg869.md.
- Rationale: governance.r6_retired_checks_recorded pins the 17 MG-867 names and a scripts/*.py script column.

## R5 Docs rule location
- Decision: part of the same guard subcommand.
- Rationale: one test keeps both halves of the close (no new Python, no doc naming a deleted script).
