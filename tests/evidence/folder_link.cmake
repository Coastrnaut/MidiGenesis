# make_folder_link(<link> <target> <out_var>): makes <link> a link to the folder <target>; <out_var> is 0 on success.
# On Windows a folder junction is the only folder link that needs no special right, and only cmd can make one:
# file(CREATE_LINK SYMBOLIC) needs Developer Mode or elevation there. Used by the evidence tests that check links.
function(make_folder_link link target out_var)
    if(CMAKE_HOST_WIN32)
        file(TO_NATIVE_PATH "${link}" native_link)
        file(TO_NATIVE_PATH "${target}" native_target)
        execute_process(COMMAND cmd /c mklink /J "${native_link}" "${native_target}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    else()
        file(CREATE_LINK "${target}" "${link}" RESULT rc SYMBOLIC)
    endif()
    set(${out_var} "${rc}" PARENT_SCOPE)
endfunction()
