# Batch plan item 270 (MG-846): UX glossary, trust language, task analysis, keyboard journey and task success checks;
# parity record tests/repo_check/parity/r6-270.json. The former Python harnesses are the --self-test of each subcommand.
# MG-310: glossary and label consistency in tools/repo_check/data/ux (was scripts/ux_glossary_check.py).
mg_add_repo_check(NAME ux.glossary CHECK ux-glossary
    PASS_REGULAR_EXPRESSION "glossary: 17/17 terms, [0-9]+ workflows, [0-9]+ files scanned, 0 defects")
mg_add_repo_check(NAME ux.glossary_negative CHECK ux-glossary ARGS --self-test)
# MG-313: error and trust language (was scripts/ux_trust_check.py); `mg_repo_check ux-trust render` regenerates the doc.
mg_add_repo_check(NAME ux.trust_language CHECK ux-trust ARGS check
    PASS_REGULAR_EXPRESSION "trust language: [0-9]+ labels, [0-9]+ messages, 0 defects")
mg_add_repo_check(NAME ux.trust_language_negative CHECK ux-trust ARGS --self-test)
# MG-303: task analysis against the MG-302 inventory (was scripts/task_analysis_check.py).
mg_add_repo_check(NAME ux.task_analysis CHECK task-analysis)
mg_add_repo_check(NAME ux.task_analysis_negative CHECK task-analysis ARGS --self-test)
# MG-568: keyboard-only journey document (was scripts/keyboard_journey_check.py and its --self-test).
mg_add_repo_check(NAME governance.keyboard_journey CHECK keyboard-journey PASS_REGULAR_EXPRESSION "keyboard_journey_check: OK")
mg_add_repo_check(NAME governance.keyboard_journey_negative CHECK keyboard-journey ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: OK")
# MG-552..MG-557, MG-606: task success reports (was scripts/task_success_check.py). The checker self-test runs the
# committed fixtures; each record test checks a recorded Release report of this host. Several --require-acceptance
# options accumulate exactly like one ';'-separated list (no list separator travels through the CTest driver).
mg_add_repo_check(NAME usability.task_success_checker CHECK task-success
    ARGS --selftest "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/usability"
    PASS_REGULAR_EXPRESSION "task_success_check: selftest OK cases=14")
# Record fixtures: byte copies of the recorded reports (owner 2026-12-05: .autonomy/evidence/ is no longer in git).
set(_mg846_ev "${PROJECT_SOURCE_DIR}/tests/fixtures/records")
mg_add_repo_check(NAME usability.task_success_record CHECK task-success
    ARGS "${_mg846_ev}/MG-552/task-success.json" --record --require first_song,edit,arrangement,compare,restore,resume
    PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=6 runs=3")
mg_add_repo_check(NAME usability.new_user_record CHECK task-success
    ARGS "${_mg846_ev}/MG-553/new-user.json" --record --require new_user,new_user_workspace
         --require-acceptance new_user:no_credentials=met --require-acceptance new_user:workspace_before_compose=met
         --require-acceptance new_user_workspace:no_credentials=met
         --require-acceptance new_user_workspace:workspace_before_compose=met
    PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=2 runs=3")
mg_add_repo_check(NAME usability.professional_record CHECK task-success
    ARGS "${_mg846_ev}/MG-554/professional.json" --record --require professional
         --require-acceptance professional:shared_revision=met --require-acceptance professional:no_inactive_track_change=met
    PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3")
mg_add_repo_check(NAME usability.guided_record CHECK task-success
    ARGS "${_mg846_ev}/MG-555/guided.json" --record --require guided
         --require-acceptance guided:main_only_when_authorized=met --require-acceptance guided:decisions_saved=met
    PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3")
mg_add_repo_check(NAME usability.collaborative_record CHECK task-success
    ARGS "${_mg846_ev}/MG-556/collaborative.json" --record --require collaborative
         --require-acceptance collaborative:draft_persists=met --require-acceptance collaborative:main_protected=met
    PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3")
mg_add_repo_check(NAME usability.autonomous_record CHECK task-success
    ARGS "${_mg846_ev}/MG-557/autonomous.json" --record --require autonomous
         --require-acceptance autonomous:no_main_overwrite=met --require-acceptance autonomous:no_unapproved_provider_calls=met
    PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=1 runs=3")
mg_add_repo_check(NAME usability.round4_journeys_record CHECK task-success
    ARGS "${_mg846_ev}/MG-606/round4-journeys.json" --record
         --require r4_start_offline,r4_claude_connect,r4_local_detect,r4_fallback,r4_ai_song,r4_tool_loop,r4_tabs,r4_review
         --require-acceptance r4_start_offline:nothing_contacted=met --require-acceptance r4_claude_connect:connected_with_consent=met
         --require-acceptance r4_local_detect:loopback_only=met --require-acceptance r4_fallback:fallback_announced_once=met
         --require-acceptance r4_ai_song:main_unchanged_until_approval=met --require-acceptance r4_tool_loop:tool_loop_offered=met
    PASS_REGULAR_EXPRESSION "task_success_check: OK journeys=8 runs=3")
unset(_mg846_ev)
