# MG-883 cli.r6_studio_pinned_rerun: with a pinned --seed and --clock, repeated write commands on one project (branch
# create twice, song create with two briefs) all exit 0 with no ws.store.constraint; a fresh copy given the same first
# command prints byte-identical output (identifiers included); the same song create run at another pinned run ordinal
# (copy c, one earlier pinned write instead of two) differs only in minted identifiers (content hashes equal). The same
# brief twice on one project is refused by design (studio.song.exists, use --resume), so the repeated song create uses
# a second brief. Prints "cli.r6_studio_pinned_rerun: OK" only after every check passed.
#   cmake -DWS=<midigenesis_ws> -DREPO=<repo> -DWORK=<dir> -P tests/cli/studio/pinned/pinned_rerun.cmake
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/pinned_common.cmake")
mg_pin_copy(a)
mg_pin_copy(b)
mg_pin_copy(c)
file(WRITE "${WORK}/brief2.json" "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"a bright piano piece in G major at 110 bpm\"}")

mg_pin_run(b1 a branch create --name b1 --project proj ${PIN})
mg_pin_ok(b1 "branch create b1")
mg_pin_run(b2 a branch create --name b2 --project proj ${PIN})
mg_pin_ok(b2 "branch create b2 (second pinned write on the project)")
mg_pin_run(s1 a song create --brief ../brief.json --until generate --project proj ${PIN})
mg_pin_ok(s1 "song create, first")
mg_pin_run(s2 a song create --brief ../brief2.json --until generate --project proj ${PIN})
mg_pin_ok(s2 "song create, second brief (fourth pinned write on the project)")

# A fresh copy: the first command is byte-identical, identifiers included.
mg_pin_run(c1 b branch create --name b1 --project proj ${PIN})
mg_pin_ok(c1 "branch create b1 on the fresh copy")
if(NOT c1_OUT STREQUAL b1_OUT)
    message(FATAL_ERROR "fresh copy: branch create output differs from the first project's first run")
endif()

# The same song create at another pinned run ordinal: new identifiers, same content.
mg_pin_run(cc1 c branch create --name b1 --project proj ${PIN})
mg_pin_ok(cc1 "branch create b1 on copy c")
mg_pin_run(s3 c song create --brief ../brief.json --until generate --project proj ${PIN})
mg_pin_ok(s3 "song create on copy c (other pinned run ordinal)")
if(s1_OUT STREQUAL s3_OUT)
    message(FATAL_ERROR "the song create at another run ordinal printed the same identifiers")
endif()
string(JSON h1 GET "${s1_OUT}" content_hash)
string(JSON h3 GET "${s3_OUT}" content_hash)
if(NOT h1 STREQUAL h3)
    message(FATAL_ERROR "the song create at another run ordinal changed the content hash (${h1} vs ${h3})")
endif()
string(JSON d1 GET "${s1_OUT}" result revision content_hash)
string(JSON d3 GET "${s3_OUT}" result revision content_hash)
if(NOT d1 STREQUAL d3)
    message(FATAL_ERROR "the song create at another run ordinal changed the draft content hash (${d1} vs ${d3})")
endif()
message(STATUS "content hash ${h1}; draft ${d1}")
message("cli.r6_studio_pinned_rerun: OK")
