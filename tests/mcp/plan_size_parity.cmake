# MG-1709 (CAP-0254 AC-2): CLI half of backlog.cap_0254.ac02_plan_size_limit_parity. Writes three plans into WORK
# (at-limit: exactly 262144 bytes; over-limit: 262145 bytes; multibyte: over the limit in bytes but under it in
# characters), runs `midigenesis mgl validate` and `midigenesis mgl format` on each (stdout NAME.out, stderr NAME.err,
# exit code NAME.rc), then runs plan_size_parity_check, which sends the same bytes to the MCP tools mgl.validate and
# mgl.format in process and compares. Offline; no provider, no network.
#   cmake -DEXE=<midigenesis> -DRUNNER=<mg_core_tests> -DPLAN=<examples/morning_canon.mgl> -DWORK=<dir>
#         -P tests/mcp/plan_size_parity.cmake
cmake_minimum_required(VERSION 3.25)
foreach(v EXE RUNNER PLAN WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "plan_size_parity.cmake: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# The example plan plus one comment line `// <pad>`, padded so the file has exactly `total` bytes. The size is measured
# on disk after a first write, because file(WRITE) on Windows may write each line end as CR LF.
file(READ "${PLAN}" base)
function(write_padded name total)
    set(path "${WORK}/${name}.mgl")
    file(WRITE "${path}" "${base}// \n")
    file(SIZE "${path}" empty_bytes)
    math(EXPR pad "${total} - ${empty_bytes}")
    string(REPEAT "x" ${pad} fill)
    file(WRITE "${path}" "${base}// ${fill}\n")
    file(SIZE "${path}" got)
    if(NOT got EQUAL total)
        message(FATAL_ERROR "plan_size_parity.cmake: ${name}.mgl is ${got} bytes, expected ${total}")
    endif()
endfunction()
write_padded(at-limit 262144)
write_padded(over-limit 262145)
# 87382 three-byte characters: 262146 bytes, far fewer characters than the limit.
string(REPEAT "€" 87382 euros)  # U+20AC EURO SIGN, 3 bytes in UTF-8
file(WRITE "${WORK}/multibyte.mgl" "${base}// ${euros}\n")
unset(euros)

function(cli name)
    # Raw bytes to files: captured variables would be decoded with the console code page on Windows.
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_FILE "${WORK}/${name}.out" ERROR_FILE "${WORK}/${name}.err"
        TIMEOUT 120)
    file(WRITE "${WORK}/${name}.rc" "${rc}")
endfunction()
foreach(c at-limit over-limit multibyte)
    cli(${c}-validate mgl validate "${WORK}/${c}.mgl")
    cli(${c}-format mgl format "${WORK}/${c}.mgl" --check)
endforeach()
# --out form: a refused plan writes no file.
cli(over-limit-format-out mgl format "${WORK}/over-limit.mgl" --out "${WORK}/over-limit-formatted.mgl")

execute_process(COMMAND "${RUNNER}" plan_size_parity_check "${WORK}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "plan_size_parity_check exited ${rc}")
endif()
