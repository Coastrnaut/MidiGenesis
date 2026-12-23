# Quickstart: MG-1563

After the shared build: `ctest --test-dir <build> -C Release -R "^backlog\.cap_0196\.ac0[124]_" -V` (QT_QPA_PLATFORM=offscreen via the registration). Expected: three tests pass, each prints its planted case as caught; tests/gui/test_key_audition.cpp, test_layered_roll_audition_bridge.cpp and test_keyboard_action_map.cpp pass unchanged.
