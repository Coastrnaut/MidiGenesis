# Settings of the second sccache server, which shares compiled product code between build folders. Used by
# cmake/MidiGenesisSharedCache.cmake (which targets use it) and cmake/build_token.cmake (starts the server).
# See docs/guides/build.md for the compiler cache settings and how slots share SCCACHE_DIR.

# The folders under <main>/.claude/worktrees that may share: the names listed here, and the two name shapes below.
set(MG_SHARED_CACHE_FOLDERS slot-1 slot-2 slot-3 slot-4 slot-5 slot-6 slot-7 slot-8 b1000-a b1000-b b1000-c b1000-d b1000-e
    b1000-f b1000-g
    integ-1218 integ-1220d integ-o integ-q-merge integ-rolling perf-gs)  # integ-*: the integration builder's folders; perf-*: build-engineer test-branch folders (owner 2026-12-20); add a new one here when it is created

# Folders made for one group or one feature, too many to list: g19-fix or g6-converge-1 (g, a number, a dash) and w-4716
# (w, a dash, a number). The number is required, so gate, gate4-fix, golden-code and group-1-code stay out.
set(MG_SHARED_CACHE_FOLDER_SHAPES "^g[0-9]+-" "^w-[0-9]+$")

# TRUE when a folder of this name may share.
function(mg_shared_cache_folder_may_share folder out)
    set(may_share FALSE)
    if(folder IN_LIST MG_SHARED_CACHE_FOLDERS)
        set(may_share TRUE)
    endif()
    foreach(shape IN LISTS MG_SHARED_CACHE_FOLDER_SHAPES)
        if(folder MATCHES "${shape}")
            set(may_share TRUE)
        endif()
    endforeach()
    set(${out} ${may_share} PARENT_SCOPE)
endfunction()

# The environment sccache needs to reach that server, or to start it, as a list of NAME=value.
#   SCCACHE_DIRECT=false  sccache then keys a file by its fully preprocessed text. A folder path in the code
#                         (__FILE__, a path definition) is part of that text, so such a file is never shared. With the
#                         direct mode on, another folder's header list could be returned and header edits missed.
#   SCCACHE_CACHE_SIZE    must be given here: once SCCACHE_DIR is set, sccache ignores any size in a settings file.
function(mg_shared_cache_environment main out)
    set(port 4227)
    if(NOT "$ENV{MG_SHARED_CACHE_PORT}" STREQUAL "")
        set(port "$ENV{MG_SHARED_CACHE_PORT}")  # for measurements on a private server
    endif()
    if(port EQUAL 4226)
        message(FATAL_ERROR "shared compiler cache: port 4226 belongs to the normal sccache server; choose another one")
    endif()
    set(${out} "SCCACHE_DIR=${main}/.sccache-shared" "SCCACHE_SERVER_PORT=${port}" SCCACHE_CACHE_SIZE=20G
               SCCACHE_DIRECT=false SCCACHE_IDLE_TIMEOUT=0 PARENT_SCOPE)
endfunction()
