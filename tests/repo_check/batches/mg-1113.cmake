# MG-1113 (the refactor plan F43-B): reader migration and resource moves. The live tree: every row of every wave table under
# specs/1113-mg-1113-reader-migration-resource-moves/waves/ is moved with unchanged bytes and no code reader names its old
# path; the self-test runs the planted cases (old path present, new path missing, changed bytes, CRLF copy, old-path reader).
mg_add_repo_check(NAME governance.r8_moved_paths_unread CHECK moved-paths-unread
    PASS_REGULAR_EXPRESSION "moved-paths-unread: [0-9]+ wave tables, [0-9]+ moved rows, [0-9]+ no-reader rows, 0 defects")
mg_add_repo_check(NAME governance.r8_moved_paths_unread_selftest CHECK moved-paths-unread ARGS --self-test
    PASS_REGULAR_EXPRESSION "moved-paths-unread self-test: OK")
