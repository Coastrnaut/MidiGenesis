# Quickstart: MG-4878

Build `mg_studio_tests` and `mg_core_tests`, then:

    ctest -R "mg_4878|mg_5309|mg_5354|test_run_controls_stop_sends"

With the code of the commit before the feature, `backlog.mg_4878.*` are red, except `closingAsks`, `noNoticeAfterANormalEnd`, `aFolderKeepsItsOwnRecord` and parts of the tests of ruling 596, which guard what is there already.
