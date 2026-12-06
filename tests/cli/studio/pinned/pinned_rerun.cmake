# MG-883 cli.r6_studio_pinned_rerun: with a pinned --seed and --clock, repeated write commands on one project (branch
# create twice, song create twice) all exit 0 with no ws.store.constraint; a fresh copy given the same first command
# prints byte-identical output (identifiers included); the repeated song create differs from the first only in minted
# identifiers (content hash equal). Prints "cli.r6_studio_pinned_rerun: OK" only after every check passed.
#   cmake -DWS=<midigenesis_ws> -DREPO=<repo> -DWORK=<dir> -P tests/cli/studio/pinned/pinned_rerun.cmake
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/pinned_common.cmake")
mg_pin_copy(a)
mg_pin_copy(b)

mg_pin_run(b1 a branch create --name b1 --project proj ${PIN})
mg_pin_ok(b1 "branch create b1")
mg_pin_run(b2 a branch create --name b2 --project proj ${PIN})
mg_pin_ok(b2 "branch create b2 (second pinned write on the project)")
mg_pin_run(s1 a song create --brief ../brief.json --until generate --project proj ${PIN})
mg_pin_ok(s1 "song create, first")
mg_pin_run(s2 a song create --brief ../brief.json --until generate --project proj ${PIN})
mg_pin_ok(s2 "song create, repeated")

# A fresh copy: the first command is byte-identical, identifiers included.
mg_pin_run(c1 b branch create --name b1 --project proj ${PIN})
mg_pin_ok(c1 "branch create b1 on the fresh copy")
if(NOT c1_OUT STREQUAL b1_OUT)
    message(FATAL_ERROR "fresh copy: branch create output differs from the first project's first run")
endif()

# The repeated song create: new identifiers, same content.
if(s1_OUT STREQUAL s2_OUT)
    message(FATAL_ERROR "the repeated song create printed the first run's identifiers again")
endif()
string(JSON h1 GET "${s1_OUT}" content_hash)
string(JSON h2 GET "${s2_OUT}" content_hash)
if(NOT h1 STREQUAL h2)
    message(FATAL_ERROR "the repeated song create changed the content hash (${h1} vs ${h2})")
endif()
string(JSON d1 GET "${s1_OUT}" result revision content_hash)
string(JSON d2 GET "${s2_OUT}" result revision content_hash)
if(NOT d1 STREQUAL d2)
    message(FATAL_ERROR "the repeated song create changed the draft content hash (${d1} vs ${d2})")
endif()
message(STATUS "content hash ${h1}; draft ${d1}")
message("cli.r6_studio_pinned_rerun: OK")
