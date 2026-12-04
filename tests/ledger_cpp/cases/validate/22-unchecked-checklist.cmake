# test_round2_audit.py test_08_unchecked_checklist_item (indented item, after a blank line).
string(JSON _sp GET "${doc}" features 143 spec_path)
file(COPY "${REPO}/${_sp}/" DESTINATION "${CASE_DIR}/spec")
file(GLOB _cl "${CASE_DIR}/spec/checklists/*.md")
list(SORT _cl)
list(GET _cl 0 _first)
file(APPEND "${_first}" "\n\n   * [ ] CHK999 unreviewed\n")
string(JSON doc SET "${doc}" features 143 spec_path "\"${CASE_DIR}/spec\"")
set(EXPECT "MG-144: unchecked item in")
