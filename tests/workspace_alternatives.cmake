# Studio 2.0 persistent versions and alternatives (MG-382..MG-386). Included from tests/CMakeLists.txt. Qt-free checks link
# only mg_core and run in every preset including core-only; studio tests that need Qt live in tests/gui (globbed there).

# MG-382: branch switch - round trip keeps heads and undo state, switching writes nothing, unknown/archived refused,
# cross-branch guard on every approval path (even with equal heads), pending work per branch, synchronization only on
# the session's branch, selection carry against an independent oracle.
mg_test_program(mg_core_tests workspace_branch_switch_core_check core_standalone/workspace_branch_switch_check.cpp)
target_link_libraries(workspace_branch_switch_core_check PRIVATE mg_core)
mg_apply_flags(workspace_branch_switch_core_check)
add_test(NAME core.workspace_branch_switch_standalone COMMAND mg_core_tests workspace_branch_switch_core_check)
set_tests_properties(core.workspace_branch_switch_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_branch_switch_check: OK")

# MG-383: version diff - planted additions, removals, moves (start and track), field changes and every lock kind
# reported exactly by identity; chords, sections, constraints, plan and song settings; 500 seeded edit sequences against
# an independent oracle; resolution by revision id, branch and named version; nothing written; 100k-note timing.
mg_test_program(mg_core_tests workspace_version_diff_core_check core_standalone/workspace_version_diff_check.cpp)
target_link_libraries(workspace_version_diff_core_check PRIVATE mg_core)
mg_apply_flags(workspace_version_diff_core_check)
add_test(NAME core.workspace_version_diff_standalone COMMAND mg_core_tests workspace_version_diff_core_check)
set_tests_properties(core.workspace_version_diff_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_version_diff_check: OK")

# MG-378 follow-up (scoped with MG-382..MG-386): agent paths pass provider profile and model into the change request, so
# agent versions and the person's approvals of them name their provider in the revision metadata.
mg_test_program(mg_core_tests workspace_agent_provider_core_check core_standalone/workspace_agent_provider_check.cpp)
target_link_libraries(workspace_agent_provider_core_check PRIVATE mg_core)
mg_apply_flags(workspace_agent_provider_core_check)
add_test(NAME core.workspace_agent_provider_standalone COMMAND mg_core_tests workspace_agent_provider_core_check)
set_tests_properties(core.workspace_agent_provider_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_agent_provider_check: OK")

# MG-384: selective merge - three-way rule table per item kind, scope by tracks and region, chords/sections/constraints
# on request, plan never merged, locks never changed (note, track, chord, region), renumbering of independently created
# notes, no-ancestor and nothing-to-merge refusals, merge commit with two parents and a clean graph, conflicts and stale
# targets refused with nothing written, 300 seeded scenarios against an independent oracle.
mg_test_program(mg_core_tests workspace_selective_merge_core_check core_standalone/workspace_selective_merge_check.cpp)
target_link_libraries(workspace_selective_merge_core_check PRIVATE mg_core)
mg_apply_flags(workspace_selective_merge_core_check)
add_test(NAME core.workspace_selective_merge_standalone COMMAND mg_core_tests workspace_selective_merge_core_check)
set_tests_properties(core.workspace_selective_merge_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_selective_merge_check: OK")

# MG-3563: a merge brings the tempo, key and motifs that only the other version changed and names every song-wide part it leaves out.
mg_test_program(mg_core_tests merge_song_parts_check core_standalone/merge_song_parts_check.cpp)
target_link_libraries(merge_song_parts_check PRIVATE mg_core)
mg_apply_flags(merge_song_parts_check)
add_test(NAME ws.merge_song_parts COMMAND mg_core_tests merge_song_parts_check)
set_tests_properties(ws.merge_song_parts PROPERTIES PASS_REGULAR_EXPRESSION "merge_song_parts_check: OK")

# MG-1626 (CAP-0227 AC-1): a region merge names every changed note, chord and section that starts before the region and
# sounds or lasts into it (partial_overlap); items starting inside are taken whole.
mg_test_program(mg_core_tests partial_overlap_check core_standalone/partial_overlap_check.cpp)
target_link_libraries(partial_overlap_check PRIVATE mg_core)
mg_apply_flags(partial_overlap_check)
add_test(NAME backlog.cap_0227.ac01_partial_overlap_detected COMMAND mg_core_tests partial_overlap_check)
set_tests_properties(backlog.cap_0227.ac01_partial_overlap_detected PROPERTIES PASS_REGULAR_EXPRESSION "partial_overlap_check: OK" TIMEOUT 300)

# MG-385: three-way conflict contract - rows with base/current/incoming text and allowed options, deterministic over
# repeats and seeded merges, every choice applied exactly, invalid resolution sets refused, locked rows keep current,
# no rows without a common ancestor (pure call and a separate-root branch), resolving writes nothing, merge commit.
mg_test_program(mg_core_tests workspace_merge_conflicts_core_check core_standalone/workspace_merge_conflicts_check.cpp)
target_link_libraries(workspace_merge_conflicts_core_check PRIVATE mg_core)
mg_apply_flags(workspace_merge_conflicts_core_check)
add_test(NAME core.workspace_merge_conflicts_standalone COMMAND mg_core_tests workspace_merge_conflicts_core_check)
set_tests_properties(core.workspace_merge_conflicts_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_merge_conflicts_check: OK")

# MG-386: revision restore - restored content hash equals the target (by id, name and another branch), one version and
# one restore decision more, metadata target, every earlier version still loadable and verified, undo/redo, preview equal
# to the version diff, refusals (nothing to restore, unknown, stale, read-only) write nothing.
mg_test_program(mg_core_tests workspace_revision_restore_core_check core_standalone/workspace_revision_restore_check.cpp)
target_link_libraries(workspace_revision_restore_core_check PRIVATE mg_core)
mg_apply_flags(workspace_revision_restore_core_check)
add_test(NAME core.workspace_revision_restore_standalone COMMAND mg_core_tests workspace_revision_restore_core_check)
set_tests_properties(core.workspace_revision_restore_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_revision_restore_check: OK")

# MG-2479 (extends MG-386): looking back and listening to an earlier version leave the song, its history and the playback
# position alone; the planted copies (a browse that restores or moves the position, an audition that changes the song) are rejected.
mg_test_program(mg_core_tests revision_audition_check core_standalone/revision_audition_check.cpp)
target_link_libraries(revision_audition_check PRIVATE mg_core)
mg_apply_flags(revision_audition_check)
add_test(NAME backlog.r8_206.ac01_browse_keeps_playback_and_song COMMAND mg_core_tests revision_audition_check browse)
set_tests_properties(backlog.r8_206.ac01_browse_keeps_playback_and_song PROPERTIES PASS_REGULAR_EXPRESSION "revision_audition_check: OK browse" TIMEOUT 300)
add_test(NAME backlog.r8_206.ac01_planted_browse_rejected COMMAND mg_core_tests revision_audition_check planted_browse)
set_tests_properties(backlog.r8_206.ac01_planted_browse_rejected PROPERTIES PASS_REGULAR_EXPRESSION "revision_audition_check: OK planted_browse" TIMEOUT 300)
add_test(NAME backlog.r8_206.ac02_audition_prior_version COMMAND mg_core_tests revision_audition_check audition)
set_tests_properties(backlog.r8_206.ac02_audition_prior_version PROPERTIES PASS_REGULAR_EXPRESSION "revision_audition_check: OK audition" TIMEOUT 300)
add_test(NAME backlog.r8_206.ac02_planted_audition_rejected COMMAND mg_core_tests revision_audition_check planted_audition)
set_tests_properties(backlog.r8_206.ac02_planted_audition_rejected PROPERTIES PASS_REGULAR_EXPRESSION "revision_audition_check: OK planted_audition" TIMEOUT 300)

# MG-387: history search - planted agent, provider, time-edge, instrument, section and decision filters; 200 seeded
# histories x 20 queries equal to the reference scan (content and order), paging without repeats or gaps, examined
# entries bounded by the most selective filter, incremental extension equal to a rebuild, nothing written; timing.
mg_test_program(mg_core_tests workspace_history_search_core_check core_standalone/workspace_history_search_check.cpp)
target_link_libraries(workspace_history_search_core_check PRIVATE mg_core)
mg_apply_flags(workspace_history_search_core_check)
add_test(NAME core.workspace_history_search_standalone COMMAND mg_core_tests workspace_history_search_core_check)
set_tests_properties(core.workspace_history_search_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_history_search_check: OK" TIMEOUT 600)

# MG-1619 (CAP-0225 AC-1): the history's section filter finds sustained notes, tempo and key changes that sound in a section.
mg_test_program(mg_core_tests take_filter_check core_standalone/take_filter_check.cpp)
target_link_libraries(take_filter_check PRIVATE mg_core)
mg_apply_flags(take_filter_check)
add_test(NAME backlog.cap_0225.ac01_take_filter_finds_sustained_changes COMMAND mg_core_tests take_filter_check)
set_tests_properties(backlog.cap_0225.ac01_take_filter_finds_sustained_changes PROPERTIES PASS_REGULAR_EXPRESSION "take_filter_check: OK" TIMEOUT 300)

# MG-388: candidate promotion - named alternative in one save (world of every other branch, name and stored content
# unchanged, candidate hash retained, promote decision and record), staged patch writes nothing and its acceptance adds
# one version with the candidate as second parent; stale, locked, contained and nine refusal cases write nothing.
mg_test_program(mg_core_tests workspace_candidate_promotion_core_check core_standalone/workspace_candidate_promotion_check.cpp)
target_link_libraries(workspace_candidate_promotion_core_check PRIVATE mg_core)
mg_apply_flags(workspace_candidate_promotion_core_check)
add_test(NAME core.workspace_candidate_promotion_standalone COMMAND mg_core_tests workspace_candidate_promotion_core_check)
set_tests_properties(core.workspace_candidate_promotion_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_candidate_promotion_check: OK")

# MG-389: history storage budget - report against an independent oracle (referenced, stored, shared bytes; growth per
# version; a restore adds nothing), exact budget thresholds, budget persistence, seven ineligibility reasons and
# rejection marks, explicit cleanup frees exactly the previewed content and nothing else; refusals remove nothing.
mg_test_program(mg_core_tests workspace_storage_budget_core_check core_standalone/workspace_storage_budget_check.cpp)
target_link_libraries(workspace_storage_budget_core_check PRIVATE mg_core)
mg_apply_flags(workspace_storage_budget_core_check)
add_test(NAME core.workspace_storage_budget_standalone COMMAND mg_core_tests workspace_storage_budget_core_check)
set_tests_properties(core.workspace_storage_budget_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_storage_budget_check: OK")
# MG-4609: the guide's words about Storage and cleanup pinned to a real cleanup and a scan of the guide pages. Decided by the
# exit status (and any FAIL line), not by a pass pattern on the OK line.
mg_test_program(mg_core_tests workspace_cleanup_text_core_check core_standalone/workspace_cleanup_text_check.cpp)
target_link_libraries(workspace_cleanup_text_core_check PRIVATE mg_core)
target_compile_definitions(workspace_cleanup_text_core_check PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
mg_apply_flags(workspace_cleanup_text_core_check)
add_test(NAME core.workspace_cleanup_text_matches COMMAND mg_core_tests workspace_cleanup_text_core_check)
set_tests_properties(core.workspace_cleanup_text_matches PROPERTIES FAIL_REGULAR_EXPRESSION "FAIL")
# MG-4263: older workspaces get the rest of an earlier limited merge back (earlierPartial, conflicts, unclear).
mg_test_program(mg_core_tests mg4263_merge_rest_core_check core_standalone/merge_rest_check.cpp)
target_link_libraries(mg4263_merge_rest_core_check PRIVATE mg_core)
mg_apply_flags(mg4263_merge_rest_core_check)
add_test(NAME core.mg4263.merge_rest COMMAND mg_core_tests mg4263_merge_rest_core_check)
set_tests_properties(core.mg4263.merge_rest PROPERTIES PASS_REGULAR_EXPRESSION "merge_rest_check: OK")
# MG-4263 (SC-009): made-up songs, a random order of limited merges, undos, edits and merges both ways (fixed seeds): nothing is lost.
mg_test_program(mg_core_tests mg4263_merge_property_core_check core_standalone/merge_rest_property_check.cpp)
target_link_libraries(mg4263_merge_property_core_check PRIVATE mg_core)
mg_apply_flags(mg4263_merge_property_core_check)
add_test(NAME core.mg4263.merge_property COMMAND mg_core_tests mg4263_merge_property_core_check)
set_tests_properties(core.mg4263.merge_property PROPERTIES PASS_REGULAR_EXPRESSION "merge_rest_property_check: OK" TIMEOUT 60)

# MG-390: portable history - the history description lists every branch, version, name, removed sequence and referenced
# object; deterministic, digest-guarded JSON, objects verified, carried in the backup summary, older manifests parse.
mg_test_program(mg_core_tests workspace_history_manifest_core_check core_standalone/workspace_history_manifest_check.cpp)
target_link_libraries(workspace_history_manifest_core_check PRIVATE mg_core)
mg_apply_flags(workspace_history_manifest_core_check)
add_test(NAME core.workspace_history_manifest_standalone COMMAND mg_core_tests workspace_history_manifest_core_check)
set_tests_properties(core.workspace_history_manifest_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_history_manifest_check: OK")

# MG-391: history integration gate - 200 seeds x 30 random operations of the versions phase with invariants after every
# step (no history loss outside explicit cleanup, clean graph, locked note unchanged, stale and lock-bypass attempts
# refused with the store unchanged, restart reproduces heads, undo states, names and history).
mg_test_program(mg_core_tests workspace_history_integration_core_check core_standalone/workspace_history_integration_check.cpp)
target_link_libraries(workspace_history_integration_core_check PRIVATE mg_core)
mg_apply_flags(workspace_history_integration_core_check)
add_test(NAME core.workspace_history_integration_standalone COMMAND mg_core_tests workspace_history_integration_core_check)
set_tests_properties(core.workspace_history_integration_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_history_integration_check: OK" TIMEOUT 900)
add_test(NAME core.workspace_history_integration_planted_loss COMMAND mg_core_tests workspace_history_integration_core_check --planted-loss)
set_tests_properties(core.workspace_history_integration_planted_loss PROPERTIES PASS_REGULAR_EXPRESSION "planted loss detected")

# MG-1608 (CAP-0223 AC-1): applying a previewed strategy candidate stores exactly the previewed notes as one version;
# cut, changed, stale and other-branch applies are refused with nothing stored; dismiss writes nothing.
mg_test_program(mg_core_tests preview_apply_check core_standalone/preview_apply_check.cpp)
target_link_libraries(preview_apply_check PRIVATE mg_core)
mg_apply_flags(preview_apply_check)
add_test(NAME backlog.cap_0223.ac01_apply_equals_preview COMMAND mg_core_tests preview_apply_check)
set_tests_properties(backlog.cap_0223.ac01_apply_equals_preview PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "preview_apply_check: OK")

# MG-1609 (CAP-0223 AC-2): idea clips kept as versions are arranged into a form with numbered sections, their notes and
# chords moved to each section, the form letters reported and one version stored; refusals store nothing.
mg_test_program(mg_core_tests clip_form_check core_standalone/clip_form_check.cpp)
target_link_libraries(clip_form_check PRIVATE mg_core)
mg_apply_flags(clip_form_check)
add_test(NAME backlog.cap_0223.ac02_clips_arranged_into_form COMMAND mg_core_tests clip_form_check)
set_tests_properties(backlog.cap_0223.ac02_clips_arranged_into_form PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "clip_form_check: OK")

# MG-1610 (CAP-0223 AC-3): a lock is cleared by the person's own lock change, then the material is edited in a second
# version; a combined clear-and-edit, an agent's clear and an ordinary edit that clears are refused with nothing stored.
mg_test_program(mg_core_tests lock_clear_edit_check core_standalone/lock_clear_edit_check.cpp)
target_link_libraries(lock_clear_edit_check PRIVATE mg_core)
mg_apply_flags(lock_clear_edit_check)
add_test(NAME backlog.cap_0223.ac03_lock_clear_then_edit_two_commits COMMAND mg_core_tests lock_clear_edit_check)
set_tests_properties(backlog.cap_0223.ac03_lock_clear_then_edit_two_commits PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "lock_clear_edit_check: OK")

# MG-1611 (CAP-0223 AC-4): parts of several draft takes are comped, edited and auditioned; accept needs an audition of the
# current comp and stores exactly one version with every edit; nothing is written before accept.
mg_test_program(mg_core_tests take_comp_check core_standalone/take_comp_check.cpp)
target_link_libraries(take_comp_check PRIVATE mg_core)
mg_apply_flags(take_comp_check)
add_test(NAME backlog.cap_0223.ac04_comp_takes_then_accept COMMAND mg_core_tests take_comp_check)
set_tests_properties(backlog.cap_0223.ac04_comp_takes_then_accept PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "take_comp_check: OK")

# MG-1612 (CAP-0223 AC-5): an alternative created from a favourite (named version) becomes the active branch while the
# take that is playing keeps playing unchanged; only the branch record and its event are written; refusals change nothing.
mg_test_program(mg_core_tests favourite_branch_check core_standalone/favourite_branch_check.cpp)
target_link_libraries(favourite_branch_check PRIVATE mg_core)
mg_apply_flags(favourite_branch_check)
add_test(NAME backlog.cap_0223.ac05_branch_create_keeps_playing_take COMMAND mg_core_tests favourite_branch_check)
set_tests_properties(backlog.cap_0223.ac05_branch_create_keeps_playing_take PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "favourite_branch_check: OK")

# MG-1613 (CAP-0223 AC-6): a lyric from the brief gets one note per syllable, stressed syllables on strong beats, each
# line in a new bar (several metres); a song composed with it is otherwise the song without it; records round-trip.
mg_test_program(mg_core_tests lyric_prosody_check core_standalone/lyric_prosody_check.cpp)
target_link_libraries(lyric_prosody_check PRIVATE mg_core)
mg_apply_flags(lyric_prosody_check)
add_test(NAME backlog.cap_0223.ac06_lyric_prosody_from_brief COMMAND mg_core_tests lyric_prosody_check)
set_tests_properties(backlog.cap_0223.ac06_lyric_prosody_from_brief PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "lyric_prosody_check: OK")

# MG-2547 (backlog.r8_274.ac01): a candidate promoted by merge keeps the candidate's provider label (model credit) on the
# promoted version and its phrase-lineage step; an offline candidate gives none; an ordinary merge with a label is refused;
# the planted passed route (promote with no label) is caught. In memory, no provider call.
mg_test_program(mg_core_tests promotion_credit_check core_standalone/promotion_credit_check.cpp)
target_link_libraries(promotion_credit_check PRIVATE mg_core)
mg_apply_flags(promotion_credit_check)
add_test(NAME backlog.r8_274.ac01 COMMAND mg_core_tests promotion_credit_check)
set_tests_properties(backlog.r8_274.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "promotion_credit_check: OK" TIMEOUT 300)
# end MG-2547

# MG-1643 AC-3 (backlog.cap_0231.ac03_section_move_one_change): a version made by an MG-437 section move is one move in
# its history entry (label, old and new bar, notes), not a list of note changes; a move plus a pitch change names both;
# a plain note shift and the identity diff stay as before; two moves are both named. In memory, Qt-free.
mg_test_program(mg_core_tests section_move_history_check core_standalone/section_move_history_check.cpp)
target_link_libraries(section_move_history_check PRIVATE mg_core)
mg_apply_flags(section_move_history_check)
add_test(NAME backlog.cap_0231.ac03_section_move_one_change COMMAND mg_core_tests section_move_history_check)
set_tests_properties(backlog.cap_0231.ac03_section_move_one_change PROPERTIES PASS_REGULAR_EXPRESSION "section_move_history_check: OK" TIMEOUT 300)
# end MG-1643 AC-3

# MG-1643 AC-2 (backlog.cap_0231.ac02_last_branch_explicit): reopening names the last viewed branch (view state only)
# and leaves every head and the pending candidate as they were; archived and missing records open main with the reason.
mg_test_program(mg_core_tests last_branch_check core_standalone/last_branch_check.cpp)
target_link_libraries(last_branch_check PRIVATE mg_core)
mg_apply_flags(last_branch_check)
add_test(NAME backlog.cap_0231.ac02_last_branch_explicit COMMAND mg_core_tests last_branch_check)
set_tests_properties(backlog.cap_0231.ac02_last_branch_explicit PROPERTIES PASS_REGULAR_EXPRESSION "last_branch_check: OK" TIMEOUT 300)
# end MG-1643 AC-2

# MG-1642 AC-1 (backlog.cap_0230.ac01_search_names_change_source): a history search result names the branch a change was
# made on and every merge, in order, that carried it into another branch; archived and removed branches are still named.
mg_test_program(mg_core_tests change_source_check core_standalone/change_source_check.cpp)
target_link_libraries(change_source_check PRIVATE mg_core)
mg_apply_flags(change_source_check)
add_test(NAME backlog.cap_0230.ac01_search_names_change_source COMMAND mg_core_tests change_source_check)
set_tests_properties(backlog.cap_0230.ac01_search_names_change_source PROPERTIES PASS_REGULAR_EXPRESSION "change_source_check: OK" TIMEOUT 300)
# end MG-1642 AC-1

# MG-1642 AC-3 (backlog.cap_0230.ac03_merge_reports_both_bases): the merge base report names every candidate base
# (a criss-cross history gives two, ascending) with both sides' changes since each; unrelated sides have none; read only.
mg_test_program(mg_core_tests merge_bases_check core_standalone/merge_bases_check.cpp)
target_link_libraries(merge_bases_check PRIVATE mg_core)
mg_apply_flags(merge_bases_check)
add_test(NAME backlog.cap_0230.ac03_merge_reports_both_bases COMMAND mg_core_tests merge_bases_check)
set_tests_properties(backlog.cap_0230.ac03_merge_reports_both_bases PROPERTIES PASS_REGULAR_EXPRESSION "merge_bases_check: OK" TIMEOUT 300)
# end MG-1642 AC-3
