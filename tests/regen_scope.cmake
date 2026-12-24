# the refactor plan F14-F16 (MG-1059, MG-1060, MG-1061, MG-1070, MG-1071): scoped regeneration with locks, crossing notes, stale
# revision refusal and determinism; proposals, reject and undo; region context; motif development. Included from
# tests/CMakeLists.txt. Product checks link only mg_core (mg_core_tests); the independent comparison uses the separate
# oracle program mg_oracle_smf (MG-1037) and hand-written expectations only.
set(MG_REGEN_SCOPE "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/regen_scope")

# MG-1059: AC01 locks and outside notes exact, planted changes refused with the MG-1054 location text; AC02 collision
# and clip table; AC03 stale and out-of-scope refusals through compare-and-commit; AC05 determinism, diversity count,
# stored strategy resolution and atomic refusal.
mg_test_program(mg_core_tests regen_scope_core_check core_standalone/regen_scope_check.cpp)
target_link_libraries(regen_scope_core_check PRIVATE mg_core)
mg_apply_flags(regen_scope_core_check)
add_test(NAME core.regen_scope_standalone COMMAND mg_core_tests regen_scope_core_check)
set_tests_properties(core.regen_scope_standalone PROPERTIES PASS_REGULAR_EXPRESSION "regen_scope_check: OK")
# MG-3051 (CX012-0012): a renamed track regenerates the same notes, an explicit reseed changes them, and a planted
# name-keyed regeneration is rejected by the same oracle.
mg_test_program(mg_core_tests regen_isolation_check core_standalone/regen_isolation_check.cpp)
target_link_libraries(regen_isolation_check PRIVATE mg_core)
mg_apply_flags(regen_isolation_check)
foreach(_mg_case rename:renamed_track_same_notes reseed:explicit_reseed_changes_notes planted:planted_name_keyed_stream_rejected)
    string(REPLACE ":" ";" _mg_pair "${_mg_case}")
    list(GET _mg_pair 0 _mg_mode)
    list(GET _mg_pair 1 _mg_name)
    add_test(NAME backlog.mg_3051.ac01_${_mg_name} COMMAND mg_core_tests regen_isolation_check ${_mg_mode})
    set_tests_properties(backlog.mg_3051.ac01_${_mg_name} PROPERTIES PASS_REGULAR_EXPRESSION "regen_isolation_check: OK ${_mg_mode}" TIMEOUT 300)
endforeach()
# MG-1059 FR-014: the exported base, result and planted files read by the oracle and compared with boundary_golden.txt.
add_test(NAME core.regen_scope_oracle COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>"
    "-DGOLDEN=${MG_REGEN_SCOPE}/boundary_golden.txt" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/regen_scope_oracle"
    -P "${MG_REGEN_SCOPE}/RegenScopeOracle.cmake")
set_tests_properties(core.regen_scope_oracle PROPERTIES PASS_REGULAR_EXPRESSION "regen scope oracle: OK" TIMEOUT 300)

# MG-1060: US1 audition and reject write nothing (also across a reopen), US2 accept, undo and redo exact, stale and
# out-of-scope refusals, US3 the imported hook with study eligibility. "--write DIR" writes hook.mid and out.mid.
mg_test_program(mg_core_tests regen_undo_core_check core_standalone/regen_undo_check.cpp)
target_link_libraries(regen_undo_core_check PRIVATE mg_core)
mg_apply_flags(regen_undo_core_check)
add_test(NAME core.regen_undo_standalone COMMAND mg_core_tests regen_undo_core_check)
set_tests_properties(core.regen_undo_standalone PROPERTIES PASS_REGULAR_EXPRESSION "regen_undo_check: OK")
# MG-3494: the note difference after undo, redo and reject (ac01 exact lists; ac02 against the whole-version comparison).
mg_test_program(mg_core_tests restore_difference_check core_standalone/restore_difference_check.cpp)
target_link_libraries(restore_difference_check PRIVATE mg_core)
mg_apply_flags(restore_difference_check)
add_test(NAME backlog.mg3494.ac01 COMMAND mg_core_tests restore_difference_check ac01)
add_test(NAME backlog.mg3494.ac02 COMMAND mg_core_tests restore_difference_check ac02)
set_tests_properties(backlog.mg3494.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "restore_difference_check: OK \\(ac01\\)" TIMEOUT 300)
set_tests_properties(backlog.mg3494.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "restore_difference_check: OK \\(ac02\\)" TIMEOUT 300)
# MG-1060 FR-007/FR-010: hook.mid and out.mid read only by the oracle, compared with the hand-written hook_golden.txt.
add_test(NAME core.regen_import_oracle COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>"
    "-DGOLDEN=${MG_REGEN_SCOPE}/hook_golden.txt" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/regen_import_oracle"
    -P "${MG_REGEN_SCOPE}/RegenImportOracle.cmake")
