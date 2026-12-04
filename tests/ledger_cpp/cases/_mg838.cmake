# Shared helpers of the MG-838 (R6-262) record, set and lint cases (not a case: the registrations glob [0-9]*.cmake).
# Feature indices are fixed (MG-N is features N-1): MG-327 (326) and MG-836 (835) are passed features that never
# reopen; MG-828 (827) and MG-829 (828) are passed Round 6 features; MG-869 (868) is planted pending so no case
# depends on the ledger's live progress.

# Plant features <index> as a fresh pending record (no checks, evidence, revision or start).
macro(mg838_plant_pending index)
    string(JSON doc SET "${doc}" features ${index} state [["pending"]])
    string(JSON doc SET "${doc}" features ${index} checks "[]")
    string(JSON doc SET "${doc}" features ${index} evidence "[]")
    string(JSON doc SET "${doc}" features ${index} source_revision null)
    string(JSON doc SET "${doc}" features ${index} started_utc null)
    string(JSON doc SET "${doc}" features ${index} attempts 0)
endmacro()

# MG838_MANIFEST: absolute path of the recorded gate manifest of MG-836 (its first evidence entry, committed).
string(JSON _mg838_rel GET "${doc}" features 835 evidence 0)
set(MG838_MANIFEST "${REPO}/${_mg838_rel}")
if(NOT EXISTS "${MG838_MANIFEST}")
    message(FATAL_ERROR "_mg838.cmake: the recorded gate manifest ${MG838_MANIFEST} does not exist")
endif()
