# MG-3785: starts one program of a package with nothing of the build machine in reach, and says how it ended. Used by
# cmake/check_package.cmake; include() it.
#
#   mg_start_clean(<status> <output> <error output> <program folder> <working folder> <empty stdin file> <program> [arguments...])
#
# The program sees PATH = <program folder>, System32 and SystemRoot, and neither the Qt variables nor CMAKE_PREFIX_PATH; afterwards
# all of them are what they were. <status> is the exit code; an end by Windows (0xC0000135 and the like) is its decimal number. Ends
# without a number (the 120 s limit, a file that can't be started) stay CMake's words, on one line.
# Not through `cmake -E env`: that returns 1 for every end by Windows.
include_guard(GLOBAL)

# What execute_process says instead of the number.
set(MG_START_WORDS
    "Access violation|0xC0000005" "In-page error|0xC0000006" "Invalid handle|0xC0000008" "Illegal instruction|0xC000001D" "Noncontinuable exception|0xC0000025"
    "Invalid disposition|0xC0000026" "Array bounds exceeded|0xC000008C" "Floating-point exception (denormal operand)|0xC000008D"
    "Divide-by-zero|0xC000008E" "Floating-point exception (inexact result)|0xC000008F" "Invalid floating-point operation|0xC0000090"
    "Floating-point overflow|0xC0000091" "Floating-point stack check failed|0xC0000092" "Floating-point underflow|0xC0000093"
    "Integer divide-by-zero|0xC0000094" "Integer overflow|0xC0000095" "Privileged instruction|0xC0000096" "Stack overflow|0xC00000FD"
    "User interrupt|0xC000013A" "Floating-point exception (multiple faults)|0xC00002B4" "Floating-point exception (multiple traps)|0xC00002B5")

function(_mg_start_status out raw)
    string(REGEX REPLACE "[\r\n\t]+" " " status "${raw}")
    string(STRIP "${status}" status)
    if(CMAKE_HOST_WIN32)
        if(status MATCHES "^Exit code (0x[0-9A-Fa-f]+)$")
            math(EXPR status "${CMAKE_MATCH_1}" OUTPUT_FORMAT DECIMAL)
        elseif(status MATCHES "^-[0-9]+$")  # the same 32 bits, read with a sign
            math(EXPR status "4294967296 ${status}" OUTPUT_FORMAT DECIMAL)
        else()
            foreach(entry IN LISTS MG_START_WORDS)
                string(FIND "${entry}" "|" at)
                string(SUBSTRING "${entry}" 0 ${at} words)
                if(status STREQUAL words)
                    math(EXPR at "${at} + 1")
                    string(SUBSTRING "${entry}" ${at} -1 number)
                    math(EXPR status "${number}" OUTPUT_FORMAT DECIMAL)
                    break()
                endif()
            endforeach()
        endif()
    endif()
    set(${out} "${status}" PARENT_SCOPE)
endfunction()

function(mg_start_clean out_status out_text out_error program_folder work_folder stdin_file)
    if(DEFINED ENV{SystemRoot} AND NOT "$ENV{SystemRoot}" STREQUAL "")
        file(TO_CMAKE_PATH "$ENV{SystemRoot}" system_root)
    else()
        set(system_root "C:/Windows")
    endif()
    if(CMAKE_HOST_WIN32)
        set(separator ";")
    else()
        set(separator ":")
    endif()
    file(TO_NATIVE_PATH "${program_folder}" folder_native)
    file(TO_NATIVE_PATH "${system_root}/System32" system32_native)
    file(TO_NATIVE_PATH "${system_root}" system_root_native)

    set(names PATH QT_QPA_PLATFORM QTDIR QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH CMAKE_PREFIX_PATH)
    set(were_set "")
    foreach(name IN LISTS names)
        if(DEFINED ENV{${name}})
            list(APPEND were_set ${name})
            set(old_${name} "$ENV{${name}}")
        endif()
        unset(ENV{${name}})
    endforeach()
    set(ENV{PATH} "${folder_native}${separator}${system32_native}${separator}${system_root_native}")
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${work_folder}" INPUT_FILE "${stdin_file}" TIMEOUT 120
                    RESULT_VARIABLE raw OUTPUT_VARIABLE text ERROR_VARIABLE error)
    unset(ENV{PATH})
    foreach(name IN LISTS were_set)
        set(ENV{${name}} "${old_${name}}")
    endforeach()

    _mg_start_status(status "${raw}")
    set(${out_status} "${status}" PARENT_SCOPE)
    set(${out_text} "${text}" PARENT_SCOPE)
    set(${out_error} "${error}" PARENT_SCOPE)
endfunction()
