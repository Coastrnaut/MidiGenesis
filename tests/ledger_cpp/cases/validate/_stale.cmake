# Shared setup of the stale-evidence cases 28-31 (not a case: the test registration globs [0-9]*.cmake only).
# MG-327 (feature index 326) is planted as gated at the repository's root commit, where its spec folder did not exist
# yet, so spec.md/plan.md changed after the gated revision (test_round2_audit.py test_05_stale_spec) and spec.md is
# missing at that revision (test_ledger_wording.py). Sets STALE_REV and STALE_SPEC.
string(JSON _sp GET "${doc}" features 326 spec_path)
execute_process(COMMAND git -C "${REPO}" rev-list --max-parents=0 HEAD
    OUTPUT_VARIABLE _roots OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REPLACE "\n" ";" _roots "${_roots}")
list(GET _roots 0 STALE_REV)
string(JSON doc SET "${doc}" features 326 source_revision "\"${STALE_REV}\"")
set(STALE_SPEC "${_sp}")
