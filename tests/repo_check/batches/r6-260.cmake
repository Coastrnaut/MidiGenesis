# Batch R6-260 (MG-836): the first three ported checks; parity record tests/repo_check/parity/r6-260.json.
# MG-138: removed specialized neural-model scope must not reappear in active paths (was scripts/scope_check.py).
mg_add_repo_check(NAME governance.active_scope CHECK active-scope)
mg_add_repo_check(NAME governance.active_scope_negative CHECK active-scope ARGS --self-test)
# MG-336: every edit path is listed and ends in the workspace service (was scripts/edit_paths_check.py).
mg_add_repo_check(NAME governance.edit_paths CHECK edit-paths PASS_REGULAR_EXPRESSION "edit_paths_check: OK")
mg_add_repo_check(NAME governance.edit_paths_negative CHECK edit-paths ARGS --self-test)
# MG-403: no copied artwork in the studio (was scripts/artwork_check.py).
mg_add_repo_check(NAME docs.artwork CHECK artwork
    PASS_REGULAR_EXPRESSION "artwork check: [0-9]+ source files scanned, 16 original icons, 0 defects")
