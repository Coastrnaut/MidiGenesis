# test_round2_audit.py test_07_unchecked_task.
string(JSON _sp GET "${doc}" features 143 spec_path)
file(COPY "${REPO}/${_sp}/" DESTINATION "${CASE_DIR}/spec")
file(APPEND "${CASE_DIR}/spec/tasks.md" "\n- [ ] T999 unfinished work\n")
string(JSON doc SET "${doc}" features 143 spec_path "\"${CASE_DIR}/spec\"")
set(EXPECT "MG-144: unchecked item in tasks.md")
