# Quickstart: MG-3575

Compile (BUILD-1000: compile only, through the build token):

    cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests -j 8 & call exit %^errorlevel%"

At the final test run: `ctest --preset windows-msvc-release -R "^core\.selection_scope$|^gui\.studio"`. Expected: `selection_scope_check: OK`.

By hand in the studio: select half a bar on the lead, press Ctrl+R, see the status line name both ranges, check the song is unchanged, the Accept proposal button in the status bar, check only notes in the selection changed, Edit > Undo gives the old song.
