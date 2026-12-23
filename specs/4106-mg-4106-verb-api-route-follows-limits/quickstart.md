# Quickstart: MG-4106

    ctest --preset agent-ninja-release --timeout 900 -V -R "^(test_verb_api_route_follows_limits|test_api_verb_route|core\.api_verb_route|test_offline_switch_stops_sending)$"

Expected: all pass. With scratchpad planted-fault-4106.patch and MG_PLANT_4106_EARLY_RETURN set, eachLimitMakesTheSessionOld and
priceShowsInNextPreview fail. New test file: re-configure first.
