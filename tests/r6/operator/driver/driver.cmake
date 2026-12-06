# MG-752 (R6-196): the scripted, non-LLM session driver. mg_drv_session(<name>) performs what a research session does
# with the scaffold, in the scratch root ${R} of scaffold_common.cmake: `op new-experiment`, fill the draft
# preregistration, list two fixtures (an R6-004 song and the mock provider script), extend run.py with one call on the
# mock provider, `op freeze`, then the runner's `--entry` run on the build's midigenesis_ws (BIN). Sets DRV_RUN_CODE.
function(mg_drv_session name)
    mg_sc_op(n new-experiment ${name})
    mg_op_expect(n 0 - "driver: op new-experiment ${name}")
    mg_sc_fill(${name})
    set(x "${R}/docs/lab/experiments/${name}")
    file(MAKE_DIRECTORY "${R}/fixtures")
    file(COPY_FILE "${MG_CL_SONGS}/main-01.mgl" "${R}/fixtures/main-01.mgl")
    file(COPY_FILE "${MG_CL_MOCKS}/ok.mock.json" "${R}/fixtures/ok.mock.json")
    file(SHA256 "${R}/fixtures/main-01.mgl" h1)
    file(SHA256 "${R}/fixtures/ok.mock.json" h2)
    file(WRITE "${x}/fixtures.json" "{\"fixtures\": [{\"path\": \"fixtures/main-01.mgl\", \"sha256\": \"${h1}\"}]}\n")
    file(READ "${x}/run.py" run)
    string(REPLACE "    (HERE / \"results\").mkdir(exist_ok=True)"
                   "    rows.append({\"mock\": api.lab_retry(client, script=str(ROOT / \"fixtures/ok.mock.json\")).envelope[\"result\"][\"is_mock\"]})\n    (HERE / \"results\").mkdir(exist_ok=True)"
                   run "${run}")
    file(WRITE "${x}/run.py" "${run}")
    # The mock script is a fixture too (listed after the edit so the lint sees it listed).
    file(WRITE "${x}/fixtures.json" "{\"fixtures\": [{\"path\": \"fixtures/main-01.mgl\", \"sha256\": \"${h1}\"}, {\"path\": \"fixtures/ok.mock.json\", \"sha256\": \"${h2}\"}]}\n")
    mg_sc_op(f freeze ${name})
    mg_op_expect(f 0 - "driver: op freeze ${name}")
    mg_sc_runner(r ${name} --bin "${BIN}")
    set(DRV_RUN_CODE "${r_CODE}" PARENT_SCOPE)
    if(NOT r_CODE EQUAL 0)
        mg_op_fail("driver: runner --entry exited ${r_CODE}: ${r_ERR}")
    endif()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()
