# make_stand_in(<path without extension> <cmake script> <out_var>): writes one program file that starts the script with the
# arguments it is given (after "--"); <out_var> is its path. For tests of a caller that starts one program by its path. The
# only such file that a CMake script can write on Windows is a one-line .cmd; other hosts get a /bin/sh file.
function(make_stand_in base script out_var)
    if(CMAKE_HOST_WIN32)
        file(WRITE "${base}.cmd" "@\"${CMAKE_COMMAND}\" -P \"${script}\" -- %*\r\n")
        set(${out_var} "${base}.cmd" PARENT_SCOPE)
    else()
        file(WRITE "${base}.sh" "#!/bin/sh\nexec \"${CMAKE_COMMAND}\" -P \"${script}\" -- \"$@\"\n")
        file(CHMOD "${base}.sh" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
        set(${out_var} "${base}.sh" PARENT_SCOPE)
    endif()
endfunction()

# listable(<folder> <out_var>): whether the folder can be listed now, asked of the system's own lister (on Windows only cmd
# has one).
function(listable dir out_var)
    file(TO_NATIVE_PATH "${dir}" native)
    if(CMAKE_HOST_WIN32)
        execute_process(COMMAND cmd /c dir /b "${native}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    else()
        execute_process(COMMAND ls "${dir}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    endif()
    if(rc EQUAL 0)
        set(${out_var} ON PARENT_SCOPE)
    else()
        set(${out_var} OFF PARENT_SCOPE)
    endif()
endfunction()
