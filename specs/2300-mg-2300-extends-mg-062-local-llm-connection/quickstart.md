# Quickstart: MG-2300

Build and run the test (from the slot root, through the tokens):

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_027\.ac01$"

Expected: the test passes; its log prints the planted renderer-name-only status as caught.
Manual check (optional): Instrument preview > set a library path that does not exist > Apply > Transport > Play; the
status bar reads "... (original oscillator synth; FluidSynth cannot be used: ...)".
