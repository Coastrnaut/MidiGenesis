# MG-752 (R6-196) governance.r6_studio_client_catalog: the generated wrapper block of scripts/experiments/studio.py
# equals a fresh generation from the live catalog (`midigenesis_ws studio --help --json`), with exactly one wrapper per
# catalogued command; a planted copy with one wrapper removed is reported as differing (exit 1). `cmake -P` with
# -DPYTHON -DREPO -DWORK [-DWS]; read-only on the repository.
include("${CMAKE_CURRENT_LIST_DIR}/client_common.cmake")
mg_cl_need_ws(r6_studio_client_catalog)
execute_process(COMMAND ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen
                        "${PYTHON}" -I "${MG_OP_STUDIO}" client-api check --bin "${BIN}"
                RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
string(JSON equal ERROR_VARIABLE jerr GET "${out}" result equal)
string(JSON n ERROR_VARIABLE jerr2 GET "${out}" result commands)
string(JSON w ERROR_VARIABLE jerr3 GET "${out}" result wrappers)
if(NOT code EQUAL 0 OR NOT equal STREQUAL "ON")
    mg_op_fail("the committed api block differs from a fresh generation (exit ${code}; regenerate with cmake -DCLASS=catalogs -DREASON=TEXT -P cmake/goldens_update.cmake): ${err}")
endif()
if(jerr2 OR NOT n EQUAL w OR n LESS 1)
    mg_op_fail("commands ${n}, wrappers ${w}: expected one wrapper per command")
endif()
# Planted: a copy of studio.py with its first wrapper removed must differ.
file(MAKE_DIRECTORY "${WORK}/planted")
file(READ "${MG_OP_STUDIO}" src)
string(FIND "${src}" "
    @staticmethod
" a)
string(SUBSTRING "${src}" 0 ${a} head)
math(EXPR b "${a} + 1")
string(SUBSTRING "${src}" ${b} -1 tail)
string(FIND "${tail}" "
    @staticmethod
" c)
string(SUBSTRING "${tail}" ${c} -1 tail)
file(WRITE "${WORK}/planted/studio.py" "${head}${tail}")
foreach(f freeze.py stats.py)  # studio.py imports freeze, which imports stats
    file(COPY_FILE "${MG_CL_LIB}/${f}" "${WORK}/planted/${f}")
endforeach()
execute_process(COMMAND ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen
                        "${PYTHON}" -I "${WORK}/planted/studio.py" client-api check --bin "${BIN}"
                RESULT_VARIABLE pcode OUTPUT_VARIABLE pout ERROR_VARIABLE perr TIMEOUT 300)
string(JSON pequal ERROR_VARIABLE jerr GET "${pout}" result equal)
if(NOT pcode EQUAL 1 OR NOT pequal STREQUAL "OFF")
    mg_op_fail("planted missing wrapper: exit ${pcode} equal '${pequal}', expected exit 1 and equal false")
endif()
mg_op_report(r6_studio_client_catalog "${n} commands, ${w} wrappers, block equals a fresh generation; planted removal detected")
