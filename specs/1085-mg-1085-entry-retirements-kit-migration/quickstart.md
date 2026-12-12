# Quickstart: check MG-1085

1. `mg_evidence entry retired --root . --verify-history`: every row ok.
2. Through the test token: `ctest -R "^evidence\.r8_(crosswalk|retired_history|kitop_|recovery_no_resend)"`; all pass.
3. `mg_evidence kit operations` lists the six `entry_e..` operations with their source entries.
4. `mg_ledger registration-unchanged --base <before>` passes; `git diff --stat <before>` shows no change to
   `frozen.json`, `.autonomy/`, gated `specs/` folders or holdout paths.
