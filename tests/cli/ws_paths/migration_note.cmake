# MG-878: every `midigenesis_ws import` announces its migration (text line and JSON `migration`), including the
# nothing-dropped case; a project with one key the v1 model does not read reports 1 item dropped.
#   cmake -DMG=<midigenesis> -DWS=<midigenesis_ws> -DREPO=<repo> -DWORK=<dir> -P migration_note.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
foreach(v MG WS REPO WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "migration_note: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${MG}" generate --preset progressive_trance --seed 104 --out "${WORK}/gen.mid" --project "${WORK}/gen.mgproj"
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 600)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "generate failed (${rc}): ${err}")
endif()

# A project with one extra body key: the header hash is recomputed so the legacy loader accepts it.
file(READ "${WORK}/gen.mgproj" text)
string(FIND "${text}" "\n" nl)
string(SUBSTRING "${text}" 0 ${nl} header)
math(EXPR start "${nl} + 1")
string(SUBSTRING "${text}" ${start} -1 body)
string(REGEX REPLACE "\n$" "" body "${body}")
string(REGEX REPLACE "^\\{" "{\"zzLegacyExtra\": 1," body "${body}")
string(SHA256 sum "${body}")
string(JSON header SET "${header}" contentSha256 "\"${sum}\"")
string(REGEX REPLACE "[\n ]" "" header "${header}")
# file(CONFIGURE ... NEWLINE_STYLE UNIX) keeps LF line ends (file(WRITE) wrote CRLF here, which breaks the body hash);
# it adds the final newline that the loader strips.
file(CONFIGURE OUTPUT "${WORK}/extra.mgproj" CONTENT "@header@\n@body@" @ONLY NEWLINE_STYLE UNIX)

function(check name src expect_line expect_version expect_dropped)
    execute_process(COMMAND "${WS}" import "${src}" --into "${WORK}/${name}_text" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 600)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "${name}: import exited ${rc}\n${out}${err}")
    endif()
    string(FIND "${out}" "${expect_line}\n" at)
    if(at LESS 0)
        message(FATAL_ERROR "${name}: missing migration line '${expect_line}'\n${out}")
    endif()
    execute_process(COMMAND "${WS}" import "${src}" --into "${WORK}/${name}_json" --json RESULT_VARIABLE rc OUTPUT_VARIABLE out
                    ERROR_VARIABLE err TIMEOUT 600)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "${name}: import --json exited ${rc}\n${out}${err}")
    endif()
    string(JSON fmt GET "${out}" migration from_format)
    string(JSON ver GET "${out}" migration from_version)
    string(JSON vtype TYPE "${out}" migration from_version)
    string(JSON schema GET "${out}" migration to_schema)
    string(JSON dropped GET "${out}" migration dropped)
    if(expect_version STREQUAL "null")
        if(NOT vtype STREQUAL "NULL")
            message(FATAL_ERROR "${name}: from_version should be null, is ${vtype} '${ver}'")
        endif()
    elseif(NOT ver STREQUAL expect_version)
        message(FATAL_ERROR "${name}: from_version '${ver}' != '${expect_version}'")
    endif()
    if(NOT dropped EQUAL expect_dropped OR NOT schema GREATER 0)
        message(FATAL_ERROR "${name}: migration ${fmt} dropped=${dropped} schema=${schema}, expected dropped=${expect_dropped}")
    endif()
    set(LAST_SCHEMA "${schema}" PARENT_SCOPE)
endfunction()

# The schema number comes from the first JSON import; text lines are then checked with it.
execute_process(COMMAND "${WS}" import "${WORK}/gen.mgproj" --into "${WORK}/probe" --json OUTPUT_VARIABLE probe TIMEOUT 600)
string(JSON S GET "${probe}" migration to_schema)
check(project "${WORK}/gen.mgproj" "migration: mgproj formatVersion 1 -> workspace schema ${S}; nothing dropped" "formatVersion 1" 0)
check(extra "${WORK}/extra.mgproj" "migration: mgproj formatVersion 1 -> workspace schema ${S}; 1 items dropped" "formatVersion 1" 1)
file(READ "${WORK}/gen.mid" midbytes LIMIT 10 HEX)
string(SUBSTRING "${midbytes}" 16 4 smffmt)
math(EXPR smffmt "0x${smffmt}")
check(midi "${WORK}/gen.mid" "migration: midi smf format ${smffmt} -> workspace schema ${S}; nothing dropped" "smf format ${smffmt}" 0)
check(plan "${REPO}/tests/fixtures/mgl/valid/reference_plan.json"
      "migration: mgl version not recorded -> workspace schema ${S}; nothing dropped" "null" 0)
message("cli.r6_migration_note: OK imports=4 schema=${S}")