set_tests_properties(core.regen_import_oracle PROPERTIES PASS_REGULAR_EXPRESSION "regen import oracle: OK" TIMEOUT 300)

# MG-1061: region context (read-only windows), the context arm's pickup and final-beat rules against hand tick tables,
# the harmonic and rhythm join diagnostic on hand-made results, unavailable sides with the declared fallback, parity.
mg_test_program(mg_core_tests region_context_core_check core_standalone/region_context_check.cpp)
target_link_libraries(region_context_core_check PRIVATE mg_core)
mg_apply_flags(region_context_core_check)
add_test(NAME core.region_context_standalone COMMAND mg_core_tests region_context_core_check)
set_tests_properties(core.region_context_standalone PROPERTIES PASS_REGULAR_EXPRESSION "region_context_check: OK")

# MG-1062: motif continuity (independent note oracle), constraint conflict refusals with an unchanged event hash, the
# octave-shift alternative, context-only options, and the native variant generator's context mode.
mg_test_program(mg_core_tests motif_continuity_check core_standalone/motif_continuity_check.cpp)
target_link_libraries(motif_continuity_check PRIVATE mg_core)
mg_apply_flags(motif_continuity_check)
add_test(NAME core.motif_continuity COMMAND mg_core_tests motif_continuity_check)
set_tests_properties(core.motif_continuity PROPERTIES PASS_REGULAR_EXPRESSION "motif_continuity_check: OK" TIMEOUT 300)

