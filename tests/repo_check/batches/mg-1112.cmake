# MG-1112 (the refactor plan F43-A): generated pages out of docs/. The live tree: no generated-marker page under docs/ except
# the residuals named in tools/repo_check/data/generated-out-of-docs.tsv, every moved path gone and unread; the
# self-test runs the planted cases (marker page, prose not a marker, old path present, new path missing, old-path reader).
mg_add_repo_check(NAME governance.r8_generated_out_of_docs CHECK generated-out-of-docs
    PASS_REGULAR_EXPRESSION "generated-out-of-docs: [0-9]+ generated pages under docs/, [0-9]+ residual, [0-9]+ moved rows, 0 defects")
mg_add_repo_check(NAME governance.r8_generated_out_of_docs_selftest CHECK generated-out-of-docs ARGS --self-test
    PASS_REGULAR_EXPRESSION "generated-out-of-docs self-test: OK")
