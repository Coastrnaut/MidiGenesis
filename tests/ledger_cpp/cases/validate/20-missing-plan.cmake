# test_round2_audit.py test_06_missing_plan: a private copy of MG-144's spec directory without plan.md.
string(JSON _sp GET "${doc}" features 143 spec_path)
file(COPY "${REPO}/${_sp}/" DESTINATION "${CASE_DIR}/spec")
file(REMOVE "${CASE_DIR}/spec/plan.md")
string(JSON doc SET "${doc}" features 143 spec_path "\"${CASE_DIR}/spec\"")
set(EXPECT "MG-144: spec directory lacks plan.md")
