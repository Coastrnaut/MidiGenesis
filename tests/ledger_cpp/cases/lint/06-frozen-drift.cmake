# US3-3 (test_spec_frozen.py): passed Round 6 features whose gated revision predates their spec folder (FROZEN-DRIFT,
# MG-836 at the root commit), is null (MG-828) or does not exist (MG-829): NO-REVISION.
file(WRITE "${CASE_DIR}/before.json" "${doc}")
execute_process(COMMAND git -C "${REPO}" rev-list --max-parents=0 HEAD OUTPUT_VARIABLE _roots
    OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REPLACE "\n" ";" _roots "${_roots}")
list(GET _roots 0 _root)
string(JSON doc SET "${doc}" features 835 source_revision "\"${_root}\"")
string(JSON doc SET "${doc}" features 827 source_revision null)
string(REPEAT "0" 40 _zeros)
string(JSON doc SET "${doc}" features 828 source_revision "\"${_zeros}\"")
set(CASE_ARGS lint --before "${CASE_DIR}/before.json")
set(EXPECT "FROZEN-DRIFT MG-836")