# MG-1070: motif identity from actual notes: answers, rhythm relations and endings against the hand-written tables in
# core_standalone/motif_develop, landing as an MG-1054 finding, placement through the MG-1059 proposal path.
mg_test_program(mg_core_tests motif_develop_core_check core_standalone/motif_develop_check.cpp)
target_link_libraries(motif_develop_core_check PRIVATE mg_core)
mg_apply_flags(motif_develop_core_check)
add_test(NAME core.motif_develop_standalone COMMAND mg_core_tests motif_develop_core_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/motif_develop")
set_tests_properties(core.motif_develop_standalone PROPERTIES PASS_REGULAR_EXPRESSION "motif_develop_check: OK")

# MG-1071 US5: the optional development fold diagnostic of the MGL compiler.
mg_test_program(mg_core_tests mgl_fold_core_check core_standalone/mgl_fold_check.cpp)
target_link_libraries(mgl_fold_core_check PRIVATE mg_core)
mg_apply_flags(mgl_fold_core_check)
add_test(NAME core.mgl_fold_standalone COMMAND mg_core_tests mgl_fold_core_check)
set_tests_properties(core.mgl_fold_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mgl_fold_check: OK")

# MG-1071 US1-US3: imported motif selection, development around a protected imported hook, landing conflicts, cancel,
# and the blind audition pair; the imported-hook comparison is read only through the independent SMF oracle.
mg_test_program(mg_core_tests motif_import_core_check core_standalone/motif_import_check.cpp)
target_link_libraries(motif_import_core_check PRIVATE mg_core)
mg_apply_flags(motif_import_core_check)
add_test(NAME core.motif_import_standalone COMMAND mg_core_tests motif_import_core_check "${CMAKE_CURRENT_BINARY_DIR}/motif_import_work")
set_tests_properties(core.motif_import_standalone PROPERTIES PASS_REGULAR_EXPRESSION "motif_import_check: OK")
add_test(NAME core.motif_import_oracle COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>"
    "-DGOLDEN=${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/motif_import/hook_golden.txt"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/motif_import_oracle"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/motif_import/MotifImportOracle.cmake")
set_tests_properties(core.motif_import_oracle PROPERTIES PASS_REGULAR_EXPRESSION "motif import oracle: OK" TIMEOUT 300)

# MG-3473: locked notes (note, range, section and track locks) held over a 4/4 to 7/8 change stay unchanged when the bars on
# both sides are edited; read back only by the independent reader, with a planted cut that must be found and named.
mg_test_program(mg_core_tests lock_metre_core_check core_standalone/lock_metre_check.cpp)
target_link_libraries(lock_metre_core_check PRIVATE mg_core)
mg_apply_flags(lock_metre_core_check)
add_test(NAME core.lock_metre_sustain COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>"
    "-DTABLE=${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/lock_metre/protected.txt" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/lock_metre_oracle"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/lock_metre/LockMetreOracle.cmake")
set_tests_properties(core.lock_metre_sustain PROPERTIES TIMEOUT 300)

# MG-2208 (CAP-0567 AC-1): a chosen context section is read whole on its side (window, last own note, motif hook), through
# regeneration too; refusals leave the song unchanged; without a section the old windows are kept.
mg_test_program(mg_core_tests section_context_check core_standalone/section_context_check.cpp)
target_link_libraries(section_context_check PRIVATE mg_core)
mg_apply_flags(section_context_check)
add_test(NAME backlog.cap_0567.ac01_generate_with_chosen_section_context COMMAND mg_core_tests section_context_check)
set_tests_properties(backlog.cap_0567.ac01_generate_with_chosen_section_context PROPERTIES PASS_REGULAR_EXPRESSION "section_context_check: OK" TIMEOUT 300)

# MG-2206: the request after a one-bar edit carries only that bar (before and after) and its available neighbours plus
# the base revision id; every field of the request a recording mock received is checked against per-bar markers, a
# planted full-score leak is caught, and a stale base is refused at build and at send with no provider call.
mg_test_program(mg_core_tests bar_diff_request_check core_standalone/bar_diff_request_check.cpp)
target_link_libraries(bar_diff_request_check PRIVATE mg_core)
mg_apply_flags(bar_diff_request_check)
add_test(NAME core.bar_diff_request COMMAND mg_core_tests bar_diff_request_check)
set_tests_properties(core.bar_diff_request PROPERTIES PASS_REGULAR_EXPRESSION "bar_diff_request_check: OK")

# MG-2213: the locked sections, region locks and locked tracks a tempo, metre or key change reaches, for the studio's
# warning before commit (hand-made songs and hand-written lines).
mg_test_program(mg_core_tests tempo_key_lock_warning_check core_standalone/tempo_key_lock_warning_check.cpp)
target_link_libraries(tempo_key_lock_warning_check PRIVATE mg_core)
mg_apply_flags(tempo_key_lock_warning_check)
add_test(NAME core.tempo_key_lock_warning COMMAND mg_core_tests tempo_key_lock_warning_check)
set_tests_properties(core.tempo_key_lock_warning PROPERTIES PASS_REGULAR_EXPRESSION "tempo_key_lock_warning_check: OK")

# MG-3022: report of a scoped edit (intended and actual changed notes; prior score kept on refusal; planted false reports
# rejected by the oracle). Qt-free, in-memory; the report is returned and never stored.
mg_test_program(mg_core_tests scoped_edit_report_check core_standalone/scoped_edit_report_check.cpp)
target_link_libraries(scoped_edit_report_check PRIVATE mg_core)
mg_apply_flags(scoped_edit_report_check)
add_test(NAME backlog.mg_3022.ac01_intended_and_actual COMMAND mg_core_tests scoped_edit_report_check committed)
set_tests_properties(backlog.mg_3022.ac01_intended_and_actual PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "scoped_edit_report_check: OK committed")
add_test(NAME backlog.mg_3022.ac01_prior_score_kept_on_refusal COMMAND mg_core_tests scoped_edit_report_check refused)
set_tests_properties(backlog.mg_3022.ac01_prior_score_kept_on_refusal PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "scoped_edit_report_check: OK refused")
add_test(NAME backlog.mg_3022.ac01_planted_report_rejected COMMAND mg_core_tests scoped_edit_report_check planted)
set_tests_properties(backlog.mg_3022.ac01_planted_report_rejected PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "scoped_edit_report_check: OK planted")
