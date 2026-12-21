# MG-1546 cli.generate_strategy_own: `generate --strategy ROLE=own`. FATAL_ERROR on failure.
#   1. brass, guitar and winds play the first strategy of their family profile, and the file equals the one made by naming it;
#   2. bass=own is refused (exit 5) and names the roles that have a profile.
#   cmake -DEXE=<midigenesis> -DWORK=<scratch dir> -P generate_strategy_own.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v EXE WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "generate_strategy_own: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(generate strategy file)
    execute_process(COMMAND "${EXE}" generate --preset progressive_trance --form drop:4 --seed 7 --strategy "${strategy}" --out "${WORK}/${file}"
                    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    set(rc "${_rc}" PARENT_SCOPE)
    set(text "${_out}${_err}" PARENT_SCOPE)
endfunction()

foreach(_pair "brass=ii_brass_section_hits" "guitar=ii_strummed_guitar" "winds=ii_wind_thirds")
    string(REPLACE "=" ";" _parts "${_pair}")
    list(GET _parts 0 _role)
    list(GET _parts 1 _id)
    generate("${_role}=own" own_${_role}.mid)
    if(NOT rc EQUAL 0 OR NOT text MATCHES "track ${_role} strategy=${_id} notes=[1-9]")
        message(FATAL_ERROR "${_role}=own does not play ${_id} (exit ${rc}): ${text}")
    endif()
    generate("${_pair}" named_${_role}.mid)
    file(SHA256 "${WORK}/own_${_role}.mid" _own)
    file(SHA256 "${WORK}/named_${_role}.mid" _named)
    if(NOT _own STREQUAL _named)
        message(FATAL_ERROR "${_role}=own differs from ${_pair}")
    endif()
endforeach()

generate("bass=own" refused.mid)
if(NOT rc EQUAL 5 OR NOT text MATCHES "'own' works for brass, guitar and winds")
    message(FATAL_ERROR "bass=own is not refused as documented (exit ${rc}): ${text}")
endif()
message("generate_strategy_own: OK")
