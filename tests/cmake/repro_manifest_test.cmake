# MG-1012 (Round 8 F27-B): planted-folder test of cmake/repro_manifest.cmake (contract:
# specs/1012-mg-1012-byte-equal-release-folder-manifest/contracts/repro-manifest.md, cases T1..T11;
# T2-same-size, T12 and T13 were added with RP-438).
#   cmake -DWORK=<scratch dir> -P repro_manifest_test.cmake
# Every folder is created under WORK. T9 passes a path string under out/r6-evidence that is never created or read.
# No compiler, no Qt, no Python.
cmake_minimum_required(VERSION 3.25)

if(NOT WORK)
    message(FATAL_ERROR "repro_manifest_test: pass -DWORK=<scratch dir>")
endif()
file(TO_CMAKE_PATH "${WORK}" WORK)
get_filename_component(_repo "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(_tool "${_repo}/cmake/repro_manifest.cmake")

function(_t_fail text)
    message(STATUS "repro_manifest_test: FAIL ${text}")
    set_property(GLOBAL APPEND PROPERTY MG_REPRO_TEST_FAILS "${text}")
endfunction()

# Runs the tool; sets <rc> and <out> in the caller.
function(_run rc out)
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGN} -P "${_tool}"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
    set(${rc} "${_rc}" PARENT_SCOPE)
    set(${out} "${_o}${_e}" PARENT_SCOPE)
endfunction()

function(_expect name rc_want out_regex rc out)
    if(NOT "${rc}" STREQUAL "${rc_want}" OR NOT out MATCHES "${out_regex}")
        _t_fail("${name}: rc ${rc} (want ${rc_want}), output does not match '${out_regex}':\n${out}")
    else()
        message(STATUS "repro_manifest_test: ${name} ok")
    endif()
endfunction()

if(NOT EXISTS "${_tool}")
    message(FATAL_ERROR "repro_manifest_test: tool missing: ${_tool}")
endif()

file(REMOVE_RECURSE "${WORK}")
set(A "${WORK}/a")
set(B "${WORK}/b-longer-second-folder")
foreach(d IN ITEMS "${A}" "${B}")
    file(MAKE_DIRECTORY "${d}/platforms" "${d}/Testing/Temporary")
    file(WRITE "${d}/x.exe" "MZ planted program\n")
    file(WRITE "${d}/Qt6Core.dll" "MZ padding Qt 6.11.1 (x86_64-little_endian-llp64 shared (dynamic) release build) tail\n")
    file(WRITE "${d}/platforms/qwindows.dll" "MZ plugin\n")
    file(WRITE "${d}/avcodec-61.dll" "MZ codec\n")
    file(WRITE "${d}/x.pdb" "by-product ${d}\n")          # T10: excluded, differs between folders on purpose
    file(WRITE "${d}/Testing/Temporary/LastTest.log" "log ${d}\n")
endforeach()

# T1 equal pair; T6 Qt version; T10 exclusions
_run(rc out -DMODE=write "-DDIR=${A}" "-DOUT=${WORK}/a.txt")
_expect(T1-write-a 0 "wrote 4 files, qt 6[.]11[.]1" "${rc}" "${out}")
_run(rc out -DMODE=write "-DDIR=${B}" "-DOUT=${WORK}/b.txt")
_expect(T1-write-b 0 "wrote 4 files, qt 6[.]11[.]1" "${rc}" "${out}")
_run(rc out -DMODE=compare "-DA=${WORK}/a.txt" "-DB=${WORK}/b.txt")
_expect(T1-compare 0 "EQUAL 4 files" "${rc}" "${out}")
file(READ "${WORK}/a.txt" _m)
if(NOT _m MATCHES "^release_manifest qt 6[.]11[.]1 [(]sha256  size  path, sorted[)]\n")
    _t_fail("T6 header: ${_m}")
endif()
if(_m MATCHES "x[.]pdb|Testing/|${A}")
    _t_fail("T10 excluded file or absolute root in the manifest: ${_m}")
endif()
string(FIND "${_m}" "  Qt6Core.dll\n" _p1)
string(FIND "${_m}" "  avcodec-61.dll\n" _p2)
string(FIND "${_m}" "  platforms/qwindows.dll\n" _p3)
if(_p1 EQUAL -1 OR _p2 EQUAL -1 OR _p3 EQUAL -1 OR NOT _p1 LESS _p2 OR NOT _p2 LESS _p3)
    _t_fail("byte-order sort or subfolder path wrong: ${_m}")
