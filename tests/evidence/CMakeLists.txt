# Round 7 mg_evidence tests (MG-906 onward; tools/evidence). Included from tests/CMakeLists.txt. CTest names start
# with `evidence.` (label evidence) or `governance.` (label governance). Planted fixtures only; never the holdout.

# MG-906: skeleton (help, version, envelope, exit codes, canonical forms) and the Qt/network guard proof.
add_test(NAME evidence.r7_skeleton
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/skeleton"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_skeleton" -P "${CMAKE_CURRENT_LIST_DIR}/skeleton/skeleton.cmake")
set_tests_properties(evidence.r7_skeleton PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_skeleton: OK")
add_test(NAME governance.r7_evidence_no_qt
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_evidence_no_qt"
                 -P "${CMAKE_CURRENT_LIST_DIR}/no_qt.cmake")
set_tests_properties(governance.r7_evidence_no_qt PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_evidence_no_qt: OK")

# MG-907: equiv compare/export/report on planted pairs, the condition 9 real-shaped E35 pair and a planted git
# repository; equiv run refusals (all before any process starts) and old-vs-new runs with a stand-in runner.
add_test(NAME evidence.r7_equiv_compare
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}/equiv"
                 "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_equiv_compare"
                 -P "${CMAKE_CURRENT_LIST_DIR}/equiv/compare.cmake")
set_tests_properties(evidence.r7_equiv_compare PROPERTIES LABELS evidence TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_equiv_compare: OK")
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_equiv_refuses_registered
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_equiv_refuses_registered"
                     -P "${CMAKE_CURRENT_LIST_DIR}/equiv/refuses.cmake")
    set_tests_properties(evidence.r7_equiv_refuses_registered PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_equiv_refuses_registered: OK")
endif()

# MG-908: registry check/write/order/reuse-key, selfcheck and transcript verify against the Python oracle
# (tests/evidence/registry/oracle.py over evidence.py and studio.py) on the repository's registry, planted registry
# defects, the MG-790 planted root and its eight defects, the slot binaries in development mode, the real E35 dev run
# folder and a session recorded against the real studio host; secret-like arguments refused. Logs: rows O1, O4, O6.
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_registry
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_registry"
                     -P "${CMAKE_CURRENT_LIST_DIR}/registry/registry.cmake")
    set_tests_properties(evidence.r7_registry PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_registry: OK")
endif()
# selfcheck and transcript start the studio CLI (midigenesis_ws, a Qt target), so the Qt-free core build skips them.
if(Python3_EXECUTABLE AND TARGET midigenesis_studio_core AND TARGET midigenesis AND TARGET mg_repo_check
   AND TARGET midigenesis_ws)
    add_test(NAME evidence.r7_selfcheck
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DOBSERVER=$<TARGET_FILE:mg_repo_check>"
                     "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_selfcheck"
                     -P "${CMAKE_CURRENT_LIST_DIR}/registry/selfcheck.cmake")
    set_tests_properties(evidence.r7_selfcheck PROPERTIES LABELS evidence TIMEOUT 1800 PROCESSORS 2
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_selfcheck: OK")
    add_test(NAME evidence.r7_transcript
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DREPO=${PROJECT_SOURCE_DIR}" "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_transcript"
                     -P "${CMAKE_CURRENT_LIST_DIR}/registry/transcript.cmake")
    set_tests_properties(evidence.r7_transcript PROPERTIES LABELS evidence TIMEOUT 900
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_transcript: OK")
endif()

# MG-912: results write/check and cards fold/check against evidence.py on planted roots (oracle.py per folder).
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_results
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_results" -P "${CMAKE_CURRENT_LIST_DIR}/results/results.cmake")
    set_tests_properties(evidence.r7_results PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_results: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_results: FAILED")
endif()
if(Python3_EXECUTABLE AND TARGET midigenesis_ws)
    add_test(NAME evidence.r7_cards
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSTUDIO=$<TARGET_FILE:midigenesis_ws>"
                     "-DPYTHON=${Python3_EXECUTABLE}" "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_cards"
                     -P "${CMAKE_CURRENT_LIST_DIR}/cards/cards.cmake")
    set_tests_properties(evidence.r7_cards PROPERTIES LABELS evidence TIMEOUT 3600
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" PASS_REGULAR_EXPRESSION "r7_cards: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_cards: FAILED")
endif()

# MG-910: bundle write/verify/compare and lineage write/query/check against evidence.py (bundle/oracle.py).
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_bundle
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_bundle" -P "${CMAKE_CURRENT_LIST_DIR}/bundle/bundle.cmake")
    set_tests_properties(evidence.r7_bundle PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_bundle: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_bundle: FAILED")
endif()

# MG-911: claims holm/table and tables render/drift against evidence.py (claims/oracle.py).
if(Python3_EXECUTABLE)
    add_test(NAME evidence.r7_claims
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DPYTHON=${Python3_EXECUTABLE}"
                     "-DWORK=${CMAKE_BINARY_DIR}/evidence/r7_claims" -P "${CMAKE_CURRENT_LIST_DIR}/claims/claims.cmake")
    set_tests_properties(evidence.r7_claims PROPERTIES LABELS evidence TIMEOUT 600
                         PASS_REGULAR_EXPRESSION "r7_claims: OK"
                         FAIL_REGULAR_EXPRESSION "FAIL |r7_claims: FAILED")
endif()

# Round 7 M1 entry migrations (MG-930..934): oracle exports, equivalence and entry-command tests.
include("${CMAKE_CURRENT_LIST_DIR}/entries/CMakeLists.txt")
