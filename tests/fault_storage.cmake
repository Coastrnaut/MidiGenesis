# Studio 2.0 storage fault injection (MG-563..MG-567). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; real-file tests need the Qt SQLite adapter and run serially.

# MG-563: disk full and access failure during autosave. Core: an uncertain commit (published, then reported failed) is
# confirmed by the next retry without a second version; the stale rule is unchanged for different music.
mg_test_program(mg_core_tests fault_autosave_uncertain_core_check core_standalone/fault_autosave_uncertain_check.cpp)
target_link_libraries(fault_autosave_uncertain_core_check PRIVATE mg_core)
mg_apply_flags(fault_autosave_uncertain_core_check)
add_test(NAME core.fault_autosave_uncertain_standalone COMMAND mg_core_tests fault_autosave_uncertain_core_check)
set_tests_properties(core.fault_autosave_uncertain_standalone PROPERTIES PASS_REGULAR_EXPRESSION "fault_autosave_uncertain_check: OK")
# Real SQLite: injection matrix (4 codes x every statement x before/after) with an independent oracle, quota by the
# engine page limit, a lock held by a real child process, real read-only attribute and deny ACEs, checkpoint faults,
# recovery copy and archive export offered for every kind.
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests fault_lock_holder tools/fault_lock_holder.cpp)
    target_link_libraries(fault_lock_holder PRIVATE Qt6::Core Qt6::Sql)
    mg_apply_flags(fault_lock_holder)
    mg_add_qtest(mg_qt_tests test_fault_disk_access workspace_qt/test_fault_disk_access.cpp)
    target_link_libraries(test_fault_disk_access PRIVATE mg_workspace_qt)
    if(WIN32)
        target_link_libraries(test_fault_disk_access PRIVATE advapi32)  # deny ACEs; POSIX uses mode bits (chore C47a)
    endif()
    target_compile_definitions(test_fault_disk_access PRIVATE MG_LOCK_HOLDER="$<TARGET_FILE:mg_qt_tests>" MG_LOCK_HOLDER_PROGRAM="fault_lock_holder")
    # MG-4181: not RUN_SERIAL; own temporary folder, own helper processes (killed by handle, never by name), no time judged.
    set_tests_properties(test_fault_disk_access PROPERTIES TIMEOUT 600)
endif()

# MG-564: corruption recovery on copies of real song files, backups and archives (every page at fixed offsets plus seeded
# positions, every stored blob, every n-th backup and archive byte, truncated and damaged write-ahead journals); verdict
# detected / harmless (byte-identical tables) / silent (never); write refusal, read-only inspection and restore-as-new.
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_fault_corruption workspace_qt/test_fault_corruption.cpp)
    target_link_libraries(test_fault_corruption PRIVATE mg_workspace_qt Qt6::Sql)
    # Chore C31 (2026-12-07): not RUN_SERIAL; every case works in its own QTemporaryDir (no shared file).
    set_tests_properties(test_fault_corruption PROPERTIES TIMEOUT 900)
    # MG-2112 AC-2: an older verified version exports unchanged when the newest version's stored content is damaged.
    add_test(NAME backlog.cap_0497.ac02_export_older_verified_revision_when_ COMMAND mg_qt_tests test_fault_corruption olderVerifiedRevisionExports)
    set_tests_properties(backlog.cap_0497.ac02_export_older_verified_revision_when_ PROPERTIES TIMEOUT 300 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # MG-1641: salvage restore keeps every intact version of a damaged song and lists what was lost.
    mg_add_qtest(mg_qt_tests test_salvage_restore workspace_qt/test_salvage_restore.cpp)
    target_link_libraries(test_salvage_restore PRIVATE mg_workspace_qt Qt6::Sql)
    add_test(NAME backlog.cap_0229.ac06_salvage_lists_damaged_versions COMMAND mg_qt_tests test_salvage_restore)
    set_tests_properties(backlog.cap_0229.ac06_salvage_lists_damaged_versions PROPERTIES TIMEOUT 600 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# MG-565: concurrent edit race on a real song file through the single writer queue: every interleaving of the person's
# edits/undo and the assistant's stage/approve (disjoint and colliding), then seeded randomized real-thread runs; an
# independent history oracle (committed on parent, approval = parent + suggestion, no overwrite of later manual changes).
if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)
    mg_add_qtest(mg_qt_tests test_fault_edit_race workspace_qt/test_fault_edit_race.cpp)
    target_link_libraries(test_fault_edit_race PRIVATE mg_workspace_qt)
    # MG-4181: not RUN_SERIAL; own temporary folder, and the outcome of its thread races is judged, not their time.
    set_tests_properties(test_fault_edit_race PROPERTIES TIMEOUT 600)
endif()

# MG-566: provider consent and privacy race (the tests/qt glob adds the target): the real local OpenAI-compatible adapter
# and guarded transport through the provider factory against a scripted loopback server; withdrawal while one request
# runs and two wait, branch switch and restart send nothing, completed results stay stored, payload equals the preview.
if(TARGET test_fault_consent_race)
    target_link_libraries(test_fault_consent_race PRIVATE mg_workspace_qt)
    set_tests_properties(test_fault_consent_race PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
endif()

# MG-567: archive portability. A song with a full life and a DPAPI-protected transcript is exported; the helper process
# fault_portable_import (its own source calls the workspace adapter only: no cipher, no credential store, no provider code;
# it runs inside the shared mg_qt_tests program, which does contain them) imports it with another
# user profile, working directory and a target path with spaces and non-ASCII characters; canonical states must match.
if(TARGET test_fault_archive_portability AND TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests fault_portable_import tools/fault_portable_import.cpp)
    target_link_libraries(fault_portable_import PRIVATE mg_workspace_qt)
    target_include_directories(fault_portable_import PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
    mg_apply_flags(fault_portable_import)
    target_link_libraries(test_fault_archive_portability PRIVATE mg_workspace_qt)
    target_compile_definitions(test_fault_archive_portability PRIVATE MG_PORTABLE_IMPORT="$<TARGET_FILE:mg_qt_tests>" MG_PORTABLE_IMPORT_PROGRAM="fault_portable_import")
    set_tests_properties(test_fault_archive_portability PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
endif()

# MG-4833: the shared reader for files that guard money, a consent or an approval: never there, readable, unreadable or gone.
mg_test_program(mg_core_tests guard_file_check core_standalone/guard_file_check.cpp)
target_link_libraries(guard_file_check PRIVATE mg_core)
mg_apply_flags(guard_file_check)
add_test(NAME core.guard_file COMMAND mg_core_tests guard_file_check)
set_tests_properties(core.guard_file PROPERTIES PASS_REGULAR_EXPRESSION "guard_file_check: OK" TIMEOUT 120)
