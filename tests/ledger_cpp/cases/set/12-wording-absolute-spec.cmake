# US2-7: an absolute spec_path is refused.
string(JSON doc SET "${doc}" features 835 spec_path "\"${CASE_DIR}/spec836\"")
set(CASE_ARGS wording MG-836 --note "x")
set(EXPECT "REFUSED MG-836: no repository-relative spec_path")
set(EXPECT_UNCHANGED ON)
