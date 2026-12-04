# US2-1: pass -> pass with a note (the full validator accepts the feature; the note is appended).
set(CASE_ARGS set MG-836 pass --note "lead note: planted")
set(EXPECT "MG-836: pass -> pass")
set(EXPECT_EXIT 0)
