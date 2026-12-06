# MG-883 cli.r6_song_create_resume_pinned: a pinned song flow stopped after --until plan and resumed with --resume to
# --until generate (same --seed and --clock, one project) exits 0 with no ws.store.constraint, and its draft content
# hash equals a straight pinned run to generate on a fresh copy. Prints "cli.r6_song_create_resume_pinned: OK" only after
# every check passed.
#   cmake -DWS=<midigenesis_ws> -DREPO=<repo> -DWORK=<dir> -P tests/cli/studio/pinned/song_resume_pinned.cmake
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/pinned_common.cmake")
mg_pin_copy(r)
mg_pin_copy(s)
mg_pin_run(p r song create --brief ../brief.json --until plan --project proj ${PIN})
mg_pin_ok(p "song create --until plan")
mg_pin_run(g r song create --brief ../brief.json --until generate --resume --project proj ${PIN})
mg_pin_ok(g "song create --resume --until generate")
mg_pin_run(st s song create --brief ../brief.json --until generate --project proj ${PIN})
mg_pin_ok(st "straight song create --until generate")
string(JSON dg GET "${g_OUT}" result revision content_hash)
string(JSON ds GET "${st_OUT}" result revision content_hash)
if(NOT dg STREQUAL ds)
    message(FATAL_ERROR "resumed draft ${dg} differs from the straight run's ${ds}")
endif()
message(STATUS "draft content hash ${dg}")
message("cli.r6_song_create_resume_pinned: OK")
