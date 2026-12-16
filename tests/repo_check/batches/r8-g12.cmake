# MG-1126: the documents of the repository itself against the limit, with the rules and the limit of tools/repo_check/data.
# Only files that git tracks are counted. The limit may not be above the number of rows of the count record;
# cmake/docs_count_record.cmake lowers both after a cleanup.
# Judged by its exit code: the totals are printed on a failure too.
# Registered here and not with mg_add_repo_check, which also lists new files that git does not track.
set(mg_docs_count_args --live --rules "${PROJECT_SOURCE_DIR}/tools/repo_check/data/docs-count-rules.tsv"
    --max-file "${PROJECT_SOURCE_DIR}/tools/repo_check/data/docs-count-max.txt"
    --ratchet-record "${PROJECT_SOURCE_DIR}/specs/1126-mg-1126-permanent-count-check-final-recount/count-record-2.tsv")
set(mg_docs_count_defs "")
foreach(i RANGE 6)
    list(GET mg_docs_count_args ${i} arg)
    list(APPEND mg_docs_count_defs "-DMG_RC_ARG${i}=${arg}")
endforeach()
