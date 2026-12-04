# MG_PLAN_PATH: a copy of the active plan where MG-830's dependency line drops MG-652.
file(READ "${REPO}/docs/lab/engineering/autocreator.md" _plan)
string(REPLACE "**Dependency:** MG-644, MG-651, MG-652. **Spec slug:** mg-830-"
               "**Dependency:** MG-644, MG-651. **Spec slug:** mg-830-" _plan2 "${_plan}")
if(_plan2 STREQUAL _plan)
    message(FATAL_ERROR "37-plan-path-override: MG-830's dependency line was not found in the active plan")
endif()
file(WRITE "${CASE_DIR}/autocreator.md" "${_plan2}")
set(CASE_ENV "MG_PLAN_PATH=${CASE_DIR}/autocreator.md")
set(EXPECT "MG-830: predecessors ['MG-644', 'MG-651', 'MG-652'] differ from plan ['MG-644', 'MG-651']")
