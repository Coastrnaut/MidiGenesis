# MG-1091 amendment 001 (programme item F27, REAPER and calibration): the calibration reconciliation check. The planted
# self-test always runs; daw.calibration_evidence checks a private evidence folder named by the operator with
# -DMG_DAW_CALIBRATION_EVIDENCE=<folder> (and optional -DMG_DAW_AUDIBILITY_RECEIPTS=<folder>) and is NOT RUN (a CTest
# skip, exit 77) without it: the private evidence is read in place and never committed.
mg_add_repo_check(NAME daw.calibration_selftest CHECK daw-calibration ARGS --self-test
    PASS_REGULAR_EXPRESSION "daw-calibration self-test: OK")
set(MG_DAW_CALIBRATION_EVIDENCE "" CACHE PATH "Private REAPER calibration evidence folder (F27); empty = NOT RUN")
set(MG_DAW_AUDIBILITY_RECEIPTS "" CACHE PATH "Private MG-3608 receipt folder joined by daw.calibration_evidence; optional")
set(_mg_cal_dir "${MG_DAW_CALIBRATION_EVIDENCE}")
if(_mg_cal_dir STREQUAL "")
    set(_mg_cal_dir "${CMAKE_BINARY_DIR}/no-calibration-evidence")
endif()
set(_mg_cal_args "${_mg_cal_dir}")
if(NOT MG_DAW_AUDIBILITY_RECEIPTS STREQUAL "")
    list(APPEND _mg_cal_args --receipts "${MG_DAW_AUDIBILITY_RECEIPTS}")
endif()
mg_add_repo_check(NAME daw.calibration_evidence CHECK daw-calibration ARGS ${_mg_cal_args} SKIP_RETURN_CODE 77)

# MG-1091 (FR-002..FR-008): the generated DAW support table, the plain-word claim rule over the guide and the compiled-in
# qualified-host list. The pack text of a real export is checked by the export tests' checklist line (FR-006).
mg_add_repo_check(NAME daw.support CHECK daw-support
    ARGS --check --summaries "${PROJECT_SOURCE_DIR}/tests/daw/evidence" --guide "${PROJECT_SOURCE_DIR}/docs/guides/professional.md"
         --pack-list "${PROJECT_SOURCE_DIR}/src/export/production_midi.cpp" --export-version 3)
mg_add_repo_check(NAME daw.support_selftest CHECK daw-support ARGS --self-test
    PASS_REGULAR_EXPRESSION "daw-support self-test: OK")
# MG-1091 (FR-001): the REAPER comparator's planted cases, including the mg.daw.summary/1 writer (--summary).
mg_add_repo_check(NAME daw.reaper_reports_selftest CHECK daw-reaper-reports ARGS --self-test
    PASS_REGULAR_EXPRESSION "daw-reaper-reports self-test: OK")
