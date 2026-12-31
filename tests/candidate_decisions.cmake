# Studio 2.0 candidate decisions (MG-507..MG-511): keep as alternative, selective acceptance, reject and retain, candidate
# export. Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including
# core-only; the studio panel test lives in tests/gui (globbed there).

# MG-507: candidate branch promotion - selection by record or version (verified against the expected content), a
# non-colliding suggested name, keep as alternative with main's token, history and undo state and every other branch
# record unchanged (receipt and world oracle), durable verified origin (also after reopening and read-only), no origin
# for other branches, double promotion reported, nine refusals store nothing.
mg_test_program(mg_core_tests candidate_branch_promotion_core_check core_standalone/candidate_branch_promotion_check.cpp)
target_link_libraries(candidate_branch_promotion_core_check PRIVATE mg_core)
mg_apply_flags(candidate_branch_promotion_core_check)
add_test(NAME core.candidate_branch_promotion_standalone COMMAND mg_core_tests candidate_branch_promotion_core_check)
set_tests_properties(core.candidate_branch_promotion_standalone PROPERTIES PASS_REGULAR_EXPRESSION "candidate_branch_promotion_check: OK")

# MG-508: selective acceptance - track/bar previews equal to an independent oracle and writing nothing, acceptance of
# exactly the previewed version (hash) as one approval with a partial-origin decision and no merge parent, the rest of
# the candidate still acceptable, unsafe partial patches refused with nothing written (moved outside the selection, chord
# dependency, locked note, nothing to take, invalid selections, wrong hash, mismatched confirmation, stale target).
mg_test_program(mg_core_tests selective_acceptance_core_check core_standalone/selective_acceptance_check.cpp)
target_link_libraries(selective_acceptance_core_check PRIVATE mg_core)
mg_apply_flags(selective_acceptance_core_check)
add_test(NAME core.selective_acceptance_standalone COMMAND mg_core_tests selective_acceptance_core_check)
set_tests_properties(core.selective_acceptance_standalone PROPERTIES PASS_REGULAR_EXPRESSION "selective_acceptance_check: OK")

# MG-509: reject and retain - one rejection record and nothing else changed (revisions, branches, blobs, other records),
# ordered reject/restore history across reopening, refusals store nothing, a rejected candidate can still be kept,
# explicit options (restore; exact MG-389 cleanup plan or the reasons it is not offered), MG-389 rejection marks with
# eligibility unchanged, confirmed cleanup removes exactly the plan and keeps the records, restore after cleanup refused.
mg_test_program(mg_core_tests candidate_rejection_core_check core_standalone/candidate_rejection_check.cpp)
target_link_libraries(candidate_rejection_core_check PRIVATE mg_core)
mg_apply_flags(candidate_rejection_core_check)
add_test(NAME core.candidate_rejection_standalone COMMAND mg_core_tests candidate_rejection_core_check)
set_tests_properties(core.candidate_rejection_standalone PROPERTIES PASS_REGULAR_EXPRESSION "candidate_rejection_check: OK")

# MG-510: candidate export - MIDI, WAV and bundle of a candidate, an alternative and main into a fresh folder under the
# test's working directory; workspace unchanged; manifest identities (version, sequence, content and score hash,
# candidate record, origin) and independently recomputed SHA-256; MIDI re-parse, WAV parse, stored ZIP entries; no
# overwrite (whole export refused on any taken name, existing bytes unchanged), failure cleanup of only this export's
# files, free-name suggestion, sanitized names, tamper detection.
mg_test_program(mg_core_tests candidate_export_core_check core_standalone/candidate_export_check.cpp)
target_link_libraries(candidate_export_core_check PRIVATE mg_core)
mg_apply_flags(candidate_export_core_check)
add_test(NAME core.candidate_export_standalone COMMAND mg_core_tests candidate_export_core_check)
set_tests_properties(core.candidate_export_standalone PROPERTIES PASS_REGULAR_EXPRESSION "candidate_export_check: OK")

# MG-511: comparison journey fingerprint - equal after reopening the service and read-only; each planted change
# (annotation, preference, rejection fold, view preference, decision/branch/origin) detected by name.
mg_test_program(mg_core_tests comparison_journey_core_check core_standalone/comparison_journey_check.cpp)
target_link_libraries(comparison_journey_core_check PRIVATE mg_core)
mg_apply_flags(comparison_journey_core_check)
add_test(NAME core.comparison_journey_standalone COMMAND mg_core_tests comparison_journey_core_check)
set_tests_properties(core.comparison_journey_standalone PROPERTIES PASS_REGULAR_EXPRESSION "comparison_journey_check: OK")

