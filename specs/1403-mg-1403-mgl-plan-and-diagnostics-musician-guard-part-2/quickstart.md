# Quickstart: MG-1403

Build (slot root, through the token):
`cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target midigenesis mg_core_tests`

Test:
`cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(mgl\.validate\.density_drum_energy_no_effect|mgl\..*no_effect.*|mgl\.lint.*|cli\.mgl_.*|mgl\.r6_diag.*|governance\.(interface_index|r6_test_honesty))$"`

Expected: the new check prints `mgl_density_energy_no_effect_mg1403_check: OK`; existing lint, validate and diagnostic
census tests pass unchanged.