endif()
string(FIND "${_m}" "\r" _cr)
if(NOT _cr EQUAL -1)
    _t_fail("manifest has CR line endings")
endif()

# T2 one byte changed
file(WRITE "${B}/x.exe" "MZ planted programX\n")
_run(rc out -DMODE=write "-DDIR=${B}" "-DOUT=${WORK}/b2.txt")
_run(rc out -DMODE=compare "-DA=${WORK}/a.txt" "-DB=${WORK}/b2.txt")
_expect(T2-compare 1 "DIFF x[.]exe" "${rc}" "${out}")

# T2 again with one byte changed and the size kept
file(WRITE "${B}/x.exe" "MZ planted prograM\n")
_run(rc out -DMODE=write "-DDIR=${B}" "-DOUT=${WORK}/b3.txt" "-DPROGRAMS=x")
_run(rc out -DMODE=compare "-DA=${WORK}/a.txt" "-DB=${WORK}/b3.txt")
_expect(T2-same-size 1 "DIFF x[.]exe a=[0-9a-f]+ (19 b=[0-9a-f]+ 19|20 b=[0-9a-f]+ 20)\n" "${rc}" "${out}")

# T12 named programs: all there; one missing in both folders (they would compare as equal); an empty list
_run(rc out -DMODE=write "-DDIR=${A}" "-DOUT=${WORK}/p.txt" "-DPROGRAMS=x|Qt6Core.dll")
_expect(T12-there 0 "wrote 4 files" "${rc}" "${out}")
_run(rc out -DMODE=write "-DDIR=${A}" "-DOUT=${WORK}/p1.txt" "-DPROGRAMS=x|gone|qwindows.dll")
_expect(T12-missing 1 "MISSING PROGRAM gone\n.*MISSING PROGRAM qwindows[.]dll\n.*2 named program" "${rc}" "${out}")
_run(rc out -DMODE=write "-DDIR=${A}" "-DOUT=${WORK}/p1.txt" "-DPROGRAMS=")
_expect(T12-empty 2 "needs -DPROGRAMS" "${rc}" "${out}")
if(EXISTS "${WORK}/p1.txt")
    _t_fail("T12 wrote a manifest although a named program is missing")
endif()

# T3 changed DLL, T4 missing file, T5 extra file (check against a.txt)
_run(rc out -DMODE=check "-DDIR=${A}" "-DMANIFEST=${WORK}/a.txt")
_expect(T3-check-clean 0 "MATCH 4 files, qt 6[.]11[.]1" "${rc}" "${out}")
file(WRITE "${A}/avcodec-61.dll" "MZ codec changed\n")
_run(rc out -DMODE=check "-DDIR=${A}" "-DMANIFEST=${WORK}/a.txt")
_expect(T3-changed-dll 1 "CHANGED avcodec-61[.]dll" "${rc}" "${out}")
file(WRITE "${A}/avcodec-61.dll" "MZ codec\n")
file(REMOVE "${A}/platforms/qwindows.dll")
_run(rc out -DMODE=check "-DDIR=${A}" "-DMANIFEST=${WORK}/a.txt")
_expect(T4-missing 1 "MISSING platforms/qwindows[.]dll" "${rc}" "${out}")
file(WRITE "${A}/platforms/qwindows.dll" "MZ plugin\n")
file(WRITE "${A}/extra.dll" "MZ extra\n")
_run(rc out -DMODE=check "-DDIR=${A}" "-DMANIFEST=${WORK}/a.txt")
_expect(T5-extra 1 "EXTRA extra[.]dll" "${rc}" "${out}")
file(REMOVE "${A}/extra.dll")

# T6 folder without Qt6Core
set(C "${WORK}/c")
file(MAKE_DIRECTORY "${C}")
file(WRITE "${C}/y.exe" "MZ\n")
_run(rc out -DMODE=write "-DDIR=${C}" "-DOUT=${WORK}/c.txt")
_expect(T6-no-qt 0 "wrote 1 files, qt none" "${rc}" "${out}")

# T7 scan: root string planted in UTF-8 and UTF-16LE
set(S "${WORK}/s")
file(MAKE_DIRECTORY "${S}")
set(_root "C:/MG-Planted-Root/build")
file(WRITE "${S}/u8.dll" "MZ xx ${_root}/src/a.cpp yy\n")
# UTF-16LE: CMake strings cannot hold zero bytes, so the planted UTF-16LE file is a committed fixture holding
# "MZ C:\MG-Planted-Root\build\src\b.cpp " (no host shell is started; governance.r6_tooling_portable).
set(_u16 "${S}/u16.dll")
file(COPY_FILE "${CMAKE_CURRENT_LIST_DIR}/fixtures/repro_manifest_u16_planted.bin" "${_u16}")
file(WRITE "${S}/clean.dll" "MZ nothing here\n")
_run(rc out -DMODE=scan "-DDIR=${S}" "-DROOTS=${_root}")
if(NOT rc EQUAL 0 OR NOT out MATCHES "LEAK u8[.]dll utf-8" OR NOT out MATCHES "LEAK u16[.]dll utf-16le"
   OR out MATCHES "LEAK clean[.]dll")
    _t_fail("T7 scan: rc ${rc}\n${out}")
