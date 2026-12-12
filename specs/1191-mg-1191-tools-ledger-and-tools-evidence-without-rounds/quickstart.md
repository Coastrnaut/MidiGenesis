# Quickstart: check MG-1191

1. Build Release through the build token; no new warning.
2. Compare each before/after pair in `evidence/` (test list, validate, bind lookups, reports, summary): identical,
   except help text, which shows the new names with the old ones marked.
3. Alias check: for each row of `evidence/aliases.tsv`, run old and new spellings on the same input in a temporary
   copy of the ledger; outputs and exit codes equal.
4. Targeted tests through the test token: `ledger_cpp.`, `evidence.`, `^(governance|docs)\.`; all pass with no
   expected file changed.
5. `mg_repo_check round-wording --summary`: area live lines equal kept-lines rows not marked `other-meaning`;
   `governance.no_round_wording` passes; `mg_ledger registration-unchanged --base <before>` passes.
