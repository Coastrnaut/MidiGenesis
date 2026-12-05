# US2-3: a passed feature whose spec folder (a scratch copy named by an absolute spec_path) has an unticked checklist
# item: `set ID pass` is refused with the validator's message.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
string(JSON _sp GET "${doc}" features 835 spec_path)
file(COPY "${REPO}/${_sp}/" DESTINATION "${CASE_DIR}/spec836")
file(APPEND "${CASE_DIR}/spec836/checklists/requirements.md" "\n- [ ] planted open item\n")
string(JSON doc SET "${doc}" features 835 spec_path "\"${CASE_DIR}/spec836\"")
set(CASE_ARGS set MG-836 pass)
set(EXPECT "REFUSED MG-836: unchecked item in requirements.md")
set(EXPECT_UNCHANGED ON)