# MG-511: the comparison journey gate on a real SQLite song file (compare, listen plan, prefer, revise, rank, decide,
# export; close, reopen and read-only reopen with an identical fingerprint, raw candidate bytes and export identities).
if(MIDIGENESIS_BUILD_QT)
    mg_add_qtest(mg_qt_tests test_comparison_journey_sqlite workspace_qt/test_comparison_journey_sqlite.cpp)
    target_link_libraries(test_comparison_journey_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
endif()

# MG-2882: propose a track/bar subset of a candidate (specs/2882-mg-2882-additions-mg-508-pcps).
mg_test_program(mg_core_tests propose_selection_check core_standalone/propose_selection_check.cpp)
target_link_libraries(propose_selection_check PRIVATE mg_core)
mg_apply_flags(propose_selection_check)
add_test(NAME backlog.mg_2882.ac01_propose_selection COMMAND mg_core_tests propose_selection_check propose)
set_tests_properties(backlog.mg_2882.ac01_propose_selection PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "propose_selection_check: OK propose \\(3 identities equal, target \\+0 then \\+1, draft \\+1, oracle notes equal\\)")
add_test(NAME backlog.mg_2882.ac01_refusals COMMAND mg_core_tests propose_selection_check refusals)
set_tests_properties(backlog.mg_2882.ac01_refusals PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "propose_selection_check: OK refusals \\(unsafe, preview, stale, locked, agent approval, read-only: 0 versions written\\)")
add_test(NAME backlog.mg_2882.ac01_planted COMMAND mg_core_tests propose_selection_check planted)
set_tests_properties(backlog.mg_2882.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "propose_selection_check: OK planted \\(2/2 caught\\)")

# MG-2448: whether a timed-out edit landed, and the one-candidate restore with its true Original
# (specs/2448-mg-2448-extends-mg-339-durable-proposal-receipt); each _planted test runs the same oracle against the
# MG-339 view (request state alone / latest head as Original) and passes only when it fails.
mg_test_program(mg_core_tests receipt_landing_check core_standalone/receipt_landing_check.cpp)
target_link_libraries(receipt_landing_check PRIVATE mg_core)
mg_apply_flags(receipt_landing_check)
add_test(NAME backlog.r8_175.ac01 COMMAND mg_core_tests receipt_landing_check landing)
set_tests_properties(backlog.r8_175.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "receipt_landing_check: OK landing \\(4 states, landed after undo, base mismatch refused\\)")
add_test(NAME backlog.r8_175.ac01_planted COMMAND mg_core_tests receipt_landing_check landing-planted)
set_tests_properties(backlog.r8_175.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "receipt_landing_check: OK planted \\(landing-planted caught\\)")
add_test(NAME backlog.r8_175.ac02 COMMAND mg_core_tests receipt_landing_check restore)
set_tests_properties(backlog.r8_175.ac02 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "receipt_landing_check: OK restore \\(0 after an interrupted write, 1 after reopen, Original is the base\\)")
add_test(NAME backlog.r8_175.ac02_planted COMMAND mg_core_tests receipt_landing_check restore-planted)
set_tests_properties(backlog.r8_175.ac02_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "receipt_landing_check: OK planted \\(restore-planted caught\\)")

# MG-2481: promotion preview states and note delta, and the note lineage of a promoted alternative
# (specs/2481-mg-2481-extends-mg-388-candidate-promotion); each _planted test runs the same oracle against MG-388's
# hash-only view / an all-candidate lineage and passes only when it fails.
mg_test_program(mg_core_tests promotion_view_check core_standalone/promotion_view_check.cpp)
target_link_libraries(promotion_view_check PRIVATE mg_core)
mg_apply_flags(promotion_view_check)
add_test(NAME backlog.r8_208.ac01 COMMAND mg_core_tests promotion_view_check preview)
set_tests_properties(backlog.r8_208.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "promotion_view_check: OK preview \\(5 states, 4 note changes with values, nothing stored\\)")
add_test(NAME backlog.r8_208.ac01_planted COMMAND mg_core_tests promotion_view_check preview-planted)
set_tests_properties(backlog.r8_208.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "promotion_view_check: OK planted \\(preview-planted caught\\)")
add_test(NAME backlog.r8_208.ac02 COMMAND mg_core_tests promotion_view_check lineage)
set_tests_properties(backlog.r8_208.ac02 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "promotion_view_check: OK lineage \\(8 notes credited, 1 removed, later edit named\\)")
add_test(NAME backlog.r8_208.ac02_planted COMMAND mg_core_tests promotion_view_check lineage-planted)
set_tests_properties(backlog.r8_208.ac02_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "promotion_view_check: OK planted \\(lineage-planted caught\\)")
# MG-3025: the places of the changed notes and the conflicts that staging the candidate reports
# (specs/3025-mg-3025-cap-workspace-locks-promotion-preview-eng).
add_test(NAME backlog.mg_3025.ac01_changed_notes_with_timing COMMAND mg_core_tests promotion_view_check timing)
set_tests_properties(backlog.mg_3025.ac01_changed_notes_with_timing PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "promotion_view_check: OK timing")
add_test(NAME backlog.mg_3025.ac01_conflicting_edits COMMAND mg_core_tests promotion_view_check conflicts)
set_tests_properties(backlog.mg_3025.ac01_conflicting_edits PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "promotion_view_check: OK conflicts")
# MG-5379: the same in the words that the studio's Promote candidate shows (specs/5379-mg-5379-promote-window-shows-changes-and-conflicts).
add_test(NAME backlog.mg_5379.words COMMAND mg_core_tests promotion_view_check words)
set_tests_properties(backlog.mg_5379.words PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "promotion_view_check: OK words")

# MG-2011 (CAP-0436 AC-1): a rejected candidate cannot be promoted - staging and accepting (whole or limited, staged before
# the rejection) refused with ws.promote.rejected and nothing stored; keep-as-alternative unchanged (MG-509); reinstated
# promotes; planted F1 (the check on a never-rejected candidate's promotion reports it). In memory, offline.
mg_test_program(mg_core_tests rejected_promotion_check core_standalone/rejected_promotion_check.cpp)
target_link_libraries(rejected_promotion_check PRIVATE mg_core)
mg_apply_flags(rejected_promotion_check)
add_test(NAME backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o COMMAND mg_core_tests rejected_promotion_check)
set_tests_properties(backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o PROPERTIES PASS_REGULAR_EXPRESSION "rejected_promotion_check: OK" TIMEOUT 300)
# end MG-2011

# MG-4888: the rejection records of the window and of `studio proposals reject` (also an older program's alone) refuse a
# promotion and show in the list of rejected versions; withdrawn, they do not. In memory, offline.
mg_test_program(mg_core_tests rejected_proposal_records_check core_standalone/rejected_proposal_records_check.cpp)
target_link_libraries(rejected_proposal_records_check PRIVATE mg_core)
mg_apply_flags(rejected_proposal_records_check)
add_test(NAME core.rejected_proposal_records COMMAND mg_core_tests rejected_proposal_records_check)
set_tests_properties(core.rejected_proposal_records PROPERTIES PASS_REGULAR_EXPRESSION "rejected_proposal_records_check: OK" TIMEOUT 300)

# MG-2900: a rejection from the inbox, Candidate decisions or the command line, also as older programs wrote it, and one from an
# older composer session, is listed, refused at promotion, restored as the same proposal and then promoted. In memory, offline.
mg_test_program(mg_core_tests rejection_sources_check core_standalone/rejection_sources_check.cpp)
target_link_libraries(rejection_sources_check PRIVATE mg_core)
mg_apply_flags(rejection_sources_check)
add_test(NAME core.rejection_sources COMMAND mg_core_tests rejection_sources_check)
set_tests_properties(core.rejection_sources PROPERTIES PASS_REGULAR_EXPRESSION "rejection_sources_check: OK" TIMEOUT 300)

# MG-2901: which drafts the song's versions took, and the waiting rows of a saved session that follow from it. In memory, offline.
mg_test_program(mg_core_tests decided_drafts_check core_standalone/decided_drafts_check.cpp)
target_link_libraries(decided_drafts_check PRIVATE mg_core)
mg_apply_flags(decided_drafts_check)
add_test(NAME core.decided_drafts COMMAND mg_core_tests decided_drafts_check)
set_tests_properties(core.decided_drafts PROPERTIES PASS_REGULAR_EXPRESSION "decided_drafts_check: OK" TIMEOUT 300)

# MG-3359 (AC-1): the verse of one candidate and the chorus of another accepted together - one preview equal to an oracle,
# one version and one approve decision naming both parts; overlap, wrong hash, stale head, too long a record and part counts
# refused with nothing written; one part = the MG-508 preview; undo restores the exact previous version. In memory.
mg_test_program(mg_core_tests combined_acceptance_check core_standalone/combined_acceptance_check.cpp)
target_link_libraries(combined_acceptance_check PRIVATE mg_core)
mg_apply_flags(combined_acceptance_check)
add_test(NAME backlog.mg_3359.ac01_verse_and_chorus_together COMMAND mg_core_tests combined_acceptance_check)
set_tests_properties(backlog.mg_3359.ac01_verse_and_chorus_together PROPERTIES PASS_REGULAR_EXPRESSION "combined_acceptance_check: OK" TIMEOUT 300)
# end MG-3359
