# Round 5 owner preference loop (MG-632). Included from tests/CMakeLists.txt. The Qt-free check links only mg_core and
# runs in every preset including core-only; the CLI tests use the offline `midigenesis` executable on committed
# synthetic fixtures (provenance synthetic-test, placeholder clips; no one listened). Packages are written into the
# build tree only.

mg_test_program(mg_core_tests preference_loop_check core_standalone/preference_loop_check.cpp)
target_link_libraries(preference_loop_check PRIVATE mg_core)
mg_apply_flags(preference_loop_check)
add_test(NAME core.preference_loop COMMAND mg_core_tests preference_loop_check "${MG_FIXTURE_DIR}/listening_loop"
         "${CMAKE_CURRENT_BINARY_DIR}/mg632_preference_loop_scratch")
set_tests_properties(core.preference_loop PROPERTIES PASS_REGULAR_EXPRESSION "preference_loop_check: OK" TIMEOUT 300)

if(TARGET midigenesis)
    set(_mg_listen "${MG_FIXTURE_DIR}/listening_loop")
    set(_mg_listen_out "${CMAKE_CURRENT_BINARY_DIR}/mg632_listen_cli")
    add_test(NAME cli.listening_loop_rank_blank COMMAND midigenesis listen rank --key "${_mg_listen}/key.json" --sheet "${_mg_listen}/sheet-blank.csv" --text)
    set_tests_properties(cli.listening_loop_rank_blank PROPERTIES PASS_REGULAR_EXPRESSION
        "package lp-5e7a1c0de0000632 provenance=none owner_listening=no rated=0/8\n[^\n]*no data[^\n]*\nconsistency: unknown [(]0 of 0 repeated pairs[)]\nside_a_share: unknown [(]0 of 0 decisive choices[)]\n1[.] v1 weight=unknown preferred_over_average=unknown strength=unknown comparisons=0\n2[.] v2 weight=unknown")
    add_test(NAME cli.listening_loop_rank_synthetic COMMAND midigenesis listen rank --key "${_mg_listen}/key.json" --sheet "${_mg_listen}/sheet-synthetic.csv" --text)
    set_tests_properties(cli.listening_loop_rank_synthetic PROPERTIES PASS_REGULAR_EXPRESSION
        "package lp-5e7a1c0de0000632 provenance=synthetic-test owner_listening=no rated=8/8\n[^\n]*synthetic fixture only[^\n]*\nconsistency: 0[.]500 [(]1 of 2 repeated pairs[)]\nside_a_share: 0[.]500 [(]4 of 8 decisive choices[)]\n1[.] v1 weight=[0-9.]+ preferred_over_average=[0-9.]+ strength=[0-9.]+ comparisons=4\n2[.] v3 weight=.*note: synthetic-test ratings are a labelled fixture, not owner listening")
    add_test(NAME cli.listening_loop_rank_json COMMAND midigenesis listen rank --key "${_mg_listen}/key.json" --sheet "${_mg_listen}/sheet-synthetic.csv")
    set_tests_properties(cli.listening_loop_rank_json PROPERTIES PASS_REGULAR_EXPRESSION
        "\"consistencyRate\":0[.]5,.*\"ownerListening\":false,.*\"schema\":\"mg[.]listening[.]rank/1\",.*\"synthetic\":true")
    add_test(NAME cli.listening_loop_rank_bad_provenance COMMAND midigenesis listen rank --key "${_mg_listen}/key.json" --sheet "${_mg_listen}/sheet-bad-provenance.csv")
    set_tests_properties(cli.listening_loop_rank_bad_provenance PROPERTIES WILL_FAIL TRUE)
    add_test(NAME cli.listening_loop_rank_other_package COMMAND midigenesis listen rank --key "${_mg_listen}/key.json" --sheet "${_mg_listen}/sheet-other-package.csv")
    set_tests_properties(cli.listening_loop_rank_other_package PROPERTIES WILL_FAIL TRUE)
    add_test(NAME cli.listening_loop_package COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_mg_listen_out}")
    add_test(NAME cli.listening_loop_package_write COMMAND midigenesis listen package --variants "${_mg_listen}/variants.json"
             --out "${_mg_listen_out}/folder" --key "${_mg_listen_out}/key.json" --seed 632)
    set_tests_properties(cli.listening_loop_package_write PROPERTIES DEPENDS cli.listening_loop_package PASS_REGULAR_EXPRESSION
        "package lp-[0-9a-f]+ trials=8 repeats=2 max_side_imbalance=[01] ")
    add_test(NAME cli.listening_loop_package_key_inside COMMAND midigenesis listen package --variants "${_mg_listen}/variants.json"
             --out "${_mg_listen_out}/inside" --key "${_mg_listen_out}/inside/key.json")
    set_tests_properties(cli.listening_loop_package_key_inside PROPERTIES DEPENDS cli.listening_loop_package WILL_FAIL TRUE)
    add_test(NAME cli.listening_loop_usage COMMAND midigenesis listen rank --key "${_mg_listen}/key.json")
    set_tests_properties(cli.listening_loop_usage PROPERTIES WILL_FAIL TRUE)
    set_tests_properties(cli.listening_loop_package cli.listening_loop_package_write cli.listening_loop_package_key_inside PROPERTIES
        RESOURCE_LOCK mg632_listen_cli)
endif()
