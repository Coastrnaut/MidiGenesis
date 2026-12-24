# Settings of the second sccache server, which shares compiled product code between build folders. Used by
# cmake/MidiGenesisSharedCache.cmake (which targets use it) and cmake/build_token.cmake (starts the server).
# See docs/guides/build.md for the compiler cache settings and how slots share SCCACHE_DIR.

# The only folders under <main>/.claude/worktrees that may share. One explicit list: no patterns.
set(MG_SHARED_CACHE_FOLDERS slot-1 slot-2 slot-3 slot-4 slot-5 slot-6 slot-7 slot-8 b1000-a b1000-b b1000-c b1000-d b1000-e
    b1000-f b1000-g
    integ-1218 integ-1220d integ-o integ-q-merge integ-rolling perf-gs)  # integ-*: the integration builder's folders; perf-*: build-engineer test-branch folders (owner 2026-12-20); add a new one here when it is created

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
