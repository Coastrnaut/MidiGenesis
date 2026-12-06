# Round 6 experiment-pipeline tests (MG-786 pipeline, MG-776 holdout unseal, MG-778 E13, MG-777 E14, MG-779 E15).
# Included by tests/governance/CMakeLists.txt inside its Python3_FOUND block (CMAKE_CURRENT_SOURCE_DIR is tests/).
# Every test is a stdlib Python script run with `python -I`; experiment tests reach the product only through the
# studio CLI binaries passed on the command line (the slot or gate Release build; never of record).
set(_mg_r6x_bins --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")

# MG-786 (R6-076): unattended evidence pipeline orchestrator (scripts/experiments/evidence.py)
foreach(_mg_r6x IN ITEMS plan order not_run reuse)
    add_test(NAME governance.r6_pipeline_${_mg_r6x} COMMAND ${Python3_EXECUTABLE} -I
             "${CMAKE_CURRENT_SOURCE_DIR}/r6/pipeline/orchestrator/test_pipeline_${_mg_r6x}.py" ${_mg_r6x_bins})
    set_tests_properties(governance.r6_pipeline_${_mg_r6x} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_pipeline_${_mg_r6x}: OK" TIMEOUT 900)
endforeach()

# MG-776 (R6-235): holdout unseal and verification (scripts/experiments/corpus.py holdout). The tests build a synthetic
# stand-in set in a scratch folder under the build tree; they never open the real sealed set.
foreach(_mg_r6x IN ITEMS unsealed after_freeze)
    add_test(NAME governance.r6_holdout_${_mg_r6x} COMMAND ${Python3_EXECUTABLE} -I
             "${CMAKE_CURRENT_SOURCE_DIR}/r6/holdout/test_holdout_${_mg_r6x}.py" ${_mg_r6x_bins}
             --scratch "${CMAKE_BINARY_DIR}/r6_holdout_standin")
    set_tests_properties(governance.r6_holdout_${_mg_r6x} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_holdout_${_mg_r6x}: OK" TIMEOUT 300)
endforeach()

# MG-778 (R6-046): E13 telemetry and stored-attempt mining (scripts/experiments/e13/analysis.py) on planted roots
# holding the real E13 entry and a synthetic recorded corpus; dry runs with the slot binaries, never of record.
foreach(_mg_r6x IN ITEMS e13 e13_loader_parity)
    add_test(NAME research.r6_${_mg_r6x} COMMAND ${Python3_EXECUTABLE} -I
             "${CMAKE_CURRENT_SOURCE_DIR}/r6/e13/test_${_mg_r6x}.py" ${_mg_r6x_bins})
    set_tests_properties(research.r6_${_mg_r6x} PROPERTIES LABELS research
                         PASS_REGULAR_EXPRESSION "r6_${_mg_r6x}: OK" TIMEOUT 300)
endforeach()

# MG-777 (R6-033): E14 mocked provider fault grid (scripts/experiments/e14/analysis.py): classification on a simulated
# studio CLI and a dry run of the real E14 entry on a planted root with the slot binaries; mocks only, never of record.
add_test(NAME research.r6_e14 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/e14/test_e14.py"
         ${_mg_r6x_bins})
set_tests_properties(research.r6_e14 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e14: OK" TIMEOUT 300)

# MG-779 (R6-048): E15 canary egress test (scripts/experiments/e15/analysis.py and the runner's endpoint poller): the
# poller self-test on a planted loopback process, the analysis on a simulated studio CLI and a dry run of the real E15
# entry on a planted root with the slot binaries; offline only, never of record.
add_test(NAME research.r6_e15 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/e15/test_e15.py"
         ${_mg_r6x_bins})
set_tests_properties(research.r6_e15 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e15: OK" TIMEOUT 1800)

# MG-791 (R6-079): hashed evidence bundle (evidence.py bundle/verify), MG-789 (R6-077): crash-resumable journal
# (run-all --resume; the kill-point census kills the orchestrator's process tree at 60 seeded points), MG-790 (R6-078):
# pipeline self-check (evidence.py selfcheck; preflight probe polls the studio CLI's endpoints). Planted roots and the
# slot binaries only; offline, never of record.
# Tests: governance.r6_bundle_canonical, governance.r6_bundle_verify, governance.r6_bundle_volatile_split,
# governance.r6_journal_atomic, governance.r6_journal_resume, governance.r6_journal_torn_record,
# governance.r6_selfcheck_preflight, governance.r6_selfcheck_postflight, governance.r6_selfcheck_planted (the loop
# below) and governance.r6_journal_kill_points.
foreach(_mg_r6x IN ITEMS bundle/bundle_canonical bundle/bundle_verify bundle/bundle_volatile_split
                         resume/journal_atomic resume/journal_resume resume/journal_torn_record
                         selfcheck/selfcheck_preflight selfcheck/selfcheck_postflight selfcheck/selfcheck_planted)
    get_filename_component(_mg_r6n "${_mg_r6x}" NAME)
    get_filename_component(_mg_r6d "${_mg_r6x}" DIRECTORY)
    add_test(NAME governance.r6_${_mg_r6n} COMMAND ${Python3_EXECUTABLE} -I
             "${CMAKE_CURRENT_SOURCE_DIR}/r6/pipeline/${_mg_r6d}/test_${_mg_r6n}.py" ${_mg_r6x_bins})
    set_tests_properties(governance.r6_${_mg_r6n} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_${_mg_r6n}: OK" TIMEOUT 900)
endforeach()
add_test(NAME governance.r6_journal_kill_points COMMAND ${Python3_EXECUTABLE} -I
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/pipeline/resume/test_journal_kill_points.py" ${_mg_r6x_bins})
set_tests_properties(governance.r6_journal_kill_points PROPERTIES LABELS governance RUN_SERIAL TRUE
                     PASS_REGULAR_EXPRESSION "r6_journal_kill_points: OK" TIMEOUT 1800)

# MG-782 (R6-052): E11 selection census (scripts/experiments/e11/analysis.py) on a simulated studio CLI and a dry run of
# the real E11 entry on a planted root with the slot binaries; offline only, never of record.
add_test(NAME research.r6_e11 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/e11/test_e11.py"
         ${_mg_r6x_bins})
set_tests_properties(research.r6_e11 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e11: OK" TIMEOUT 300)

# MG-819 (R6-229): E65 preset check (scripts/experiments/e65/analysis.py) on a simulated studio CLI (two presets x two
# briefs and planted fallbacks) and a dry run of the real E65 entry on a planted root; offline only, never of record.
add_test(NAME research.r6_e65 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/e65/test_e65.py"
         ${_mg_r6x_bins})
set_tests_properties(research.r6_e65 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e65: OK" TIMEOUT 300)

# MG-754 (R6-244): generated studio CLI reference of the evidence pack
include("${CMAKE_CURRENT_SOURCE_DIR}/r6/cli_reference/cli_reference.cmake")
