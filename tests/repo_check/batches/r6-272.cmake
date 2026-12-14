# Batch plan item 272 (MG-848): governance core (architecture, Qt-free core, Qt forward declarations, workspace access,
# accessibility claims, provider privacy, threat model); parity record tests/repo_check/parity/r6-272.json.
# The configure-time mg_core link check (cmake/MidiGenesisQtFreeGuard.cmake, CTest build.qt_free_core_guard) is
# unchanged; governance.qt_free_core keeps its name, pass expression and strength.
# MG-143: module boundaries (include, link and construct rules with ADR traceability; was scripts/arch_check.py); the
# 41 cases of the former tests/scripts/test_arch_check.py run in the self-test.
mg_add_repo_check(NAME governance.architecture CHECK architecture)
mg_add_repo_check(NAME governance.architecture_negative CHECK architecture ARGS --self-test)
# B6: no Qt or network header in any mg_core source or header (was scripts/qt_free_core_check.py); the self-test
# injects each include class into a temporary copy and expects a refusal.
mg_add_repo_check(NAME governance.qt_free_core CHECK qt-free-core PASS_REGULAR_EXPRESSION "qt_free_core_check: OK")
mg_add_repo_check(NAME governance.qt_free_core_selftest CHECK qt-free-core ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: OK")
# CI fix (Qt 6.8): no elaborated 'class QXxx*' inside a namespace (was scripts/qt_forward_decl_check.py); the self-test
# runs the planted and clean fixtures of tests/fixtures/qt_forward_decl.
mg_add_repo_check(NAME governance.qt_forward_decl CHECK qt-forward-decl PASS_REGULAR_EXPRESSION "qt_forward_decl_check: OK")
mg_add_repo_check(NAME governance.qt_forward_decl_negative CHECK qt-forward-decl ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: OK")
# MG-322: no direct database access outside the storage adapter; every contract command implemented (was
# scripts/workspace_access_check.py).
mg_add_repo_check(NAME governance.workspace_access CHECK workspace-access PASS_REGULAR_EXPRESSION "workspace_access_check: OK")
mg_add_repo_check(NAME governance.workspace_access_negative CHECK workspace-access WILL_FAIL
    FIXTURE "${MG_FIXTURE_DIR}/workspace/access_negative")
# MG-323: values spliced into adapter SQL text are reported (both call sites of the fixture).
mg_add_repo_check(NAME governance.workspace_access_negative_sql CHECK workspace-access
    FIXTURE "${MG_FIXTURE_DIR}/workspace/access_negative_sql"
    PASS_REGULAR_EXPRESSION "spliced.cpp:4 .*\n.*spliced.cpp:6 ")
# MG-541: no unsupported accessibility claim in docs, accessibility specs or user-visible studio strings (was
# scripts/accessibility_claims_check.py).
mg_add_repo_check(NAME governance.accessibility_claims CHECK accessibility-claims PASS_REGULAR_EXPRESSION "accessibility claims: OK")
mg_add_repo_check(NAME governance.accessibility_claims_negative CHECK accessibility-claims ARGS --self-test
    PASS_REGULAR_EXPRESSION "accessibility claims selftest: all [0-9]+ claims detected")
# MG-495: provider privacy notice and review (was scripts/provider_privacy_check.py); the defects of the former
# tests/scripts/test_provider_privacy_check.py run in the self-test.
mg_add_repo_check(NAME governance.provider_privacy CHECK provider-privacy PASS_REGULAR_EXPRESSION "provider privacy: OK")
mg_add_repo_check(NAME governance.provider_privacy_negative CHECK provider-privacy ARGS --self-test
    PASS_REGULAR_EXPRESSION "provider privacy selftest: all [0-9]+ defects detected")
# MG-144: threat register traceability, generated threat model and tool-surface policy (was scripts/threat_check.py);
# the cases of the former tests/scripts/test_threat_check.py run in the self-test.
mg_add_repo_check(NAME governance.threat_model CHECK threat-model)
mg_add_repo_check(NAME governance.threat_model_negative CHECK threat-model ARGS --self-test)
