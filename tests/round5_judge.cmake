# Round 5 two-order pairwise LLM judge (MG-631). Included from tests/CMakeLists.txt. The Qt-free check links only
# mg_core and runs in every preset including core-only; the CLI tests use the offline `midigenesis` executable with
# deterministic mock judges or recorded synthetic verdicts (never a model). The provider-chain QtTest lives in
# tests/qt (globbed).

mg_test_program(mg_core_tests pairwise_judge_check core_standalone/pairwise_judge_check.cpp)
target_link_libraries(pairwise_judge_check PRIVATE mg_core)
mg_apply_flags(pairwise_judge_check)
add_test(NAME core.pairwise_judge COMMAND mg_core_tests pairwise_judge_check "${MG_FIXTURE_DIR}/judge")
set_tests_properties(core.pairwise_judge PROPERTIES PASS_REGULAR_EXPRESSION "pairwise_judge_check: OK" TIMEOUT 300)

set(_mg_judge_set "${MG_FIXTURE_DIR}/judge/fixed-set.json")
add_test(NAME cli.judge_flip_mock COMMAND midigenesis judge flip --set "${_mg_judge_set}" --mock all --text)
set_tests_properties(cli.judge_flip_mock PROPERTIES PASS_REGULAR_EXPRESSION
    "set mg631-fixed-set-v1 synthetic=true pairs=8 policy=tie threshold=0.300\nmock-judge-consistent mock=true pairs=8 valid=8 flips=0 ties=0 escalations=0 winners=8 invalid=0 provider_failed=0 uncertain=0 flip_rate=0.000 first_position_rate=0.500 usable=true\nmock-judge-first_position mock=true pairs=8 valid=8 flips=8 ties=8 escalations=0 winners=0 invalid=0 provider_failed=0 uncertain=0 flip_rate=1.000 first_position_rate=1.000 usable=false\nmock-judge-second_position mock=true pairs=8 valid=8 flips=8 ties=8 escalations=0 winners=0 invalid=0 provider_failed=0 uncertain=0 flip_rate=1.000 first_position_rate=0.000 usable=false\nmock-judge-mixed mock=true pairs=8 valid=8 flips=4 ties=4 escalations=0 winners=4 invalid=0 provider_failed=0 uncertain=0 flip_rate=0.500 first_position_rate=0.750 usable=false\nmock-judge-malformed mock=true pairs=8 valid=0 flips=0 ties=8 escalations=0 winners=0 invalid=8 provider_failed=0 uncertain=0 flip_rate=unknown first_position_rate=unknown usable=false\n")
add_test(NAME cli.judge_flip_mock_json COMMAND midigenesis judge flip --set "${_mg_judge_set}" --mock first_position --policy escalate)
set_tests_properties(cli.judge_flip_mock_json PROPERTIES PASS_REGULAR_EXPRESSION
    "\"escalations\":8,\"first_position_rate\":1.0,\"first_position_wins\":16,\"flip_rate\":1.0,\"flips\":8,\"invalid\":0,\"mock\":true,\"nondeterministic\":false,\"pairs\":8,\"provider\":\"mock-judge-first_position\"")
add_test(NAME cli.judge_flip_recorded COMMAND midigenesis judge flip --set "${_mg_judge_set}" --verdicts "${MG_FIXTURE_DIR}/judge/recorded-verdicts.jsonl" --text)
set_tests_properties(cli.judge_flip_recorded PROPERTIES PASS_REGULAR_EXPRESSION
    "recorded-fixture-steady mock=true pairs=8 valid=8 flips=0 ties=0 escalations=0 winners=8 invalid=0 provider_failed=0 uncertain=0 flip_rate=0.000 first_position_rate=0.500 usable=true\nrecorded-fixture-wobbly mock=true pairs=8 valid=7 flips=2 ties=3 escalations=0 winners=5 invalid=1 provider_failed=0 uncertain=0 flip_rate=0.286 first_position_rate=0.600 usable=true\n")
add_test(NAME cli.judge_flip_bad_set COMMAND midigenesis judge flip --set "${MG_FIXTURE_DIR}/judge/recorded-verdicts.jsonl" --mock all)
set_tests_properties(cli.judge_flip_bad_set PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.judge_flip_usage COMMAND midigenesis judge flip --set "${_mg_judge_set}")
set_tests_properties(cli.judge_flip_usage PROPERTIES WILL_FAIL TRUE)
