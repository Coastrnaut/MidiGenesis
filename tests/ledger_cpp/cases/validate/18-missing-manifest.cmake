# test_round2_audit.py test_04_missing_manifest, changed by the owner 2026-12-05: .autonomy/evidence/ is local only (not
# in git). A recorded manifest that is not available locally is counted in an info line, and the checks of its run are
# not cross-checked here; MG-144's manifest is renamed to one that never exists in its own run folder.
string(JSON _m GET "${doc}" features 143 evidence 0)
string(REPLACE "manifest.json" "manifest-not-here.json" _m "${_m}")
string(JSON doc SET "${doc}" features 143 evidence "[\"${_m}\"]")
set(EXPECT "info: local evidence not available for")
set(EXPECT_EXIT 0)
