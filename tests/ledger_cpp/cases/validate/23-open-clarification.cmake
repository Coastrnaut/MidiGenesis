# test_round2_audit.py test_09_open_clarification.
string(JSON _sp GET "${doc}" features 143 spec_path)
file(COPY "${REPO}/${_sp}/" DESTINATION "${CASE_DIR}/spec")
file(APPEND "${CASE_DIR}/spec/spec.md" "\n- [NEEDS CLARIFICATION: open question]\n")
string(JSON doc SET "${doc}" features 143 spec_path "\"${CASE_DIR}/spec\"")
set(EXPECT "MG-144: open [NEEDS CLARIFICATION] marker in spec.md")
