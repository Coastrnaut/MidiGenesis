# AI song flow - contextual AI actions and the AI activity view (MG-594, MG-595).
# Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only; the
# Qt tests live in tests/gui (globbed).

# MG-594: contextual AI actions - targets with locked tracks excluded, request validation, read-only previews equal to
# what is stored, candidates held in the approval inbox with the branch head unchanged, approval equals the preview,
# stale / agent / read-only / no-change / unavailable-provider refusals, mock provider seam (dispatch before call,
# refused and failed outcomes), replay as interrupted / uncertain.
mg_test_program(mg_core_tests contextual_actions_check core_standalone/contextual_actions_check.cpp)
target_link_libraries(contextual_actions_check PRIVATE mg_core)
mg_apply_flags(contextual_actions_check)
add_test(NAME core.contextual_actions COMMAND mg_core_tests contextual_actions_check)
set_tests_properties(core.contextual_actions PROPERTIES PASS_REGULAR_EXPRESSION "contextual_actions_check: OK" TIMEOUT 300)
# MG-3111: a notes-per-bar range for a regeneration: the preview reports the realised value and "met"; requests without it
# keep their bytes; bad ranges are refused; the line check rejects three planted faults.
mg_test_program(mg_core_tests steering_per_bar_check core_standalone/steering_per_bar_check.cpp)
target_link_libraries(steering_per_bar_check PRIVATE mg_core)
mg_apply_flags(steering_per_bar_check)
foreach(_case ac01 ac01_unchanged ac01_refusals ac01_planted)
    add_test(NAME backlog.mg_3111.${_case} COMMAND mg_core_tests steering_per_bar_check ${_case})
    set_tests_properties(backlog.mg_3111.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "steering_per_bar_check ${_case}: OK" TIMEOUT 300)
endforeach()

