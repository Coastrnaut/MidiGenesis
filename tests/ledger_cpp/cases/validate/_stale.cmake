# Shared setup of the stale-evidence cases 28-31 (not a case: the test registration globs [0-9]*.cmake only).
# MG-144 is gated at the parent of the commit that first added its spec.md, so spec.md changed after the gated
# revision (test_round2_audit.py test_05_stale_spec). Sets STALE_REV and STALE_SPEC.
string(JSON _sp GET "${doc}" features 143 spec_path)
execute_process(COMMAND git -C "${REPO}" log --format=%H --reverse -- "${_sp}/spec.md"
    OUTPUT_VARIABLE _log OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REPLACE "\n" ";" _log "${_log}")
list(GET _log 0 _first)
execute_process(COMMAND git -C "${REPO}" rev-parse --verify --quiet "${_first}^"
    OUTPUT_VARIABLE STALE_REV OUTPUT_STRIP_TRAILING_WHITESPACE)
string(JSON doc SET "${doc}" features 143 source_revision "\"${STALE_REV}\"")
set(STALE_SPEC "${_sp}")
