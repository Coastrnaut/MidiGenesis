# MG-3591 cli.export_ports: `midigenesis export FILE --out OUT.mid [--ports N] [--no-source-routes]`.
#   1. the 32-lane song (MG-3584's lanes: 31 melodic instruments and a kit, lanes 6 and 20 empty) with one port: refused
#      with export.channels.needs_ports (exit 5), naming the lanes left over, and no file written;
#   2. with --ports 3: three files OUT-port1..3.mid, the report (one channel_plan line, 32 lane_route lines, three port_file
#      lines) and a sha256 per file that matches the written bytes;
#   3. read back, the three files hold 16, 15 and 1 tracks (the 32 lanes, empty ones included);
#   4. --ports with --dir, --ports 0 and --out with --no-audio are usage errors (exit 2).
#   cmake -DEXE=<midigenesis> -DDUMP=<mg_core_tests> -DWORK=<scratch dir> -P export_ports.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v EXE DUMP WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "export_ports: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

execute_process(COMMAND "${DUMP}" export_planned_check --write-lanes32 "${WORK}/lanes32.mgproj" RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0 OR NOT EXISTS "${WORK}/lanes32.mgproj")
    message(FATAL_ERROR "export_ports: could not write the 32-lane project (${_rc})")
endif()

# 1 one port: refused, nothing written
execute_process(COMMAND "${EXE}" export "${WORK}/lanes32.mgproj" --out "${WORK}/one.mid"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 120)
if(NOT _rc EQUAL 5)
    fail("one port: exit ${_rc}, expected 5; ${_err}")
endif()
if(NOT _err MATCHES "export\\.channels\\.needs_ports" OR NOT _err MATCHES "need 3 ports" OR NOT _err MATCHES "'Horn' \\(id ")
    fail("one port: the refusal does not name the code, the port count and the lanes: ${_err}")
endif()
file(GLOB _left "${WORK}/one*.mid")
if(_left)
    fail("one port: files written after a refusal: ${_left}")
endif()

# 2 three ports: three files and the report
execute_process(COMMAND "${EXE}" export "${WORK}/lanes32.mgproj" --out "${WORK}/song.mid" --ports 3
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 120)
if(NOT _rc EQUAL 0)
    fail("three ports: exit ${_rc}; ${_err}")
endif()
if(NOT _out MATCHES "channel_plan: ports_used=3 ports_allowed=3 source_routes=off")
    fail("three ports: no channel_plan line: ${_out}")
endif()
string(REGEX MATCHALL "lane_route: id [0-9]+ track [0-9]+ port [1-3] channel [0-9]+" _routes "${_out}")
list(LENGTH _routes _nroutes)
if(NOT _nroutes EQUAL 32)
    fail("three ports: ${_nroutes} lane_route lines, expected 32")
endif()
if(EXISTS "${WORK}/song.mid")
    fail("three ports: the plain name was written although three ports are used")
endif()
set(_tracks_expected 17 16 2)  # header track plus 16, 15 and 1 lanes
foreach(_p 1 2 3)
    set(_f "${WORK}/song-port${_p}.mid")
    if(NOT EXISTS "${_f}")
        fail("three ports: ${_f} missing")
        continue()
    endif()
    if(NOT _out MATCHES "port_file: ${_p} [^\n]*song-port${_p}\\.mid")
        fail("three ports: no port_file line for port ${_p}")
    endif()
    file(SHA256 "${_f}" _sha)
    if(NOT _out MATCHES "song-port${_p}\\.mid sha256=${_sha}")
        fail("three ports: the printed sha256 of port ${_p} is not that of the file")
    endif()
    # 3 the number of tracks in the header (MThd, format, ntrks)
    file(READ "${_f}" _hex HEX LIMIT 12)
    string(SUBSTRING "${_hex}" 20 4 _ntrks)
    math(EXPR _n "0x${_ntrks}")
    list(POP_FRONT _tracks_expected _want)
    if(NOT _n EQUAL _want)
        fail("port ${_p}: ${_n} tracks in the file, expected ${_want}")
    endif()
endforeach()

# 4 usage errors
foreach(_case "--dir;${WORK}/bundle;--ports;2" "--out;${WORK}/zero.mid;--ports;0" "--out;${WORK}/x.mid;--no-audio")
    execute_process(COMMAND "${EXE}" export "${WORK}/lanes32.mgproj" ${_case} RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 60)
    if(NOT _rc EQUAL 2)
        fail("usage error expected (exit 2) for ${_case}, got ${_rc}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "export_ports: ${_failures} failure(s)")
endif()
message("export_ports: OK")
