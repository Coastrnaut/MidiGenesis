# US1-5: the manifest does not exist (FileNotFoundError).
set(CASE_ARGS record MG-836 "${CASE_DIR}/no-such-manifest.json")
set(EXPECT_EMPTY_STDOUT ON)
set(EXPECT_UNCHANGED ON)
