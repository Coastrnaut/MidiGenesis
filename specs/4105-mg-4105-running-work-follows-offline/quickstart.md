# Quickstart: MG-4105

    ctest --preset agent-ninja-release --timeout 900 -V -R "^(core\.api_verb_route|test_running_work_follows_offline|test_composer_session|test_offline_switch_stops_sending|test_api_verb_route)$"

Expected: all pass. With scratchpad planted-faults-4105.patch applied: MG_PLANT_4105_RUN_KEPT fails offlineEndsRun;
MG_PLANT_4105_RETIRE_IGNORED fails core.api_verb_route (retireCase). The new GUI test file needs a re-configure (glob).