else()
    message(STATUS "repro_manifest_test: T7-scan ok")
endif()

# T8 the committed bin-root manifest parses as 46 sorted entries
_run(rc out -DMODE=parse "-DMANIFEST=${_repo}/docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt")
_expect(T8-binroot 0 "46 entries, sorted" "${rc}" "${out}")

# T9 custody: a folder under out/r6-evidence is refused before any read (the path is never created)
_run(rc out -DMODE=write "-DDIR=${_repo}/out/r6-evidence/0000000000000000000000000000000000000000/release" "-DOUT=${WORK}/n.txt")
_expect(T9-custody 2 "refused" "${rc}" "${out}")
if(EXISTS "${WORK}/n.txt")
    _t_fail("T9 wrote a manifest for a refused folder")
endif()

# T13 a relative folder, as windows-ci passes it, is listed and scanned; a scan of nothing is refused, not "0 findings"
execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=write -DDIR=a -DOUT=relative.txt -P "${_tool}" WORKING_DIRECTORY "${WORK}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
_expect(T13-write-relative 0 "wrote 4 files, qt 6[.]11[.]1" "${rc}" "${out}${err}")
_run(rc out -DMODE=compare "-DA=${WORK}/a.txt" "-DB=${WORK}/relative.txt")
_expect(T13-same-as-full-path 0 "EQUAL 4 files" "${rc}" "${out}")
file(WRITE "${WORK}/leak/inner/y.exe" "MZ X:/planted/root/file.cpp\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=scan -DDIR=leak/inner -DROOTS=X:/planted/root -P "${_tool}"
                WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
_expect(T13-scan-relative 0 "scan: [1-9][0-9]* finding" "${rc}" "${out}${err}")
_run(rc out -DMODE=scan "-DDIR=${WORK}/empty-folder" "-DROOTS=X:/planted/root")
_expect(T13-scan-nothing 2 "no files to scan" "${rc}" "${out}")

# T11 source check: option declared OFF; the repro block adds no optimisation, /fp or warning flag
get_property(_before GLOBAL PROPERTY MG_REPRO_TEST_FAILS)
file(READ "${_repo}/CMakeLists.txt" _root_txt)
if(NOT _root_txt MATCHES "option[(]MIDIGENESIS_REPRODUCIBLE_PATHS \"[^\"]*\" OFF[)]")
    _t_fail("T11 MIDIGENESIS_REPRODUCIBLE_PATHS is not declared OFF in CMakeLists.txt")
endif()
file(READ "${_repo}/cmake/MidiGenesisCompilerFlags.cmake" _flags)
string(REGEX MATCH "# BEGIN MG-1012 repro block.*# END MG-1012 repro block" _block "${_flags}")
if(_block STREQUAL "")
    _t_fail("T11 repro block markers missing in cmake/MidiGenesisCompilerFlags.cmake")
elseif(NOT _block MATCHES "if[(]MIDIGENESIS_REPRODUCIBLE_PATHS[)]")
    _t_fail("T11 repro block is not guarded by MIDIGENESIS_REPRODUCIBLE_PATHS")
else()
    string(REGEX REPLACE "#[^\n]*" "" _code "${_block}")
    if(_code MATCHES "/O[12dx]|/fp:|-O[0-3s]|-O(fast)|fast-math|/W[0-4X]|-W[a-z]|/arch|-march")
        _t_fail("T11 repro block changes an optimisation, /fp or warning flag")
    endif()
endif()
get_property(_after GLOBAL PROPERTY MG_REPRO_TEST_FAILS)
if("${_before}" STREQUAL "${_after}")
    message(STATUS "repro_manifest_test: T11-source ok")
endif()

get_property(_f GLOBAL PROPERTY MG_REPRO_TEST_FAILS)
list(LENGTH _f _nf)
if(_nf GREATER 0)
    message(FATAL_ERROR "repro_manifest_test: ${_nf} failure(s)")
endif()
message(STATUS "repro_manifest_test: OK")