# MG-595: AI activity view - durable records only: idle song, counted session progress (no percent or estimate), working
# tasks from the task cards, approvals equal to the inbox, recorded cost as a labelled estimate with unknowns named,
# uncertain contextual actions, links on every row, closed sessions not "now", nothing written.
mg_test_program(mg_core_tests ai_activity_check core_standalone/ai_activity_check.cpp)
target_link_libraries(ai_activity_check PRIVATE mg_core)
mg_apply_flags(ai_activity_check)
add_test(NAME core.ai_activity COMMAND mg_core_tests ai_activity_check)
set_tests_properties(core.ai_activity PROPERTIES PASS_REGULAR_EXPRESSION "ai_activity_check: OK" TIMEOUT 300)
# MG-2583 (backlog.r8_310.ac01, extends MG-595): a cancelled song stays visible with what was sent after the cancel, and
# counts never recorded after a restart are named unknown
# (specs/2583-mg-2583-extends-mg-595-ai-activity-view-privacy-provider-consent-or).
mg_test_program(mg_core_tests ai_activity_cancel_check core_standalone/ai_activity_cancel_check.cpp)
target_link_libraries(ai_activity_cancel_check PRIVATE mg_core)
mg_apply_flags(ai_activity_cancel_check)
add_test(NAME backlog.r8_310.ac01 COMMAND mg_core_tests ai_activity_cancel_check)
set_tests_properties(backlog.r8_310.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "ai_activity_cancel_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT AND TARGET test_ai_activity_view)
    # MG-595: starts a studio window over an on-disk song workspace.
    set_tests_properties(test_ai_activity_view PROPERTIES TIMEOUT 300)
endif()

# MG-4048: a contextual AI action stores each answer before the next request; good, good, failure keeps two candidates,
# counts three requests and names the failure; a store failure stops the sending; seams without onAnswer as before.
mg_test_program(mg_core_tests mg4048_context_answers_kept core_standalone/mg4048_context_answers_kept.cpp)
target_link_libraries(mg4048_context_answers_kept PRIVATE mg_core)
mg_apply_flags(mg4048_context_answers_kept)
add_test(NAME backlog.mg4048.ac01_answers_kept_core COMMAND mg_core_tests mg4048_context_answers_kept)
set_tests_properties(backlog.mg4048.ac01_answers_kept_core PROPERTIES PASS_REGULAR_EXPRESSION "mg4048_context_answers_kept ac01: OK" TIMEOUT 300)

# MG-4400: the answers stored before a later one could not be stored are listed at once; the hand-over can be tried again.
mg_test_program(mg_core_tests mg4400_earlier_answers_check core_standalone/mg4400_earlier_answers_check.cpp)
target_link_libraries(mg4400_earlier_answers_check PRIVATE mg_core)
mg_apply_flags(mg4400_earlier_answers_check)
add_test(NAME backlog.mg4400.ac01_answers_listed_core COMMAND mg_core_tests mg4400_earlier_answers_check)
set_tests_properties(backlog.mg4400.ac01_answers_listed_core PROPERTIES PASS_REGULAR_EXPRESSION "mg4400_earlier_answers_check: OK" TIMEOUT 300)

# MG-4448: an answer that could not be stored is handed over and stored later, once, on the version it was made for.
mg_test_program(mg_core_tests mg4448_unstored_answer_check core_standalone/mg4448_unstored_answer_check.cpp)
target_link_libraries(mg4448_unstored_answer_check PRIVATE mg_core)
mg_apply_flags(mg4448_unstored_answer_check)
add_test(NAME core.mg4448_unstored_answer COMMAND mg_core_tests mg4448_unstored_answer_check)
set_tests_properties(core.mg4448_unstored_answer PROPERTIES PASS_REGULAR_EXPRESSION "mg4448_unstored_answer_check: OK" TIMEOUT 300)

# MG-4131: an AI answer is judged with the tuning of its song (tuned_answer_check); a refused answer that was received says why
# in words and is kept (refused_answer_check). Scripted MOCK answers only.
foreach(_ta_program tuned_answer_check refused_answer_check)
    mg_test_program(mg_core_tests ${_ta_program} core_standalone/${_ta_program}.cpp)
    target_link_libraries(${_ta_program} PRIVATE mg_core)
    mg_apply_flags(${_ta_program})
endforeach()
foreach(_ta "ac01_every_route;tuned_answer_check;routes" "ac02_ranges_as_before;tuned_answer_check;standard"
            "ac03_opened_song;tuned_answer_check;opened" "ac04_no_repair_request;tuned_answer_check;repair"
            "ac01_later_checks;tuned_answer_check;later" "ac05_refused_kept;refused_answer_check;kept"
            "ac05_store_failure_stops;refused_answer_check;store_failure" "ac05_refused_revision;refused_answer_check;revision"
            "ac05_old_song;refused_answer_check;old_song" "ac05_no_model_words;refused_answer_check;private"
            "ac05_reason_in_words;refused_answer_check;words")
    list(GET _ta 0 _ta_name)
    list(GET _ta 1 _ta_program)
    list(GET _ta 2 _ta_mode)
    add_test(NAME backlog.mg_4131.${_ta_name} COMMAND mg_core_tests ${_ta_program} ${_ta_mode})
    set_tests_properties(backlog.mg_4131.${_ta_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "${_ta_program} ${_ta_mode}: OK" TIMEOUT 300)
endforeach()

# MG-4969: the answer of another model than the pinned one is kept as a refused answer.
add_test(NAME backlog.mg_4969.other_model_notes_kept COMMAND mg_core_tests refused_answer_check other_model)
set_tests_properties(backlog.mg_4969.other_model_notes_kept PROPERTIES PASS_REGULAR_EXPRESSION "refused_answer_check other_model: OK" TIMEOUT 300)

# MG-4148: a steered Regenerate or Vary stays in the range of the instrument, and a preview in which nothing changes says why.
mg_test_program(mg_core_tests steering_range_check core_standalone/steering_range_check.cpp)
target_link_libraries(steering_range_check PRIVATE mg_core)
mg_apply_flags(steering_range_check)
foreach(_sr "ac01_playable_instruments;instruments" "ac01_playable_edges;edges" "ac02_refusal_in_words;words"
            "ac03_lead_and_unsteered_as_before;pin" "ac04_tuned_guitar;tuned")
    list(GET _sr 0 _sr_name)
    list(GET _sr 1 _sr_mode)
    add_test(NAME backlog.mg_4148.${_sr_name} COMMAND mg_core_tests steering_range_check ${_sr_mode})
    set_tests_properties(backlog.mg_4148.${_sr_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "steering_range_check ${_sr_mode}: OK" TIMEOUT 300)
endforeach()
