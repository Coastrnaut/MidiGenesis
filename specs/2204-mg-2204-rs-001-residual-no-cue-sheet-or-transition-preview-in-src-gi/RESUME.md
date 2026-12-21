# Resume MG-2204 (delete in the id's last commit)

Done: specify, clarify, plan, checklist (reviewed, 0 open), tasks, analyze; core (src/composer/album_cues.cpp), studio commands
(src/cli/studio/studio_album_cues.cpp), core test tests/album/checks/album_cues_check.cpp (core.album_cues), CLI test
tests/cli/studio/album_cues/album_cues.cmake (backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview).
Next: build midigenesis_ws mg_core_tests midigenesis_studio_core mg_repo_check; run the two tests; regenerate generated files
(cmake -P cmake/regen_generated.cmake, BUILD=OFF after the build) incl. interface index; gate core-step tsv rows; tick tasks; converge.
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target midigenesis_ws mg_core_tests midigenesis_studio_core
Known: none yet.
