# Per-area test list: cli (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-969 mutation stand-in: forwards to the real CLI named by MG_MUTANT_REAL and plants one output defect (MG_MUTANT).
# Used only by specs/969-mg-969-convert-cli-checks/evidence/*.mutation-cases.txt; no CTest test runs it.
add_executable(mg_cli_mutant "${PROJECT_SOURCE_DIR}/tests/scripts/standins/cli_mutant.cpp")
set_target_properties(mg_cli_mutant PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_link_libraries(mg_cli_mutant PRIVATE mg_test_harness)
mg_apply_flags(mg_cli_mutant)

# ---- MG-121 CLI integration (headless; same mg_core as the studio) ----
set(MG_CLI_OUT "${CMAKE_BINARY_DIR}/cli-artifacts")
file(MAKE_DIRECTORY "${MG_CLI_OUT}")
add_test(NAME cli.generate COMMAND midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out "${MG_CLI_OUT}/ref.mid" --project "${MG_CLI_OUT}/ref.mgproj")
set_tests_properties(cli.generate PROPERTIES FIXTURES_SETUP cli_song PASS_REGULAR_EXPRESSION "bars=160")
add_test(NAME cli.validate_generated COMMAND midigenesis validate "${MG_CLI_OUT}/ref.mid")
add_test(NAME cli.analyze COMMAND midigenesis analyze "${MG_CLI_OUT}/ref.mgproj")
add_test(NAME cli.render COMMAND midigenesis render "${MG_CLI_OUT}/ref.mgproj" --out "${MG_CLI_OUT}/ref.wav")
# MG-102 / MG-860: exported MusicXML validates against the vendored MusicXML 4.0 XSD with mg_musicxml_xsd
# (libxml2, offline; negative controls included). Without a usable libxml2 the test is skipped with the configure-time
# reason (exit 77), never passed. The MG-142 .NET variant export.musicxml_xsd_dotnet was retired by MG-860 (one libxml2
# engine replaces MSXML and .NET; see .autonomy/evidence/MG-860/parity.md).
get_property(_mg860_skip GLOBAL PROPERTY MG_MUSICXML_XSD_SKIP_REASON)
if(TARGET mg_musicxml_xsd)
  set(_mg860_validator_arg "-DVALIDATOR=$<TARGET_FILE:mg_musicxml_xsd>")
else()
  set(_mg860_validator_arg "-DSKIP_REASON=${_mg860_skip}")
endif()
add_test(NAME export.musicxml_xsd
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DXSD=${MG_FIXTURE_DIR}/musicxml/xsd-4.0"
            "${_mg860_validator_arg}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/musicxml_xsd"
            "-DMG2319_RUNNER=$<TARGET_FILE:mg_core_tests>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/musicxml_xsd_test.cmake")
set_tests_properties(export.musicxml_xsd PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_xsd: OK" SKIP_RETURN_CODE 77 TIMEOUT 300)
# MG-2246: chord symbols in the score; with the schema check when the validator is built.
set(_mg2246_schema "")
if(TARGET mg_musicxml_xsd)
  set(_mg2246_schema "-DVALIDATOR=$<TARGET_FILE:mg_musicxml_xsd>" "-DXSD=${MG_FIXTURE_DIR}/musicxml/xsd-4.0")
endif()
add_test(NAME cli.export_chord_symbols
    COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_chord_symbols" ${_mg2246_schema}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/export_chord_symbols.cmake")
set_tests_properties(cli.export_chord_symbols PROPERTIES PASS_REGULAR_EXPRESSION "export_chord_symbols: OK" TIMEOUT 120)
# MG-860: guard that a missing libxml2 makes the two MusicXML schema tests a skip with a reason, never a pass;
# also scans the validator and drivers for non-portable calls, checks the license records and, when the validator was
# built, runs it on the planted fixtures under tests/fixtures/musicxml/.
add_test(NAME governance.r6_musicxml_xsd_skip_reason
    COMMAND ${CMAKE_COMMAND} "-DCLI_DRIVER=${CMAKE_CURRENT_SOURCE_DIR}/cmake/musicxml_xsd_test.cmake"
            "-DMCP_DRIVER=${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_musicxml_xsd_test.cmake" "-DCTEST=${CMAKE_CTEST_COMMAND}"
            "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>" "-DSRC=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/musicxml_xsd_skip_reason" "-DXSD=${MG_FIXTURE_DIR}/musicxml/xsd-4.0"
            "-DFIXTURES=${MG_FIXTURE_DIR}/musicxml" "${_mg860_validator_arg}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/musicxml_xsd_skip_reason_check.cmake")
set_tests_properties(governance.r6_musicxml_xsd_skip_reason PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_musicxml_xsd_skip_reason: OK" TIMEOUT 300)
# MG-250: `generate --preset <genre profile>` uses the profile's metre (3/4 waltz, 6/8 jig), historical presets stay 4/4.
mg_r7_converted_test(
    NAME cli.generate_profile_metre_*_check
    PROGRAM midi_info RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/midi_info.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/midi_info.py)
foreach(_pm "jazz_waltz|3/4" "celtic_jig|6/8" "synthwave|4/4")
  string(REPLACE "|" ";" _pml "${_pm}")
  list(GET _pml 0 _pp)
  list(GET _pml 1 _pmeter)
  add_test(NAME cli.generate_profile_metre_${_pp}
      COMMAND ${CMAKE_COMMAND} -E chdir "${CMAKE_CURRENT_BINARY_DIR}" ${CMAKE_COMMAND} -E env --
              $<TARGET_FILE:midigenesis> generate --preset ${_pp} --seed 5 --out "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
  add_test(NAME cli.generate_profile_metre_${_pp}_check
      COMMAND mg_core_tests midi_info "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
  # C54: a fixture, not only DEPENDS, so a sharded CI run (ctest -I / --tests-from-file) runs the producer with it.
  set_tests_properties(cli.generate_profile_metre_${_pp} PROPERTIES FIXTURES_SETUP mg_metre_${_pp})
  set_tests_properties(cli.generate_profile_metre_${_pp}_check PROPERTIES DEPENDS cli.generate_profile_metre_${_pp}
      FIXTURES_REQUIRED mg_metre_${_pp} PASS_REGULAR_EXPRESSION "timesig=${_pmeter}")
endforeach()
# MG-1395: --bars and --meter give the exact length and metre; values outside the range are refused before any file is written.
add_test(NAME cli.generate.length_and_metre
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DMIDI_INFO=$<TARGET_FILE:mg_core_tests>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/length_metre" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/generate_length_metre.cmake")
# MG-1645: a length in time and an option for every field of a brief. Written, not run.
add_test(NAME backlog.cap_0232.ac02_generate_meter_and_duration_flags
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/meter_duration"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/generate_meter_duration.cmake")
set_tests_properties(backlog.cap_0232.ac02_generate_meter_and_duration_flags PROPERTIES TIMEOUT 600)
# MG-1646: one rule for a repeated option on every song command line (midigenesis_ws cases when it is built).
if(TARGET midigenesis_ws)
    set(_mg1646_ws "-DWS=$<TARGET_FILE:midigenesis_ws>")
else()
    set(_mg1646_ws "-DWS=")
endif()
add_test(NAME backlog.cap_0232.ac04_repeated_option_rule
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DSTUDIO=$<TARGET_FILE:midigenesis_studio_core>" "${_mg1646_ws}"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/repeated_option" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/repeated_option_rule.cmake")
set_tests_properties(backlog.cap_0232.ac04_repeated_option_rule PROPERTIES TIMEOUT 300)
add_test(NAME cli.export COMMAND midigenesis export "${MG_CLI_OUT}/ref.mgproj" --dir "${MG_CLI_OUT}" --name Composition_cli --replace)
add_test(NAME cli.reproduce COMMAND midigenesis reproduce "${MG_CLI_OUT}/Composition_cli/generation_settings.json")
add_test(NAME cli.catalog COMMAND midigenesis catalog)
add_test(NAME cli.prompt COMMAND midigenesis generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out "${MG_CLI_OUT}/prompt.mid")
# MG-1041: the bundle export refuses an existing folder (bundle.exists) and batch has no replace choice, so each run
# starts from an empty batch folder; cli.export and cli.export_midi_rewritten re-export on purpose and pass --replace.
add_test(NAME cli.batch_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${MG_CLI_OUT}/batch")
set_tests_properties(cli.batch_clean PROPERTIES FIXTURES_SETUP cli_batch_dir)
add_test(NAME cli.batch COMMAND midigenesis batch "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/cli_batch.json" --dir "${MG_CLI_OUT}/batch")
set_tests_properties(cli.batch PROPERTIES FIXTURES_REQUIRED cli_batch_dir)
# MG-2973: batch items with "av": true also write the MG-131 audiovisual package; other bundles unchanged; a refused
# package fails its item (cmake -P on midigenesis batch; judged by exit code).
add_test(NAME cli.mg2973_batch_av COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2973_batch_av"
         -P "${PROJECT_SOURCE_DIR}/tests/cli/mg2973_batch_av.cmake")
set_tests_properties(cli.mg2973_batch_av PROPERTIES TIMEOUT 600)
# cli.bad_preset and cli.missing_file: exact exit codes, tests/r6/end_user_paths/end_user_paths.cmake (MG-835).
set_tests_properties(cli.validate_generated cli.analyze cli.render cli.export PROPERTIES FIXTURES_REQUIRED cli_song)
set_tests_properties(cli.export PROPERTIES FIXTURES_SETUP cli_bundle)
# Research mismatch item 10 (C08): `export` prints every same-key overlap the SMF v2 writer rewrites (never silent).
add_test(NAME cli.export_midi_rewritten_song COMMAND midigenesis generate --preset progressive_trance --seed 104 --out "${MG_CLI_OUT}/rewritten.mid" --project "${MG_CLI_OUT}/rewritten.mgproj")
add_test(NAME cli.export_midi_rewritten COMMAND midigenesis export "${MG_CLI_OUT}/rewritten.mgproj" --dir "${MG_CLI_OUT}" --name Rewritten_cli --no-audio --replace)
set_tests_properties(cli.export_midi_rewritten_song PROPERTIES FIXTURES_SETUP cli_rewritten)
set_tests_properties(cli.export_midi_rewritten PROPERTIES FIXTURES_REQUIRED cli_rewritten
    PASS_REGULAR_EXPRESSION "midi_rewritten: track [0-9]+ '[^']*' key [0-9]+: note [0-9]+ at tick [0-9]+ ends at tick [0-9]+ instead of [0-9]+ before note")
set_tests_properties(cli.reproduce PROPERTIES FIXTURES_REQUIRED cli_bundle PASS_REGULAR_EXPRESSION "identical")
# MG-2322 backlog.r8_049.ac02: every answer of `reproduce` with its exit code on copies of the cli_bundle fixture, and
# the two levels of reproduction named in docs/cli/README.md.
add_test(NAME backlog.r8_049.ac02 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DBUNDLE=${MG_CLI_OUT}/Composition_cli"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_049_reproduce" "-DDOCS=${PROJECT_SOURCE_DIR}/docs/cli/README.md"
         -P "${PROJECT_SOURCE_DIR}/tests/cli/reproduce_answers.cmake")
set_tests_properties(backlog.r8_049.ac02 PROPERTIES FIXTURES_REQUIRED cli_bundle PASS_REGULAR_EXPRESSION "reproduce_answers: OK" TIMEOUT 300)
set_tests_properties(cli.analyze PROPERTIES PASS_REGULAR_EXPRESSION "\"harmony.scale_alignment\"")
# MG-2288: analyze --markov-compare on a planted plan compiled to a project (targeted; the values are in backlog.r8_015.ac01).
add_test(NAME cli.analyze_markov_compare COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DPLAN=${PROJECT_SOURCE_DIR}/tests/cli/fixtures/mg2288-motifs.mgl" "-DWORK=${MG_CLI_OUT}/markov_compare_mg2288"
         -P "${PROJECT_SOURCE_DIR}/tests/cli/analyze_markov_compare_mg2288.cmake")
set_tests_properties(cli.analyze_markov_compare PROPERTIES PASS_REGULAR_EXPRESSION "cli.analyze_markov_compare: OK" TIMEOUT 300)
# MG-4739: a song without chords has no chord-tone share: null with the reason; a song with chords keeps its output.
add_test(NAME cli.analyze_no_chords COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DFIXTURES=${PROJECT_SOURCE_DIR}/tests/cli/fixtures" "-DWORK=${MG_CLI_OUT}/analyze_no_chords_mg4739"
         -P "${PROJECT_SOURCE_DIR}/tests/cli/analyze_no_chords_mg4739.cmake")
set_tests_properties(cli.analyze_no_chords PROPERTIES PASS_REGULAR_EXPRESSION "cli.analyze_no_chords: OK" TIMEOUT 300)
# MG-3043 coverage, MG-3045 density, MG-3042 dynamics, MG-3000 context, MG-3027 phrases, MG-3003 motifReference, MG-3041
# byRole: each report through the real `midigenesis analyze` on a planted plan; none with --all; nothing written.
foreach(_g15_pair coverage:coverage density:density dynamics:dynamics context:context phrases:phrases motif_reference:motifReference by_role:byRole)
    string(REPLACE ":" ";" _g15_pair "${_g15_pair}")
    list(GET _g15_pair 0 _g15_name)
    list(GET _g15_pair 1 _g15_report)
    add_test(NAME cli.analyze_${_g15_name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
             "-DPLAN=${PROJECT_SOURCE_DIR}/tests/cli/fixtures/g15-analysis-reports.mgl" "-DWORK=${MG_CLI_OUT}/analyze_g15_${_g15_name}"
             "-DREPORT=${_g15_report}" -P "${PROJECT_SOURCE_DIR}/tests/cli/analyze_reports_g15.cmake")
    set_tests_properties(cli.analyze_${_g15_name} PROPERTIES PASS_REGULAR_EXPRESSION "cli.analyze_${_g15_report}: OK" TIMEOUT 300)
endforeach()
# A folder where `midigenesis experiment` expects its plan file is an ordinary refusal on every system.
add_test(NAME cli.experiment_folder_as_plan COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DDIR=${MG_CLI_OUT}/experiment_folder_as_plan" -P "${PROJECT_SOURCE_DIR}/tests/cli/experiment_folder_as_plan.cmake")
set_tests_properties(cli.experiment_folder_as_plan PROPERTIES PASS_REGULAR_EXPRESSION "experiment_folder_as_plan: OK" TIMEOUT 300)
# MG-617: analyze reports which tracks formed the melody line.
if(MG_EXPERIMENT_PYTHON AND WIN32)
    add_test(NAME core.experiment_contract
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/test_experiment.py"
                "${PROJECT_SOURCE_DIR}/scripts/experiments/review")
    # MG-3618 (F11): the 17 review modules through their entry points from a clean copy, against the recorded baseline.
    add_test(NAME core.experiment_entry_points
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/entry_points_test.py"
                "${PROJECT_SOURCE_DIR}/scripts/experiments/review")
    set_tests_properties(core.experiment_entry_points PROPERTIES TIMEOUT 300)  # exit status decides
    # MG-3698: the review stdio adapter's listing and refusals stay byte-identical to the recorded replies of the adapter
    # before its schemas and checks moved to `midigenesis review-stdio`.
    add_test(NAME core.review_stdio_parity
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/review_stdio_parity_test.py"
                "${PROJECT_SOURCE_DIR}/scripts/experiments/review" "$<TARGET_FILE_DIR:midigenesis>")
    set_tests_properties(core.review_stdio_parity PROPERTIES TIMEOUT 600)  # exit status decides
    # The review queue unit tests (18 unittest cases; cited by the takeover PDF as package 58a4fd84b's regression tests).
    add_test(NAME core.review_queue_unit
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/test_queue.py")
    set_tests_properties(core.review_queue_unit PROPERTIES TIMEOUT 300
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>")  # exit status decides
    # MG-3647: intended-versus-actual coverage records and receipts (lead changed or untouched, empty scope, no-op,
    # refused, arm merge), one Morph and one experiment run on the funk-002 dev fixture.
    add_test(NAME core.experiment_coverage
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/coverage_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # The experiment review tests below (coverage, receipts, arm, runner fixes, scaffold) keep the experiment_review_scratch
    # lock. MG-4181: receipts is not RUN_SERIAL any more. It failed twice beside a busy gate (gate 1220j, the warm run's MIDI
    # hashes differed from the cold run's) because a 60 s search budget cut the cold run short; since 72a288fd49 both runs
    # get 400 s and the test asserts that neither was cut.
    set_tests_properties(core.experiment_coverage PROPERTIES RESOURCE_LOCK experiment_review_scratch TIMEOUT 300
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>")  # exit status decides
    # MG-3650: write-once run receipts (cold, warm, mixed; own-scope CPU) and the paired cold-run speed comparison;
    # planted warm rerun and CPU scope error refused; experiment and Morph runs on the funk-002 dev fixture.
    add_test(NAME core.experiment_receipts
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/receipts_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    set_tests_properties(core.experiment_receipts PROPERTIES RESOURCE_LOCK experiment_review_scratch TIMEOUT 1200
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>")  # exit status decides
    # MG-3651: the arm driver (a two-item arm on the funk-002 dev fixture: cap stop, resume, rerun, planted interrupted
    # item, arm.mixed on a changed declaration and on a merge, QUIET starts nothing).
    add_test(NAME core.experiment_arm
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/arm_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    set_tests_properties(core.experiment_arm PROPERTIES RESOURCE_LOCK experiment_review_scratch TIMEOUT 900
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>")  # exit status decides
    # Runner fixes (research's runner check of prototype 3): bounded wait under CPU, memory or disk pressure with a
    # split stop reason, the acceptance rules at the top of result.json, the run's own CPU time, kept ineligible rows.
    add_test(NAME core.experiment_runner_fixes
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/runner_fixes_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    set_tests_properties(core.experiment_runner_fixes PROPERTIES RESOURCE_LOCK experiment_review_scratch TIMEOUT 600
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>")  # exit status decides
    # MG-3687: a review plan's occurrence lock refuses a locked edit before scoring and leaves an untouched lock's scores
    # unchanged (funk-002).
    add_test(NAME cli.occurrence_lock_review
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/occurrence_lock_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    set_tests_properties(cli.occurrence_lock_review PROPERTIES PASS_REGULAR_EXPRESSION "occurrence_lock_test: OK" TIMEOUT 900
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>")
    # MG-3648: experiment.py scaffold derives an indexed edit-list plan from a step and its parent; round trip on
    # funk-002 (the plan reproduces the step's sha256), $fields, kit/mix refusal and step refusals.
    add_test(NAME core.experiment_scaffold
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/scaffold_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    set_tests_properties(core.experiment_scaffold PROPERTIES RESOURCE_LOCK experiment_review_scratch TIMEOUT 600
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>")  # exit status decides
    # F15 (MG-3622): the independent score calculation agrees with suggest; strict tests at the 0.90 and 1e-9 edges.
    add_test(NAME cli.score_audit
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/score_audit_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # F16 (MG-3623): per-metric explanations (lost terms, ties, velocity units, one-tick nudges, melody source).
    add_test(NAME cli.term_explanation
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/term_explanation_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # MG-3626: experiment target card (schema refusals, report-only labels under decisions 128 and 136, pinned card).
    add_test(NAME core.experiment_card
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/card_test.py")
    # MG-3627: a velocity below the parent lane minimum needs a passing MG-3608 receipt (decisions 108 and 110).
    add_test(NAME core.experiment_audibility_guard
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/audibility_guard_test.py")
    # Decision 140: newly silent notes against a kit key map (mg.kit.keymap/1), blocking unless a receipt clears them.
    add_test(NAME core.experiment_silent_keys
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/silent_keys_test.py")
    # RG7 register guard and the report-only playable ranges (owner ruling "Guard, accept <90").
    add_test(NAME core.experiment_register
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/register_test.py")
    # MG-3628 (F19): independent acceptance in a separate process (verdicts, 10A records, hashes, silent keys).
    add_test(NAME cli.chart_accept
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/accept_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # It took 270-510 s in the gates of 2026-12-20 against the preset's 600 s default and timed out twice in gate 1220j
    # on a busy machine: its own limit is 1200 s.
    set_tests_properties(cli.chart_accept PROPERTIES TIMEOUT 1200)
    # MG-3702 (owner decision 242): the official CHART reading holds expression.velocity_range at O; planted widened,
    # equal, narrowed and absent cases, and one verdict end to end on the funk fixture (exit status decides).
    add_test(NAME cli.chart_velocity_official
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/velocity_official_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # MG-3618, MG-3676, MG-3678, MG-3715: chart_review.py --patch-check and accept.py --studio and --target-rules by their own
    # command lines, one test per answer (tests/cli/review_scripts.cmake; exit status decides).
    foreach(_part blocked_key quiet_key sound_parity target_rules)
        add_test(NAME cli.review_scripts.${_part}
            COMMAND ${CMAKE_COMMAND} -DPART=${_part} "-DPYTHON=${MG_EXPERIMENT_PYTHON}"
                    "-DREVIEW=${PROJECT_SOURCE_DIR}/scripts/experiments/review" "-DBIN=$<TARGET_FILE_DIR:midigenesis>"
                    "-DSTUDIO=$<TARGET_FILE:midigenesis_studio_core>" "-DCHART=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
                    "-DRULES=${PROJECT_SOURCE_DIR}/resources/target/chart-synthetic-rnb.json"
                    "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/review_scripts/${_part}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/review_scripts.cmake")
        set_tests_properties(cli.review_scripts.${_part} PROPERTIES TIMEOUT 300 ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:mg_evidence>")
    endforeach()
    # MG-3641: N candidates against one O with the decision-154 guards and one scorer start; byte identity with the
    # single commands, guard-first refusal and the 50-candidate timing (printed).
    add_test(NAME cli.chart_score_batch
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/score_batch_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    set_tests_properties(cli.chart_score_batch PROPERTIES TIMEOUT 900)  # exit status decides
    # MG-3641 witness margins at their exact limits (inclusive, exclusive and count boundaries); synthetic inputs.
    add_test(NAME core.experiment_witness
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/witness_test.py")
    set_tests_properties(core.experiment_witness PROPERTIES TIMEOUT 120)  # exit status decides
    # MG-3641 (lead scope, owner decision 175): morph.py --batch-score and --emit-edits; 900 s local cap, 90 s over MCP.
    add_test(NAME cli.morph_score_batch
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/morph_score_batch_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # Runs beside other tests: no shared file (its own TemporaryDirectory; the fixture is only read), and the runs that
    # must finish get --seconds 900.
    set_tests_properties(cli.morph_score_batch PROPERTIES TIMEOUT 1500)  # exit status decides
    # The --deep part of the same script. RUN_SERIAL: it asserts that up to 200 settings are scored within the default
    # 300 s, and under a parallel load that budget can run out.
    add_test(NAME cli.morph_score_deep
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/morph_score_batch_test.py"
                "$<TARGET_FILE_DIR:midigenesis>" deep)
    set_tests_properties(cli.morph_score_deep PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE)  # exit status decides
    # MG-3644: lane replace entries, generator add/remove, auto-split and final-state overlap, end to end on funk-002.
    add_test(NAME cli.experiment_atomic_bundles
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/atomic_bundles_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # RUN_SERIAL: the runner gives each choice's chart review a wall-clock cap and waits on CPU pressure, so under a
    # parallel ctest load a choice can come back unscored and the row loses its expected acceptance (seen 2026-12-17).
    # It also holds the experiment_review_scratch lock, as the rest of the experiment review family does.
    set_tests_properties(cli.experiment_atomic_bundles PROPERTIES RUN_SERIAL TRUE RESOURCE_LOCK experiment_review_scratch TIMEOUT 900 ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:mg_evidence>")
    # MG-3678: the product's must-sound guards (studio sound check) against the review scripts' oracle, field by field.
    add_test(NAME cli.sound_parity
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/sound_parity_test.py"
                "$<TARGET_FILE_DIR:midigenesis_studio_core>")
    set_tests_properties(cli.sound_parity PROPERTIES TIMEOUT 600 ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:mg_evidence>")
    # MG-3685: the pinned industrial kit key map, product (--keymap-profile) against the oracle on planted cases.
    add_test(NAME cli.industrial_keymap
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/industrial_keymap_test.py"
                "$<TARGET_FILE_DIR:midigenesis_studio_core>")
    set_tests_properties(cli.industrial_keymap PROPERTIES TIMEOUT 600 ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:mg_evidence>")
    # Stable note event ids and pairing on exported bytes (midigenesis events; F15/F16 follow-up).
    add_test(NAME cli.events
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/events_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # MG-3636: industrial weight profile, its fixed sound lanes (analysis only) and the independent audit.
    add_test(NAME cli.industrial_profile
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/industrial_profile_test.py"
                "$<TARGET_FILE_DIR:midigenesis>")
    # MG-3696: experiment.py's row helpers run in mg_evidence review-serve; 101 planted cases against the answers
    # recorded from the base revision's Python (rows_equiv.expected.json).
    add_test(NAME core.experiment_rows_equiv
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/rows_equiv_test.py")
    set_tests_properties(core.experiment_rows_equiv PROPERTIES TIMEOUT 300)  # exit status decides
    # MG-3699: the review modules' pure helpers (chart_review, catalog_review, morph, deliver_review) and
    # experiment.py's edit_fields run in review-serve; planted cases against review_modules_equiv.expected.json.
    add_test(NAME core.review_modules_equiv
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/review_modules_equiv_test.py")
    set_tests_properties(core.review_modules_equiv PROPERTIES TIMEOUT 300)  # exit status decides
    # MG-3697: the runner loop's decisions run in review-serve (runner.* ops); scripted runs replay the old loop's bytes.
    add_test(NAME core.experiment_runner_equiv
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/runner_equiv_test.py")
    set_tests_properties(core.experiment_runner_equiv PROPERTIES TIMEOUT 600)  # exit status decides
    # MG-3618 (F11): the review package hashes and writes sorted JSON through mg_evidence review-serve.
    set_tests_properties(core.experiment_rows_equiv core.review_modules_equiv core.experiment_runner_equiv core.experiment_contract core.experiment_entry_points cli.score_audit cli.term_explanation
        core.experiment_card core.experiment_audibility_guard core.experiment_silent_keys core.experiment_register
        cli.chart_accept cli.chart_velocity_official cli.chart_score_batch core.experiment_witness cli.morph_score_batch cli.morph_score_deep cli.events cli.industrial_profile PROPERTIES
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:mg_evidence>")
endif()
# MG-3649: chart-morph results carry the mg.edit.trace/1 directive-to-occurrence trace.
add_test(NAME cli.chart_edit_trace
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_edit_trace.cmake")
set_tests_properties(cli.chart_edit_trace PROPERTIES PASS_REGULAR_EXPRESSION "chart_edit_trace: OK" TIMEOUT 300)
# MG-3677: the occurrence sidecar, lineage and join through the CLI.
add_test(NAME cli.midi_export_occurrences
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/midi_export_occurrences"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/midi_export_occurrences.cmake")
set_tests_properties(cli.midi_export_occurrences PROPERTIES PASS_REGULAR_EXPRESSION "midi_export_occurrences: OK" TIMEOUT 300)
# MG-3687: the occurrence lock and its check through the CLI.
add_test(NAME cli.occurrence_lock
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/occurrence_lock"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/occurrence_lock.cmake")
set_tests_properties(cli.occurrence_lock PROPERTIES PASS_REGULAR_EXPRESSION "occurrence_lock: OK" TIMEOUT 300)
# MG-3748: lane codes and --hook selectors (pattern, NAME[K], bar range) and `occurrences list`.
add_test(NAME cli.occurrence_selectors
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/occurrence_selectors"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/occurrence_selectors.cmake")
set_tests_properties(cli.occurrence_selectors PROPERTIES PASS_REGULAR_EXPRESSION "occurrence_selectors: OK" TIMEOUT 300)
# MG-3749: exit 2 for bad arguments and 5 for refusals by a rule on the chart commands and analyze.
add_test(NAME cli.exit_codes
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/exit_codes" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/exit_codes.cmake")
set_tests_properties(cli.exit_codes PROPERTIES PASS_REGULAR_EXPRESSION "exit_codes: OK" TIMEOUT 300)
# MG-4034: every option of mgl compile is named and explained in the usage and in docs/mgl/README.md.
add_test(NAME cli.mgl_compile_options
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DROOT=${PROJECT_SOURCE_DIR}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_compile_options.cmake")
set_tests_properties(cli.mgl_compile_options PROPERTIES PASS_REGULAR_EXPRESSION "mgl_compile_options: OK" TIMEOUT 60)
# MG-4570: a compile that ends without writing says so, and that a file under the --out name is the older one.
add_test(NAME cli.mgl_compile_no_file
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mgl_compile_no_file"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_compile_no_file.cmake")
set_tests_properties(cli.mgl_compile_no_file PROPERTIES PASS_REGULAR_EXPRESSION "mgl_compile_no_file: OK" TIMEOUT 120)
# MG-2327 (AC-4): the troubleshooting table's exit 4 and exit 6 examples asserted as exit codes.
add_test(NAME backlog.r8_054.ac04_documented_exit_examples
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DGUIDE=${PROJECT_SOURCE_DIR}/docs/guides/troubleshooting.md"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/documented_exit_examples" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/documented_exit_examples.cmake")
set_tests_properties(backlog.r8_054.ac04_documented_exit_examples PROPERTIES PASS_REGULAR_EXPRESSION "documented_exit_examples: OK" TIMEOUT 300)
# MG-3750: per-command --help, quiet stderr and stdout lines of at most 4096 bytes on the chart commands.
add_test(NAME cli.help_output
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/help_output" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/help_output.cmake")
set_tests_properties(cli.help_output PROPERTIES PASS_REGULAR_EXPRESSION "help_output: OK" TIMEOUT 300)
# MG-4144: --help or -h anywhere in a line prints the help and does nothing else, in every program.
add_test(NAME cli.help_does_nothing COMMAND ${CMAKE_COMMAND} -DPART=mg "-DEXE=$<TARGET_FILE:midigenesis>"
    "-DSOURCE=${PROJECT_SOURCE_DIR}/src/cli/main.cpp" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/help_does_nothing"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/help_does_nothing.cmake")
set_tests_properties(cli.help_does_nothing PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "help_does_nothing mg: OK")
set(_mg4144 "")
foreach(_program midigenesis_mcp midigenesis_ws_mcp midigenesis_visualhost midigenesis_studio midigenesis_studio_core mg_ledger mg_evidence mg_repo_check)
    if(TARGET ${_program})
        string(APPEND _mg4144 "${_program}=$<TARGET_FILE:${_program}>,")
    endif()
endforeach()
add_test(NAME cli.help_does_nothing_programs COMMAND ${CMAKE_COMMAND} -DPART=programs "-DPROGRAMS=${_mg4144}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/help_does_nothing_programs" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/help_does_nothing.cmake")
set_tests_properties(cli.help_does_nothing_programs PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "help_does_nothing programs: OK")
if(TARGET midigenesis_ws)
    foreach(_part ws studio)
        add_test(NAME cli.help_does_nothing_${_part} COMMAND ${CMAKE_COMMAND} -DPART=${_part} "-DEXE=$<TARGET_FILE:midigenesis_ws>"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/help_does_nothing_${_part}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/help_does_nothing.cmake")
        set_tests_properties(cli.help_does_nothing_${_part} PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "help_does_nothing ${_part}: OK")
    endforeach()
    set_tests_properties(cli.help_does_nothing_programs cli.help_does_nothing_ws cli.help_does_nothing_studio PROPERTIES
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-4144: JSON on standard output has no line above 4096 bytes, and the value of the file written with --out.
add_test(NAME cli.short_json_lines COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
    "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart" "-DIDENTITY=${MG_FIXTURE_DIR}/chart/identity"
    "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/short_json_lines"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/short_json_lines.cmake")
set_tests_properties(cli.short_json_lines PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "short_json_lines: OK")
# MG-3751: chart-replace refusals name the field or note and its request line; the --help example runs.
add_test(NAME cli.replace_errors
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/replace_errors" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/replace_errors.cmake")
set_tests_properties(cli.replace_errors PROPERTIES PASS_REGULAR_EXPRESSION "replace_errors: OK" TIMEOUT 300)
# MG-3752: a no-op edit keeps the parent's bytes; an edit into another lane's register prints a note.
add_test(NAME cli.write_noop_overlap
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/write_noop_overlap" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/write_noop_overlap.cmake")
set_tests_properties(cli.write_noop_overlap PROPERTIES PASS_REGULAR_EXPRESSION "write_noop_overlap: OK" TIMEOUT 300)
# MG-4141: a no-op edit in the writer: receipt hashes of the written bytes, a near-limit chart, a parent with overlapping
# notes, a drum lane.
add_test(NAME cli.chart_noop_receipt
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_noop_receipt" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_noop_receipt.cmake")
set_tests_properties(cli.chart_noop_receipt PROPERTIES PASS_REGULAR_EXPRESSION "chart_noop_receipt: OK" TIMEOUT 300)
# MG-3765: --section NAME, KIND[N] and KIND[last] in chart-extract, chart-morph and --fit-parent.
add_test(NAME cli.section_selectors
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/section_selectors" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/section_selectors.cmake")
set_tests_properties(cli.section_selectors PROPERTIES PASS_REGULAR_EXPRESSION "section_selectors: OK" TIMEOUT 600)
add_test(NAME cli.chart_write
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_write"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_write.cmake")
# MG-3683 amendment 001: the opt-in legacy reader of chart-extract, chart-write, chart-replace and midi-export.
add_test(NAME cli.chart_legacy_reader
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/industrial-035.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_legacy_reader"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_legacy_reader.cmake")
set_tests_properties(cli.chart_legacy_reader PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_legacy_reader: OK" TIMEOUT 300)
# MG-3644: chart-replace writes whole lanes or sections in one step with one final-state check (specs/3644-*).
add_test(NAME cli.chart_replace
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_replace"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_replace.cmake")
set_tests_properties(cli.chart_replace PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_replace: OK" TIMEOUT 300)
# MG-3657: the song factory post-step on MG-3659 records (specs/3657-*).
# MG-3666: the factory parity proof on dev fixtures (re-judge planted rows; 200 planted cells on the scripted mock route).
add_test(NAME cli.factory_parity
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFIXTURES=${MG_FIXTURE_DIR}/chart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_parity"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_parity.cmake")
set_tests_properties(cli.factory_parity PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_parity: OK" TIMEOUT 600)
add_test(NAME cli.factory_post
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_post"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_post.cmake")
set_tests_properties(cli.factory_post PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_post: OK" TIMEOUT 300)
# MG-3680: factory re-proof of dev songs and synthetic title steps (specs/3680-*).
add_test(NAME cli.factory_reprove
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_reprove"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_reprove.cmake")
set_tests_properties(cli.factory_reprove PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_reprove: OK" TIMEOUT 300)
# MG-3658: song factory delivery (specs/3658-*).
add_test(NAME cli.factory_deliver
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_deliver"
            "-DHOLDER=$<TARGET_FILE:mg_core_tests>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_deliver.cmake")
set_tests_properties(cli.factory_deliver PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_deliver: OK" TIMEOUT 300)
# MG-3031: the attempt history as a command (specs/3031-*).
add_test(NAME cli.factory_takes
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_takes"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_takes.cmake")
set_tests_properties(cli.factory_takes PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_takes: OK" TIMEOUT 120)
# MG-3652: binding record check (specs/3652-*).
add_test(NAME cli.factory_binding
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_binding"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_binding.cmake")
set_tests_properties(cli.factory_binding PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_binding: OK" TIMEOUT 300)
# MG-3681: regression cases of the week's failures as product guards (specs/3681-mg-3681-product-regression-suite).
foreach(regress_case join_first_pass credit_only short_evidence)
    add_test(NAME regress.${regress_case}
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DCASE=${regress_case}"
                "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
                "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/regress_${regress_case}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/regressions.cmake")
    set_tests_properties(regress.${regress_case} PROPERTIES PASS_REGULAR_EXPRESSION "regress.${regress_case}: OK" TIMEOUT 300)
endforeach()
add_test(NAME regress.labels
    COMMAND ${CMAKE_COMMAND} "-DCASE=labels" "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD=${CMAKE_BINARY_DIR}" "-DCFG=$<CONFIG>"
            "-DHAS_QT=${MIDIGENESIS_BUILD_QT}" "-DLIST=${CMAKE_CURRENT_SOURCE_DIR}/cli/regress_cases.txt" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/regress_labels"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/regressions.cmake")
set_tests_properties(regress.labels PROPERTIES PASS_REGULAR_EXPRESSION "regress.labels: OK" TIMEOUT 300)
add_test(NAME regress.labels_planted
    COMMAND ${CMAKE_COMMAND} "-DCASE=labels_planted" "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD=${CMAKE_BINARY_DIR}" "-DCFG=$<CONFIG>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/regress_labels_planted" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/regressions.cmake")
set_tests_properties(regress.labels_planted PROPERTIES PASS_REGULAR_EXPRESSION "regress.labels_planted: OK" TIMEOUT 300)
# MG-3673: chart-write --empty writes an explicit empty TAKE (specs/3673-*).
add_test(NAME cli.chart_empty_take
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_empty_take"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_empty_take.cmake")
set_tests_properties(cli.chart_empty_take PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_empty_take: OK" TIMEOUT 300)
# MG-3714: whole-song MIDI -> MG Chart importer CLI (specs/3714-*).
add_test(NAME cli.chart_import
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_import"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_import.cmake")
set_tests_properties(cli.chart_import PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_import: OK" TIMEOUT 300)
# MG-3742: export summary of unplayed authored controls, --strict-warnings and chart lint (specs/3742-*).
add_test(NAME cli.chart_control_warnings
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_control_warnings"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_control_warnings.cmake")
set_tests_properties(cli.chart_control_warnings PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_control_warnings: OK" TIMEOUT 300)
# MG-4187: the remarks on the user's way (midi-export bytes and lines, chart lint, studio chart check) and the planted twins.
set(_mg4187_ws "")
if(TARGET midigenesis_ws)
    set(_mg4187_ws "-DWS=$<TARGET_FILE:midigenesis_ws>")
endif()
foreach(_mg4187 0 1)
    set(_mg4187_name cli.chart_marks)
    set(_mg4187_pass "cli\\.chart_marks: .*OK")
    if(_mg4187)
        set(_mg4187_name cli.chart_marks_planted)
        set(_mg4187_pass "cli\\.chart_marks planted: .*OK")
    endif()
    add_test(NAME ${_mg4187_name}
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" ${_mg4187_ws} "-DPLANT=${_mg4187}"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/${_mg4187_name}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_marks.cmake")
    set_tests_properties(${_mg4187_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg4187_pass}"
                         ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 300)
endforeach()
# MG-4187 FR-014: studio chart check-corpus names the rules each row used; a version-1 corpus answers byte for byte as before.
if(TARGET midigenesis_ws)
    foreach(_mg4187 0 1)
        set(_mg4187_name cli.chart_check_corpus_rules)
        set(_mg4187_pass "cli[.]chart_check_corpus_rules: .*OK")
        if(_mg4187)
            set(_mg4187_name cli.chart_check_corpus_rules_planted)
            set(_mg4187_pass "cli[.]chart_check_corpus_rules planted: .*OK")
        endif()
        add_test(NAME ${_mg4187_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DPLANT=${_mg4187}" "-DFIXTURES=${MG_FIXTURE_DIR}"
                    "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/${_mg4187_name}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_check_corpus_rules.cmake")
        set_tests_properties(${_mg4187_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg4187_pass}"
                             ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 300)
    endforeach()
endif()
# MG-4221: a softer hit that replaces a louder one: export bytes and exit codes as before, the check's note, and HITS louder.
add_test(NAME cli.chart_louder_hit
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" ${_mg4187_ws}
            "-DFIXTURES=${MG_FIXTURE_DIR}" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_louder_hit"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_louder_hit.cmake")
set_tests_properties(cli.chart_louder_hit PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_louder_hit: OK"
                     ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 300)
# MG-4576: notes out of range and silent keys of a kit are named by `chart lint` and `midi-export`; exit codes, counts, MIDI bytes
# and stored records stay.
add_test(NAME cli.mg4576.range_before_render
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURES=${MG_FIXTURE_DIR}" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/mg4576_range_before_render"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/range_before_render.cmake")
set_tests_properties(cli.mg4576.range_before_render PROPERTIES PASS_REGULAR_EXPRESSION "cli.mg4576.range_before_render: OK" TIMEOUT 300)
# MG-4575: `chart lint` and `midi-export` name bends that fall back, lanes that a mute takes along, silences, and the place of an
# unplayed control; exit codes, counts, MIDI bytes and stored records stay.
add_test(NAME cli.mg4575.lint_and_export_agree
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/mg4575_chart_warnings_place"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_warnings_place.cmake")
set_tests_properties(cli.mg4575.lint_and_export_agree PROPERTIES PASS_REGULAR_EXPRESSION "cli.mg4575.lint_and_export_agree: OK" TIMEOUT 300)
# MG-4253: a drum row that stops inside a bar: export, --strict-warnings, song record, index note, stored answer, re-proof.
add_test(NAME cli.chart_filled_row
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWS=$<$<TARGET_EXISTS:midigenesis_ws>:$<TARGET_FILE:midigenesis_ws>>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_filled_row" "-DROOT=${PROJECT_SOURCE_DIR}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_filled_row.cmake")
set_tests_properties(cli.chart_filled_row PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_filled_row: OK" TIMEOUT 300 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH}")
# MG-3747: a chart export writes the chart's SOUND programs with --sound-programs only (specs/3747-*).
add_test(NAME cli.chart_sound_programs
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_sound_programs"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_sound_programs.cmake")
set_tests_properties(cli.chart_sound_programs PROPERTIES PASS_REGULAR_EXPRESSION "cli.chart_sound_programs: OK" TIMEOUT 300)
# MG-3754: delivery-folder audit against a manifest (specs/3754-*).
add_test(NAME cli.delivery_audit
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/delivery_audit"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/delivery_audit.cmake")
set_tests_properties(cli.delivery_audit PROPERTIES PASS_REGULAR_EXPRESSION "cli.delivery_audit: OK" TIMEOUT 300)
# MG-3653: song factory briefs and pools (specs/3653-*).
add_test(NAME cli.factory_pool
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_pool"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_pool.cmake")
set_tests_properties(cli.factory_pool PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_pool: OK" TIMEOUT 300)
# MG-4204: the TEMPO number in every compound-metre request, old bytes kept, the remark (specs/4204-*).
add_test(NAME cli.factory_compound_tempo
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_compound_tempo"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_compound_tempo.cmake")
set_tests_properties(cli.factory_compound_tempo PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_compound_tempo: OK" TIMEOUT 300)
# MG-3665: factory ask (one sentence -> plan with a pilot of 4 -> pilot -> release -> the rest), mock route.
add_test(NAME cli.factory_ask
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_ask"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_ask.cmake")
set_tests_properties(cli.factory_ask PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_ask: OK" TIMEOUT 300)
# MG-3679: the arm evidence envelope (write, check, pool) and the factory's study refusal (mock route only).
add_test(NAME cli.envelope
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/envelope"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/envelope.cmake")
set_tests_properties(cli.envelope PROPERTIES PASS_REGULAR_EXPRESSION "cli.envelope: OK" TIMEOUT 300)
# MG-3654: song factory prompt sheets (specs/3654-*).
add_test(NAME cli.factory_prompt
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_prompt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_prompt.cmake")
set_tests_properties(cli.factory_prompt PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_prompt: OK" TIMEOUT 300)
# MG-3526: factory cells (specs/3526-*).
add_test(NAME cli.factory_cells
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_cells"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_cells.cmake")
set_tests_properties(cli.factory_cells PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_cells: OK" TIMEOUT 300)
# MG-1373 amendment 002: a rerun names a stored reply first (specs/1373-*).
add_test(NAME cli.factory_rerun_stored
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_rerun_stored"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_rerun_stored.cmake")
set_tests_properties(cli.factory_rerun_stored PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_rerun_stored: OK" TIMEOUT 300)
# MG-1333: the end check of a finished factory block (specs/1333-*).
add_test(NAME cli.factory_endcheck
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_endcheck"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_endcheck.cmake")
set_tests_properties(cli.factory_endcheck PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_endcheck: OK" TIMEOUT 300)
# MG-1376: the cost per accepted song of a factory run folder (specs/1376-*).
add_test(NAME cli.cap_0090_factory_accepted_cost
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_accepted_cost"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_accepted_cost.cmake")
set_tests_properties(cli.cap_0090_factory_accepted_cost PROPERTIES TIMEOUT 300)
# MG-4019: the cost per attempted and per accepted song of a factory run folder (specs/4019-*).
add_test(NAME cli.cap_0052_factory_song_cost
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_song_cost"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_song_cost.cmake")
set_tests_properties(cli.cap_0052_factory_song_cost PROPERTIES TIMEOUT 300)
# MG-1378: reported tokens per song of a factory run folder (specs/1378-*).
add_test(NAME cli.factory_song_usage
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_song_usage"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_song_usage.cmake")
set_tests_properties(cli.factory_song_usage PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_song_usage: OK" TIMEOUT 300)
# MG-3659: song factory per-song records (specs/3659-*).
add_test(NAME cli.factory_record
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_record"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_record.cmake")
set_tests_properties(cli.factory_record PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_record: OK" TIMEOUT 300)
# MG-3771: a factory run cell becomes a song record (specs/3771-*).
add_test(NAME cli.factory_from_cell
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_from_cell"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_from_cell.cmake")
set_tests_properties(cli.factory_from_cell PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_from_cell: OK" TIMEOUT 300)
# MG-3772: a live send reads sending (live) in factory status (specs/3772-*).
add_test(NAME cli.factory_status_live
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_status_live"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_status_live.cmake")
set_tests_properties(cli.factory_status_live PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_status_live: OK" TIMEOUT 300)
# MG-3386 and group 1's end-to-end run: a lost reply and a killed send are open, a restart sends nothing, rerun makes attempt 2.
add_test(NAME cli.group1_reply_e2e
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/group1_reply_e2e"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/group1_reply_e2e.cmake")
set_tests_properties(cli.group1_reply_e2e PROPERTIES PASS_REGULAR_EXPRESSION "cli.group1_reply_e2e: OK" TIMEOUT 300)
# MG-4188: factory post, rebuild and status name the marks that had no effect (specs/4188-*); the planted run uses the twins.
foreach(_mg4188 0 1)
    set(_mg4188_name cli.factory_marks)
    set(_mg4188_pass "cli\\.factory_marks: .*OK")
    if(_mg4188)
        set(_mg4188_name cli.factory_marks_planted)
        set(_mg4188_pass "cli\\.factory_marks planted: .*OK")
    endif()
    add_test(NAME ${_mg4188_name}
             COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>" "-DPLANT=${_mg4188}" "-DFIXTURES=${MG_FIXTURE_DIR}"
                     "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/${_mg4188_name}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_marks.cmake")
    set_tests_properties(${_mg4188_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg4188_pass}" TIMEOUT 300)
endforeach()
# MG-3663: per-song listening notes (specs/3663-*).
add_test(NAME cli.factory_notes
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_notes"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_notes.cmake")
set_tests_properties(cli.factory_notes PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_notes: OK" TIMEOUT 300)
# MG-3664: listen-first picks (specs/3664-*).
add_test(NAME cli.factory_pick
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_pick"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_pick.cmake")
set_tests_properties(cli.factory_pick PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_pick: OK" TIMEOUT 300)
# MG-3674: no-LLM conformance companion commands (specs/3674-*).
add_test(NAME cli.nollm
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/nollm"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/nollm.cmake")
set_tests_properties(cli.nollm PROPERTIES PASS_REGULAR_EXPRESSION "cli.nollm: OK" TIMEOUT 300)
# MG-3667: twists as sheet variants through factory prompt (specs/3667-*).
add_test(NAME cli.factory_twists
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_twists"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_twists.cmake")
set_tests_properties(cli.factory_twists PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_twists: OK" TIMEOUT 300)
# MG-3672: factory rebuild and run decisions (specs/3672-*).
add_test(NAME cli.factory_rebuild
         COMMAND "${CMAKE_COMMAND}" "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_rebuild"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/factory_rebuild.cmake")
set_tests_properties(cli.factory_rebuild PROPERTIES PASS_REGULAR_EXPRESSION "cli.factory_rebuild: OK" TIMEOUT 300)
# MG-3646: preview and generate over a key and chord plan, fitted and reported (specs/3646-*).
add_test(NAME cli.preview_fit
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/preview_fit"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/preview_fit.cmake")
set_tests_properties(cli.preview_fit PROPERTIES PASS_REGULAR_EXPRESSION "cli.preview_fit: OK" TIMEOUT 600)
# MG-3024: preview --response and --response-role (strategy response, flat flag); BASE_SHA is the MIDI file of
# `preview contour_arch --seed 1` written by the build before MG-3024 and BASE_MANIFEST_SHA its --manifest file (line
# ends as LF), both from build c3c9a59fe9 (FR-006).
add_test(NAME cli.preview_response
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/preview_response"
            "-DBASE_SHA=6ce18427dab80b4e2e69abab4ae8d51c081f2caa9bb19c2381b9a1496843e0f3"
            "-DBASE_MANIFEST_SHA=4383213f17d2073e40cdcddf0c1d821f29de6c3d0d3b93fa609d19ac1bce1ee1"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/preview_response.cmake")
set_tests_properties(cli.preview_response PROPERTIES PASS_REGULAR_EXPRESSION "cli.preview_response: OK" TIMEOUT 600)
# Group 5 end-to-end (MG-4063 import, MG-3335 layer comparison, MG-3024 strategy response) through the real binaries.
if(TARGET midigenesis_ws)
    add_test(NAME cli.group5_midi_export_e2e
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DSONG=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/musicxml/tempo_key_changes.mgproj"
                "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/group5_midi_export_e2e"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/group5_midi_export_e2e.cmake")
    set_tests_properties(cli.group5_midi_export_e2e PROPERTIES PASS_REGULAR_EXPRESSION "group5_midi_export_e2e: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3462: absolute paths whose folder name holds Polish and Japanese letters work in midigenesis, midigenesis_mcp,
# midigenesis_visualhost (Qt build only) and mg_repo_check; ASCII output unchanged. Judged by exit code.
if(TARGET midigenesis_visualhost)
  set(_mg3462_vh "-DVISUALHOST=$<TARGET_FILE:midigenesis_visualhost>")
else()
  set(_mg3462_vh "-DVISUALHOST=")
endif()
add_test(NAME cli.unicode_paths
    COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DMCP=$<TARGET_FILE:midigenesis_mcp>" ${_mg3462_vh}
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/unicode_paths"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/unicode_paths.cmake")
set_tests_properties(cli.unicode_paths PROPERTIES TIMEOUT 300)
if(TARGET midigenesis_visualhost)  # the visual host needs the Qt runtime on PATH, as the visualhost.* tests do
  set_tests_properties(cli.unicode_paths PROPERTIES ENVIRONMENT
      "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3620: midi-export writes the pre-MG-3620 bytes for every chart fixture and prints "<severity> <code>: line N:" lines.
add_test(NAME cli.chart_diagnostics
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURES=${MG_FIXTURE_DIR}"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_diagnostics"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_diagnostics.cmake")
# MG-3618 (F11): the patch-profile check shared by the CLI and the review package (contract in specs/3618-*).
add_test(NAME cli.chart_patch_profile
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_patch_profile"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/patch_profile.cmake")
add_test(NAME cli.chart_midi_analysis
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_midi_analysis"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_midi_analysis.cmake")
# MG-3606: batch fixed-timing ceilings on copies of the funk fixture (parity, unknown rows, rerun bytes, refusals).
add_test(NAME cli.suggest_batch
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/suggest_batch"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/suggest_batch.cmake")
# MG-3624 (F17): bound inputs and invalidation of suggest's fixed-timing ceiling.
add_test(NAME cli.suggest_bound
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURE=${MG_FIXTURE_DIR}/chart/funk-002.mgchart"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/suggest_bound"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/suggest_bound.cmake")
# MG-3607: chart check --identity on the synthetic chart fixtures (acceptance (a)-(e), unknown, MIDI inputs, exit codes,
# identical bytes on a second run).
add_test(NAME cli.chart_identity
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURES=${MG_FIXTURE_DIR}/chart/identity"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_identity"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_identity.cmake")
# MG-3715: target check|score (the graded CHART, decision 271) on synthetic chart fixtures: PASS, planted gate zeros,
# genre resolution and refusal, usage and rules errors, the shipped synthetic rules, identical bytes, analyze --all parity.
add_test(NAME cli.fault_check
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURES=${MG_FIXTURE_DIR}/target"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/fault_check"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/fault_check.cmake")
set_tests_properties(cli.fault_check PROPERTIES TIMEOUT 600)
# MG-3718: occurrences join --by-position (no trace) and the measured hook gate of target check (research 16a).
add_test(NAME cli.occurrences_join_position
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURES=${MG_FIXTURE_DIR}/target"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/occurrences_join_position"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/occurrences_join_position.cmake")
set_tests_properties(cli.occurrences_join_position PROPERTIES PASS_REGULAR_EXPRESSION "occurrences_join_position: OK" TIMEOUT 600)
# MG-3717: target check|score name the section where each low CHART family is lowest (text and JSON).
add_test(NAME cli.target_section_lines
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURES=${MG_FIXTURE_DIR}/target"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/target_section_lines"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/target_section_lines.cmake")
set_tests_properties(cli.target_section_lines PROPERTIES PASS_REGULAR_EXPRESSION "target_section_lines: OK" TIMEOUT 600)
# MG-3722: target lanes lists each lane's program, role word and range family, and writes nothing.
add_test(NAME cli.target_lanes
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
            "-DFIXTURES=${MG_FIXTURE_DIR}/target"
            "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/target_lanes"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/target_lanes.cmake")
set_tests_properties(cli.target_lanes PROPERTIES PASS_REGULAR_EXPRESSION "target_lanes: OK" TIMEOUT 600)
add_test(NAME cli.analyze_melody_source COMMAND midigenesis analyze "${MG_CLI_OUT}/ref.mgproj")
set_tests_properties(cli.analyze_melody_source PROPERTIES FIXTURES_REQUIRED cli_song PASS_REGULAR_EXPRESSION "\"melodySource\": {[^}]*\"kind\": \"(lead|theme|fallback|none)\"")
# MG-121 follow-up (paper/code mismatch item 13): `analyze --all` reports every catalogue metric; the default stays at 39.
mg_r7_converted_test(
    NAME cli.analyze_all_metrics
    PROGRAM analyze_all_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/analyze_all_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/analyze_all_check.py)
add_test(NAME cli.analyze_all_metrics COMMAND mg_core_tests analyze_all_check
         $<TARGET_FILE:midigenesis> "${MG_CLI_OUT}/ref.mgproj" "${PROJECT_SOURCE_DIR}/docs/metrics/metric-registry.json")
set_tests_properties(cli.analyze_all_metrics PROPERTIES FIXTURES_REQUIRED cli_song PASS_REGULAR_EXPRESSION "analyze_all_check: OK metrics=[0-9]+")
# MG-648: `export` writes export_report.json equal to the golden report of the planted fixture, prints the
# export_report/export_drop lines, and a removed golden item is detected.
# Version note (chore RP-178 F3-03, 2026-12-04): with SMF export version 3 the golden's D dorian key_change detail reads
# "written as a minor key signature (A minor, no sharps or flats); the exact key is kept in an mg:key text event"
# (was "written as a major key signature"); every other item is unchanged.
# Version note (MG-1266..MG-1268, 2026-12-12): the planted chord of mixed lengths and the doubled pitch are written as
# further voices (no chord_duration or duplicate_pitch items) and the velocities item is changed ("written as N dynamics
# marks"), so the golden has 8 items (was 11); regenerated with --write-golden.
# Version note (MG-2319, MG-2614, 2026-12-21): the report gains the "interchange" block (MG-2319) and the "fidelity" block
# (MG-2614), and the per-track file's overlap rewrites are items too (2 more items: 10, was 8; the key approximation is
# reported once, for the full file); sha256
# d61f68bbaae6aa2fe96f289c65d0e73e4430e70c5c02b9c4ab4e27b3343f8b20 -> b47726f82f432d55e126b789d71f5001c2274e6cf591f626b236ac20d0d4cd2e.
mg_r7_converted_test(
    NAME cli.r6_export_report
    PROGRAM r6_export_report_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/r6_export_report_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    FIXTURES "${MG_FIXTURE_DIR}/r6_export"
    OLD_HARNESS tests/scripts/r6_export_report_check.py)
# MG-2991 FR-008: `midigenesis export --roundtrip-report` writes roundtrip_report.json and prints its summary.
add_test(NAME cli.export_roundtrip_report COMMAND mg_core_tests mg2991_roundtrip_report_check cli $<TARGET_FILE:midigenesis>
         "${MG_FIXTURE_DIR}/r6_export/planted.mgproj" "${CMAKE_CURRENT_BINARY_DIR}/export_roundtrip_report")
set_tests_properties(cli.export_roundtrip_report PROPERTIES PASS_REGULAR_EXPRESSION "mg2991_roundtrip_report_check cli: OK" TIMEOUT 300)
add_test(NAME cli.r6_export_report COMMAND mg_core_tests r6_export_report_check
         $<TARGET_FILE:midigenesis> "${MG_FIXTURE_DIR}/r6_export/planted.mgproj" "${MG_FIXTURE_DIR}/r6_export/planted.export_report.json"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_export_report")
set_tests_properties(cli.r6_export_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_export_report_check: OK items=[0-9]+")
set_tests_properties(cli.catalog PROPERTIES PASS_REGULAR_EXPRESSION "299 strategies")
# MG-300: genre profiles accepted by `generate --preset` (count source for the documentation checker).
add_test(NAME cli.presets COMMAND midigenesis presets)
set_tests_properties(cli.presets PROPERTIES PASS_REGULAR_EXPRESSION "progressive_trance\t[a-z]+\t4/4\t.*historical.*\n[0-9]+ presets")
add_test(NAME cli.presets_rejects_arguments COMMAND midigenesis presets extra)
set_tests_properties(cli.presets_rejects_arguments PROPERTIES WILL_FAIL TRUE)
# MG-1442: the list narrowed by a text and a metre. Written and compiled, not run.
add_test(NAME cli.presets.search_and_meter_filter COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/presets_search.cmake")
set_tests_properties(cli.presets.search_and_meter_filter PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "presets_search: OK")
# MG-634: prompt aliases (list, resolve, announced fallback) and analysis profile source/basis for every preset.
add_test(NAME cli.aliases COMMAND midigenesis aliases)
set_tests_properties(cli.aliases PROPERTIES PASS_REGULAR_EXPRESSION "lofi\tlofi_hiphop\tsynonym\n.*\n[0-9]+ aliases")
add_test(NAME cli.aliases_rejects_arguments COMMAND midigenesis aliases extra)
set_tests_properties(cli.aliases_rejects_arguments PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.aliases_resolve_lofi COMMAND midigenesis aliases --resolve "lofi")
set_tests_properties(cli.aliases_resolve_lofi PROPERTIES PASS_REGULAR_EXPRESSION "\"preset\": \"lofi_hiphop\"")
add_test(NAME cli.aliases_resolve_boom_bap COMMAND midigenesis aliases --resolve "boom bap")
set_tests_properties(cli.aliases_resolve_boom_bap PROPERTIES PASS_REGULAR_EXPRESSION "\"preset\": \"boom_bap\"")
add_test(NAME cli.aliases_resolve_pop COMMAND midigenesis aliases --resolve "pop")
set_tests_properties(cli.aliases_resolve_pop PROPERTIES PASS_REGULAR_EXPRESSION "\"preset\": \"pop\"")
add_test(NAME cli.aliases_resolve_fallback COMMAND midigenesis aliases --resolve "a song about the sea")
set_tests_properties(cli.aliases_resolve_fallback PROPERTIES PASS_REGULAR_EXPRESSION "\"announcement\": \"no genre word in the prompt matched a preset. using the default preset progressive_trance.*\"fallback\": true")
add_test(NAME cli.aliases_resolve_mixed COMMAND midigenesis aliases --resolve "jazz and rock fusion")
set_tests_properties(cli.aliases_resolve_mixed PROPERTIES PASS_REGULAR_EXPRESSION "\"matched\": \"jazz\".*\"preset\": \"jazz\"")
add_test(NAME cli.aliases_resolve_mixed_announced COMMAND midigenesis aliases --resolve "jazz and rock fusion")
set_tests_properties(cli.aliases_resolve_mixed_announced PROPERTIES PASS_REGULAR_EXPRESSION "also matched: rock [(]not used[)]")
# MG-3841: the cultural-scope statement, the weight profiles shown, the generated alias page and its stale check.
add_test(NAME cli.aliases_scope COMMAND midigenesis aliases --scope)
set_tests_properties(cli.aliases_scope PROPERTIES PASS_REGULAR_EXPRESSION "English genre, style and form names.*Western popular, dance, jazz and art-music.*fallback is announced.*No word is translated or guessed.*not a judgement of any music")
add_test(NAME cli.aliases_options_exclusive COMMAND midigenesis aliases --scope --profiles)
set_tests_properties(cli.aliases_options_exclusive PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.aliases_profiles COMMAND midigenesis aliases --profiles)
set_tests_properties(cli.aliases_profiles PROPERTIES PASS_REGULAR_EXPRESSION "\nfolk_waltz\tneutral\tharmony\\.chord_tone_ratio=0\\.133,harmony\\.scale_alignment=0\\.133,.*\nboom_bap\tderived:lofi_hiphop\texpression\\.microtiming=0\\.100,.*\n[0-9]+ profiles\n$")
add_test(NAME cli.aliases_page COMMAND midigenesis aliases --page)
set_tests_properties(cli.aliases_page PROPERTIES PASS_REGULAR_EXPRESSION "^<!-- mg:aliases-page begin [^\n]*-->\n\n[*][*]Scope of the prompt words[.][*][*] .*\n[|] lofi [|] `lofi_hiphop` [|] synonym [|]\n.*\nTotal: [0-9]+ aliases[.]\n.*\n[|] `boom_bap` [|] `derived:lofi_hiphop` [|]\n.*\nProfiles: [0-9]+ authored, [0-9]+ derived, [0-9]+ neutral[.]\n\n<!-- mg:aliases-page end -->\n$")
add_test(NAME cli.aliases_page_current COMMAND midigenesis aliases --check-page "${PROJECT_SOURCE_DIR}/docs/guides/engines.md")
set_tests_properties(cli.aliases_page_current PROPERTIES PASS_REGULAR_EXPRESSION "^alias page current: ")
add_test(NAME cli.aliases_page_stale_planted COMMAND midigenesis aliases --check-page "${CMAKE_CURRENT_SOURCE_DIR}/cli/aliases_page/stale_row.md")
set_tests_properties(cli.aliases_page_stale_planted PROPERTIES PASS_REGULAR_EXPRESSION "error: \\[aliases\\.page_stale\\] .* line [0-9]+ of the alias block: page \"")
add_test(NAME cli.aliases_page_markers_planted COMMAND midigenesis aliases --check-page "${CMAKE_CURRENT_SOURCE_DIR}/cli/aliases_page/no_markers.md")
set_tests_properties(cli.aliases_page_markers_planted PROPERTIES PASS_REGULAR_EXPRESSION "error: \\[aliases\\.page_markers\\] .* has no begin marker line")
add_test(NAME cli.aliases_page_exit COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DROOT=${PROJECT_SOURCE_DIR}"
         "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/aliases_page_exit" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/aliases_page_exit.cmake")
set_tests_properties(cli.aliases_page_exit PROPERTIES PASS_REGULAR_EXPRESSION "cli.aliases_page_exit: OK" TIMEOUT 60)
add_test(NAME cli.prompt_preset_lofi COMMAND midigenesis generate --prompt "lofi hip hop" --seed 1 --out "${MG_CLI_OUT}/prompt_lofi.mid")
set_tests_properties(cli.prompt_preset_lofi PROPERTIES PASS_REGULAR_EXPRESSION "prompt preset: lofi_hiphop [(]matched \"lofi hip hop\"[)][^a-z]+wrote ")
add_test(NAME cli.prompt_preset_fallback COMMAND midigenesis generate --prompt "a song about the sea" --seed 1 --out "${MG_CLI_OUT}/prompt_sea.mid")
set_tests_properties(cli.prompt_preset_fallback PROPERTIES PASS_REGULAR_EXPRESSION "notice: no genre word in the prompt matched a preset. using the default preset progressive_trance")
add_test(NAME cli.prompt_preset_override COMMAND midigenesis generate --prompt "lofi hip hop" --preset jazz --seed 1 --out "${MG_CLI_OUT}/prompt_override.mid")
set_tests_properties(cli.prompt_preset_override PROPERTIES PASS_REGULAR_EXPRESSION "prompt preset: lofi_hiphop overridden by --preset jazz")
# MG-064 fix (research RP-164 X8): generate reads a bare tonic and a hyphenated accidental, and announces the default key.
add_test(NAME cli.prompt_key_bare COMMAND midigenesis generate --prompt "Driving rock verse in E with power-chord guitar and steady eighth-note bass" --seed 2026 --out "${MG_CLI_OUT}/prompt_key_bare.mid")
set_tests_properties(cli.prompt_key_bare PROPERTIES PASS_REGULAR_EXPRESSION "prompt key: E major [(]tonic stated \"in E\"; mode not stated, major by default[)]")  # MG-3381 amended
add_test(NAME cli.prompt_key_flat COMMAND midigenesis generate --prompt "Funky clavinet riff in B-flat minor over syncopated kick and slap bass" --seed 2026 --out "${MG_CLI_OUT}/prompt_key_flat.mid")
set_tests_properties(cli.prompt_key_flat PROPERTIES PASS_REGULAR_EXPRESSION "prompt key: Bb minor [(]stated \"in B-flat minor\"[)]")
add_test(NAME cli.prompt_key_default COMMAND midigenesis generate --prompt "a song in a dark mood" --seed 1 --out "${MG_CLI_OUT}/prompt_key_default.mid")
set_tests_properties(cli.prompt_key_default PROPERTIES PASS_REGULAR_EXPRESSION "notice: key not stated; using [A-G][#b]? [a-z]+ [(]default of preset progressive_trance[)]")
# MG-064 tempo fix (research RP-164 X8): generate reads a stated tempo and a range, and announces the default tempo.
add_test(NAME cli.prompt_tempo_stated COMMAND midigenesis generate --prompt "Lazy late-night jazz trio feel in F at 92 beats per minute" --seed 2026 --out "${MG_CLI_OUT}/prompt_tempo_stated.mid")
set_tests_properties(cli.prompt_tempo_stated PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 92 BPM [(]stated \"92 beats per minute\"[)]")
add_test(NAME cli.prompt_tempo_range COMMAND midigenesis generate --prompt "house groove in A minor, 120-128 bpm" --seed 2026 --out "${MG_CLI_OUT}/prompt_tempo_range.mid")
set_tests_properties(cli.prompt_tempo_range PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 124 BPM [(]stated \"120-128 bpm\", midpoint of the range[)]")
add_test(NAME cli.prompt_tempo_default COMMAND midigenesis generate --prompt "a song in a dark mood" --seed 1 --out "${MG_CLI_OUT}/prompt_tempo_default.mid")
set_tests_properties(cli.prompt_tempo_default PROPERTIES PASS_REGULAR_EXPRESSION "notice: tempo not stated; using [0-9]+ BPM [(]default of preset progressive_trance[)]")
# MG-3321 (DRAFT-03e): generate --prompt names each instrument of the prompt, realised or its fallback.
add_test(NAME cli.mg3321.instrument_realised_line COMMAND midigenesis generate --prompt "slow hymn with choir chords" --seed 1
         --out "${MG_CLI_OUT}/mg3321_choir.mid")
set_tests_properties(cli.mg3321.instrument_realised_line PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "prompt instrument: choir for chords: realised [(]program 53 Choir Aahs[)]")
add_test(NAME cli.mg3321.instrument_fallback_line COMMAND midigenesis generate --prompt "a sitar lead over drums" --seed 1
         --out "${MG_CLI_OUT}/mg3321_sitar.mid")
set_tests_properties(cli.mg3321.instrument_fallback_line PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "prompt instrument: sitar for lead: fallback to program [0-9]+ [^:]+: no catalogued program for \"sitar\"")
# MG-3385 (DRAFT-02e): a genre word's metre is inherited, a stated metre and length win over a hand-chosen preset, and
# the last line gives the take comparison columns.
add_test(NAME cli.mg3385.waltz_inherited_line COMMAND midigenesis generate --prompt "a gentle waltz" --seed 1
         --out "${MG_CLI_OUT}/mg3385_waltz.mid")
set_tests_properties(cli.mg3385.waltz_inherited_line PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "prompt meter: 3/4 [(]inherited from the genre word \"waltz\"[)]")
add_test(NAME cli.mg3385.explicit_metre_over_preset COMMAND midigenesis generate --prompt "a song in 4/4, two minutes long" --preset folk_waltz
         --seed 1 --out "${MG_CLI_OUT}/mg3385_preset.mid")
set_tests_properties(cli.mg3385.explicit_metre_over_preset PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "prompt meter: 4/4 [(]stated \"4/4\"[)].*prompt length: 120 seconds [(]stated \"two minutes\"[)].*prompt sources: requested meter 4/4, length [0-9]+ bars; inherited none; defaulted none")
add_test(NAME cli.mg3385.sources_line COMMAND midigenesis generate --prompt "waltz in 4/4" --seed 1 --out "${MG_CLI_OUT}/mg3385_sources.mid")
set_tests_properties(cli.mg3385.sources_line PROPERTIES TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "prompt sources: requested meter 4/4; inherited length [0-9]+ bars; defaulted none")
# MG-3329 (DRAFT-02a): generate --prompt --read-back shows the brief's fields with their sources and writes nothing.
foreach(_case text json nofile needs_prompt edit)
    set(_name "cli.mg3329.read_back_${_case}")
    if(_case STREQUAL "nofile")
        set(_name "cli.mg3329.read_back_writes_nothing")
    elseif(_case STREQUAL "edit")
        set(_name "cli.mg3329.edit_used_by_generate")
    endif()
    add_test(NAME ${_name} COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/brief_read_back"
        -DCASE=${_case} -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/brief_read_back.cmake")
    set_tests_properties(${_name} PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "brief_read_back: OK")
endforeach()
# MG-4284: the preview shows the tempo that the written file has, for a slow, a fast, an "upbeat" and a moderate word.
add_test(NAME cli.mg4284.preview_tempo_equals_file COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/brief_read_back" -DCASE=tempo -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/brief_read_back.cmake")
set_tests_properties(cli.mg4284.preview_tempo_equals_file PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "brief_read_back: OK")
# MG-2603: every prompt field is honoured or announced: tempo words read the chosen preset's band (MG-1405: new briefs clamp it
# into a fixed range per word: slow 60-80, fast 130-160, upbeat 110-130 BPM), the metre and the length
# get a line (stated or default), lowercase keys with a joined accidental are read, and an unknown genre is named.
add_test(NAME cli.prompt_fields.tempo_slow COMMAND midigenesis generate --prompt "a slow lofi hip hop beat" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_slow.mid")
set_tests_properties(cli.prompt_fields.tempo_slow PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 60 BPM [(]tempo word \"slow\": the 60-80 BPM range, preset lofi_hiphop 60-84 BPM[)]")
add_test(NAME cli.prompt_fields.tempo_fast COMMAND midigenesis generate --prompt "fast techno, quick and slow" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_fast.mid")
set_tests_properties(cli.prompt_fields.tempo_fast PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 1[3-6][0-9] BPM [(]tempo word \"fast\": the 130-160 BPM range, preset techno [0-9]+-[0-9]+ BPM[)]; also read and not used: \"quick\" \"slow\"")
add_test(NAME cli.prompt_fields.tempo_moderate COMMAND midigenesis generate --prompt "a mid-tempo pop song" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_moderate.mid")
set_tests_properties(cli.prompt_fields.tempo_moderate PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 112 BPM [(]tempo word \"mid-tempo\": the default of preset pop")
add_test(NAME cli.prompt_fields.tempo_stated_wins COMMAND midigenesis generate --prompt "slow house at 124 bpm" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_stated.mid")
set_tests_properties(cli.prompt_fields.tempo_stated_wins PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 124 BPM [(]stated \"124 bpm\"[)]\nnotice: tempo word \"slow\" not used: the stated tempo wins")
add_test(NAME cli.prompt_fields.tempo_flag_wins COMMAND midigenesis generate --prompt "a slow pop song" --tempo 100 --seed 1 --out "${MG_CLI_OUT}/prompt_fields_flag.mid")
set_tests_properties(cli.prompt_fields.tempo_flag_wins PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: [0-9]+ BPM overridden by --tempo 100")
add_test(NAME cli.prompt_fields.tempo_whole_words COMMAND midigenesis generate --prompt "a slowcore breakfast song" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_whole.mid")
set_tests_properties(cli.prompt_fields.tempo_whole_words PROPERTIES PASS_REGULAR_EXPRESSION "notice: tempo not stated; using [0-9]+ BPM")
add_test(NAME cli.prompt_fields.all_fields COMMAND midigenesis generate --prompt "upbeat pop song in D minor at 3/4, 100 seconds" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_all.mid")
set_tests_properties(cli.prompt_fields.all_fields PROPERTIES PASS_REGULAR_EXPRESSION "prompt key: D minor [(]stated \"in D minor\"[)]\nprompt tempo: 1[12][0-9] BPM [(]tempo word \"upbeat\": the 110-130 BPM range, preset pop [0-9]+-[0-9]+ BPM[)]\nprompt meter: 3/4 [(]stated \"3/4\"[)]\nprompt length: 100 seconds [(]stated \"100 seconds\"[)]; made [0-9]+ bars, [0-9.]+ seconds\nprompt preset: pop [(]matched \"pop\"[)]\nwrote ")
add_test(NAME cli.prompt_fields.defaults_announced COMMAND midigenesis generate --prompt "a song about the sea" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_defaults.mid")
set_tests_properties(cli.prompt_fields.defaults_announced PROPERTIES PASS_REGULAR_EXPRESSION "notice: key not stated; using [^\n]+\nnotice: tempo not stated; using [^\n]+\nnotice: meter not stated; using 4/4\nnotice: length not stated; using the form of preset progressive_trance [(][0-9]+ bars, [0-9.]+ seconds[)]\nnotice: no genre word")
add_test(NAME cli.prompt_fields.lowercase_key COMMAND midigenesis generate --prompt "lofi hip hop in e-flat, 2 minutes" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_key.mid")
set_tests_properties(cli.prompt_fields.lowercase_key PROPERTIES PASS_REGULAR_EXPRESSION "prompt key: Eb major [(]tonic stated \"in e-flat\"; mode not stated, major by default[)].*prompt length: 120 seconds [(]stated \"2 minutes\"[)]")
add_test(NAME cli.prompt_fields.unknown_genre_named COMMAND midigenesis generate --prompt "a shoegaze song in E" --seed 1 --out "${MG_CLI_OUT}/prompt_fields_genre.mid")
set_tests_properties(cli.prompt_fields.unknown_genre_named PROPERTIES PASS_REGULAR_EXPRESSION "notice: no genre word in the prompt matched a preset; using the default preset progressive_trance [^\n]*\"shoegaze\" names no preset [(]did you mean rock[?][)]")
add_test(NAME cli.prompt_fields.meter_flag_wins COMMAND midigenesis generate --prompt "a waltz" --meter 4/4 --bars 8 --seed 1 --out "${MG_CLI_OUT}/prompt_fields_flags.mid")
set_tests_properties(cli.prompt_fields.meter_flag_wins PROPERTIES PASS_REGULAR_EXPRESSION "prompt meter: \"waltz\" overridden by --meter 4/4\nprompt length: not stated; overridden by --bars 8")
# MG-2969 (additions to MG-064): prompt conflicts are printed and stored with the key and tempo lines; MIDI bytes unchanged.
foreach(_mg2969 lines project)
    if(_mg2969 STREQUAL "lines")
        set(_mg2969_name cli.mg2969_prompt_key_conflicts)
    else()
        set(_mg2969_name cli.mg2969_prompt_project_metadata)
    endif()
    add_test(NAME ${_mg2969_name}
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2969_${_mg2969}" -DMODE=${_mg2969}
                -P "${PROJECT_SOURCE_DIR}/tests/cli/prompt/mg2969_prompt_conflicts.cmake")
    set_tests_properties(${_mg2969_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg2969_prompt_conflicts ${_mg2969}: OK" TIMEOUT 300)
endforeach()
# MG-2341: mgl diff compares canonical forms
add_test(NAME cli.mg2341_mgl_diff
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2341_mgl_diff
            -DREPO=${PROJECT_SOURCE_DIR} -P "${PROJECT_SOURCE_DIR}/tests/cli/mgl/mg2341_mgl_diff.cmake")
set_tests_properties(cli.mg2341_mgl_diff PROPERTIES PASS_REGULAR_EXPRESSION "mg2341_mgl_diff: OK" TIMEOUT 300)
add_test(NAME cli.prompt_tempo_override COMMAND midigenesis generate --prompt "house groove at 124 bpm" --tempo 100 --seed 1 --out "${MG_CLI_OUT}/prompt_tempo_override.mid")
set_tests_properties(cli.prompt_tempo_override PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 124 BPM overridden by --tempo 100")
add_test(NAME cli.analyze_profile_setup COMMAND midigenesis generate --preset house --seed 1 --out "${MG_CLI_OUT}/house.mid" --project "${MG_CLI_OUT}/house.mgproj")
set_tests_properties(cli.analyze_profile_setup PROPERTIES FIXTURES_SETUP cli_house)
add_test(NAME cli.analyze_profile_project COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mgproj")
set_tests_properties(cli.analyze_profile_project PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\"basis\": \"derived:techno\".*\"profile\": \"house\".*\"source\": \"project\"")
add_test(NAME cli.analyze_profile_explicit_derived COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mgproj" --weights downtempo)
set_tests_properties(cli.analyze_profile_explicit_derived PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\"profile\": \"downtempo\".*\"source\": \"explicit\"")
add_test(NAME cli.analyze_profile_unknown COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mgproj" --weights no_such_profile)
# MG-3749: an unknown --weights profile is a bad argument (exit 2, checked by cli.exit_codes), no longer a report field.
set_tests_properties(cli.analyze_profile_unknown PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\\[analyze\\.weights\\] --weights no_such_profile: no weight profile for 'no_such_profile'")
add_test(NAME cli.analyze_profile_default COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mid")
set_tests_properties(cli.analyze_profile_default PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\"source\": \"default\".*\"profileNote\": \"no preset recorded")
# MG-2361: the engines of one method family, for every family of the full list.
add_test(NAME backlog.r8_088.ac01 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/strategies_by_category.cmake")
set_tests_properties(backlog.r8_088.ac01 PROPERTIES TIMEOUT 300)
# MG-252: describe/run one strategy by id; select strategies per role when composing (one per role group + negatives).
add_test(NAME cli.catalog_describe COMMAND midigenesis catalog arp_up)
set_tests_properties(cli.catalog_describe PROPERTIES PASS_REGULAR_EXPRESSION "category=arpeggio.*fixture_sha256=[0-9a-f]+")
add_test(NAME cli.catalog_describe_limits COMMAND midigenesis catalog af_rondo)  # MG-636, MG-3789: both situations
set_tests_properties(cli.catalog_describe_limits PROPERTIES PASS_REGULAR_EXPRESSION "min_section_bars=[0-9]+.*min_register_span=[0-9]+.*limits.catalogue=min_section_bars:[0-9]+ .*from bar 1, .*limits.song=min_section_bars:[0-9]+ .*C major, .*from bar 9, .*fixture_sha256=")
add_test(NAME cli.catalog_describe_unknown COMMAND midigenesis catalog no_such_strategy)
set_tests_properties(cli.catalog_describe_unknown PROPERTIES WILL_FAIL TRUE)
# MG-3617 (F10, FR-6): the --metadata view equals the committed snapshot.
add_test(NAME cli.catalog_metadata COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DSNAPSHOT=${PROJECT_SOURCE_DIR}/tests/catalog/metadata.json" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/catalog_metadata.cmake")
set_tests_properties(cli.catalog_metadata PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "catalog_metadata: view equals tests/catalog/metadata.json")
add_test(NAME cli.catalog_seed_sensitive COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>  # MG-1262
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/catalog_seed_sensitive.cmake")
set_tests_properties(cli.catalog_seed_sensitive PROPERTIES TIMEOUT 300)  # the script fails with FATAL_ERROR on any mismatch
# owner decision 97 (phase 2 wave 1): fixed preset and seed give the same MIDI bytes (replaces the docs/samples check)
add_test(NAME cli.generate_seed_determinism COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_BINARY_DIR}/cli_generate_seed_determinism" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/generate_seed_determinism.cmake")
set_tests_properties(cli.generate_seed_determinism PROPERTIES TIMEOUT 300)  # the script fails with FATAL_ERROR on any mismatch
# MG-1543/MG-1544: generate switches --reuse-theme, --independent-bass, --guard-pad-bass (stored in the project) and the
# catalog seed note. Written and compiled, not run.
add_test(NAME cli.generate_song_switches COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/generate_song_switches" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/generate_song_switches.cmake")
set_tests_properties(cli.generate_song_switches PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "generate_song_switches: OK")
# MG-3497: `midigenesis additive-compare` (two additive groupings role by role). Written and compiled, not run.
add_test(NAME cli.additive_compare COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/additive_compare" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/additive_compare.cmake")
set_tests_properties(cli.additive_compare PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "additive_compare: OK")
# MG-1536: `midigenesis shape` (ex_* strategies on an existing track; opt-in tempo map, pedal, CC11). Written and
# compiled, not run.
add_test(NAME cli.shape_expression COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/musicxml/tempo_key_changes.mgproj"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/shape_expression" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/shape_expression.cmake")
set_tests_properties(cli.shape_expression PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "shape_expression: OK")
# MG-3496: `midigenesis beat-feel`, `bass-lag` and `generate --kick-bass --bass-budget`. Written and compiled, not run.
add_test(NAME cli.beat_feel COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/musicxml/tempo_key_changes.mgproj"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/beat_feel" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/beat_feel.cmake")
set_tests_properties(cli.beat_feel PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "beat_feel: OK")
# MG-3482: midigenesis part-clip writes one part of one section as a named clip and an audition; refusals write nothing.
add_test(NAME cli.part_clip COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/musicxml/tempo_key_changes.mgproj"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/part_clip" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/part_clip.cmake")
set_tests_properties(cli.part_clip PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "part_clip: OK")
# MG-3562: a compile over a base song names the controllers of unlocked tracks that it leaves out.
mg_test_program(mg_core_tests compile_base_controllers_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/compile_base_controllers_check.cpp")
target_link_libraries(compile_base_controllers_check PRIVATE mg_core mg_test_harness)
target_include_directories(compile_base_controllers_check PRIVATE "${MG_TEST_HARNESS_DIR}")
mg_apply_flags(compile_base_controllers_check)
add_test(NAME cli.compile_base_controllers_function COMMAND mg_core_tests compile_base_controllers_check function)
add_test(NAME cli.compile_base_controllers_commands COMMAND mg_core_tests compile_base_controllers_check commands
    $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/compile_base_controllers")
set_tests_properties(cli.compile_base_controllers_function cli.compile_base_controllers_commands PROPERTIES
    TIMEOUT 600 PASS_REGULAR_EXPRESSION "compile_base_controllers_check: OK")

# MG-3558: every command that writes a song checks all locks before saving: the shared check with each kind of lock, then the
# commands (beat-feel keeps; pipeline, mgl patch and mgl compile --base refuse, no file). MG-3936 adds kick-lock and the
# reviewed list of functions that write a song, MG-3937 shape, harmonize and restyle.
mg_test_program(mg_core_tests locks_before_saving_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/locks_before_saving_check.cpp")
target_link_libraries(locks_before_saving_check PRIVATE mg_core mg_test_harness)
target_include_directories(locks_before_saving_check PRIVATE "${MG_TEST_HARNESS_DIR}")
mg_apply_flags(locks_before_saving_check)
add_test(NAME cli.locks_before_saving_function COMMAND mg_core_tests locks_before_saving_check function)
add_test(NAME cli.locks_before_saving_commands COMMAND mg_core_tests locks_before_saving_check commands
    $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/locks_before_saving")
add_test(NAME cli.locks_before_saving_writers COMMAND mg_core_tests locks_before_saving_check writers
    "${PROJECT_SOURCE_DIR}/src/cli" "${CMAKE_CURRENT_SOURCE_DIR}/cli/song_writers.tsv")
set_tests_properties(cli.locks_before_saving_function cli.locks_before_saving_commands cli.locks_before_saving_writers PROPERTIES
    TIMEOUT 600 PASS_REGULAR_EXPRESSION "locks_before_saving_check: OK")
# MG-4818: a plan never retunes locked music: the rule, song folders, MCP, and the command line on synthetic songs.
mg_test_program(mg_core_tests mg4818_locked_tuning_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/mg4818_locked_tuning_check.cpp")
target_link_libraries(mg4818_locked_tuning_check PRIVATE mg_mcp mg_core mg_test_harness)
target_include_directories(mg4818_locked_tuning_check PRIVATE "${MG_TEST_HARNESS_DIR}")
mg_apply_flags(mg4818_locked_tuning_check)
add_test(NAME core.mg4818.locked_tuning_rule COMMAND mg_core_tests mg4818_locked_tuning_check rule)
add_test(NAME core.mg4818.locked_tuning_songs COMMAND mg_core_tests mg4818_locked_tuning_check songs)
add_test(NAME core.mg4818.locked_tuning_mcp COMMAND mg_core_tests mg4818_locked_tuning_check mcp "${CMAKE_CURRENT_BINARY_DIR}/mg4818_mcp")
add_test(NAME cli.mg4818.locked_tuning_commands COMMAND mg_core_tests mg4818_locked_tuning_check commands
    $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/mg4818_commands")
set_tests_properties(core.mg4818.locked_tuning_rule core.mg4818.locked_tuning_songs core.mg4818.locked_tuning_mcp cli.mg4818.locked_tuning_commands
    PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mg4818_locked_tuning_check [a-z]+: OK")
# MG-4820: a locked note stays in its track; fitted words that a compile drops are named.
mg_test_program(mg_core_tests mg4820_locked_note_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/mg4820_locked_note_check.cpp")
target_link_libraries(mg4820_locked_note_check PRIVATE mg_mcp mg_core mg_test_harness)
target_include_directories(mg4820_locked_note_check PRIVATE "${MG_TEST_HARNESS_DIR}")
mg_apply_flags(mg4820_locked_note_check)
add_test(NAME core.mg4820.locked_note_rule COMMAND mg_core_tests mg4820_locked_note_check rule)
add_test(NAME core.mg4820.locked_note_songs COMMAND mg_core_tests mg4820_locked_note_check songs)
add_test(NAME core.mg4820.dropped_words_mcp COMMAND mg_core_tests mg4820_locked_note_check mcp "${CMAKE_CURRENT_BINARY_DIR}/mg4820_mcp")
add_test(NAME cli.mg4820.dropped_words_commands COMMAND mg_core_tests mg4820_locked_note_check commands
    $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/mg4820_commands")
set_tests_properties(core.mg4820.locked_note_rule core.mg4820.locked_note_songs core.mg4820.dropped_words_mcp cli.mg4820.dropped_words_commands
    PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mg4820_locked_note_check [a-z]+: OK")
# MG-1469: `midigenesis harmonize` (a chord track under a melody). Written and compiled, not run.
add_test(NAME cli.harmonize COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/musicxml/tempo_key_changes.mgproj"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/harmonize" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/harmonize.cmake")
set_tests_properties(cli.harmonize PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "harmonize: OK")
# MG-3827: the MCP tool melody.harmonize proposes what the command writes and leaves the open song as it was.
mg_test_program(mg_core_tests mcp_melody_harmonize_check ${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/mcp_melody_harmonize_check.cpp)
target_link_libraries(mcp_melody_harmonize_check PRIVATE mg_mcp mg_core)
target_include_directories(mcp_melody_harmonize_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/support)
mg_apply_flags(mcp_melody_harmonize_check)
add_test(NAME mcp.melody_harmonize COMMAND mg_core_tests mcp_melody_harmonize_check $<TARGET_FILE:midigenesis>
         "${CMAKE_CURRENT_BINARY_DIR}/mcp_melody_harmonize")
set_tests_properties(mcp.melody_harmonize PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mcp_melody_harmonize_check: OK")
# MG-4140: key pressure follows the note map, by the command and by export.lanes, read back; no-map bytes as the base build.
mg_test_program(mg_core_tests mcp_lanes_pressure_check ${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/mcp_lanes_pressure_check.cpp)
target_link_libraries(mcp_lanes_pressure_check PRIVATE mg_mcp mg_core)
target_include_directories(mcp_lanes_pressure_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/support)
mg_apply_flags(mcp_lanes_pressure_check)
add_test(NAME mcp.lanes_pressure COMMAND mg_core_tests mcp_lanes_pressure_check $<TARGET_FILE:midigenesis>
         "${CMAKE_CURRENT_BINARY_DIR}/mcp_lanes_pressure" "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/lanes")
set_tests_properties(mcp.lanes_pressure PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mcp_lanes_pressure_check: OK")
# MG-1473: `midigenesis restyle` (selected bars, motif relations kept). Written and compiled, not run.
add_test(NAME cli.restyle COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/musicxml/tempo_key_changes.mgproj"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/restyle" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/restyle.cmake")
set_tests_properties(cli.restyle PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "restyle: OK")
# MG-1418: `midigenesis song-from-source` with and without --no-transitions. Written and compiled, not run.
add_test(NAME cli.song_from_source COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/song_from_source" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/song_from_source.cmake")
set_tests_properties(cli.song_from_source PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "song_from_source: OK")
# MG-1545: `midigenesis catalog <id> --control PARAM` and `--chord-response`. Written and compiled, not run.
add_test(NAME cli.catalog_control_response COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/catalog_control_response.cmake")
set_tests_properties(cli.catalog_control_response PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "catalog_control_response: OK")
foreach(_mg_pair IN ITEMS "lead=contour_arch" "bass=bass_octave" "drums=drums_four_on_floor" "pad=pad_voice_led" "arpeggio=arp_up" "chords=hp_circle_of_fifths" "strings=ii_string_divisi" "piano=ii_piano_hands" "guitar=ii_guitar_voicing" "piano=cpx_florid")
    string(REPLACE "=" ";" _mg_parts "${_mg_pair}")
    list(GET _mg_parts 0 _mg_role)
    list(GET _mg_parts 1 _mg_id)
    add_test(NAME cli.generate_strategy_${_mg_role}_${_mg_id} COMMAND midigenesis generate --preset progressive_trance --form drop:4 --seed 7
        --strategy ${_mg_pair} --out "${MG_CLI_OUT}/strategy_${_mg_id}.mid")
    set_tests_properties(cli.generate_strategy_${_mg_role}_${_mg_id} PROPERTIES PASS_REGULAR_EXPRESSION "track ${_mg_role} strategy=${_mg_id} notes=[1-9]")
endforeach()
add_test(NAME cli.generate_strategy_two COMMAND midigenesis generate --preset progressive_trance --form drop:4 --seed 7
    --strategy lead=contour_wave,bass=bass_octave --out "${MG_CLI_OUT}/strategy_two.mid")
set_tests_properties(cli.generate_strategy_two PROPERTIES PASS_REGULAR_EXPRESSION "track bass strategy=bass_octave notes=[1-9].*track lead strategy=contour_wave notes=[1-9]")
# MG-1546: --strategy ROLE=own picks the family's first strategy; other roles are refused; the default song is unchanged.
add_test(NAME cli.generate_strategy_own COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/generate_strategy_own" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/generate_strategy_own.cmake")
set_tests_properties(cli.generate_strategy_own PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "generate_strategy_own: OK")
# cli.generate_strategy_unknown_id/_unknown_role/_malformed: exact exit codes, tests/r6/end_user_paths/end_user_paths.cmake (MG-835).
# MG-129 campaign: clean -> interrupted after 2 of 4 jobs -> resume completes only the remaining 2
add_test(NAME cli.campaign_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${MG_CLI_OUT}/campaign")
add_test(NAME cli.campaign_interrupted COMMAND midigenesis campaign "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/campaign_small.json" --dir "${MG_CLI_OUT}/campaign" --max-jobs 2)
add_test(NAME cli.campaign_resume COMMAND midigenesis campaign --resume "${MG_CLI_OUT}/campaign")
# cli.campaign_resume_missing: exact exit code, tests/r6/end_user_paths/end_user_paths.cmake (MG-835).
set_tests_properties(cli.campaign_clean PROPERTIES FIXTURES_SETUP cli_campaign_clean)
set_tests_properties(cli.campaign_interrupted PROPERTIES FIXTURES_REQUIRED cli_campaign_clean FIXTURES_SETUP cli_campaign_partial
    PASS_REGULAR_EXPRESSION "campaign status=interrupted stop=max_jobs completed=2/4 ran=2 ")
set_tests_properties(cli.campaign_resume PROPERTIES FIXTURES_REQUIRED cli_campaign_partial
    PASS_REGULAR_EXPRESSION "campaign status=complete stop=complete completed=4/4 ran=2 resumed")
# MG-4138: a job's seed has no effect; version 1 names it (note on stderr and in the report), version 2 refuses it.
# Every failure is message(FATAL_ERROR), so it passes on its exit code and has no output pattern.
add_test(NAME cli.campaign_seed COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/campaign_seed" "-DREJECTED=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/campaign_rejected_job.json"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/campaign_seed.cmake")
set_tests_properties(cli.campaign_seed PROPERTIES TIMEOUT 900)

# MG-662 (R6-061) cli.r6_studio_core, cli.r6_studio_deterministic, cli.r6_studio_core_host_parity: mg_repo_check
# studio-cli, tests/repo_check/batches/mg-866-runs.cmake (MG-866).
# MG-883 (followups1206): repeated pinned (--seed and --clock) studio runs on one project and a pinned resumed song flow
# succeed with unique identifiers; first runs unchanged (cmake -P on midigenesis_ws).
if(TARGET midigenesis_ws)
    foreach(_t "cli.r6_studio_pinned_rerun|pinned_rerun" "cli.r6_song_create_resume_pinned|song_resume_pinned")
        string(REPLACE "|" ";" _t "${_t}")
        list(GET _t 0 _name)
        list(GET _t 1 _script)
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_${_script}"
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/pinned/${_script}.cmake")
        set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_name}: OK" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
# MG-4363 FR-011 (reader AA fault 4): Linux and macOS only (Windows reports a closed pipe as a write error already). A
# studio command writing into a closed pipe ends with exit 3 and its sentence, not by SIGPIPE. The script's exit code
# is the verdict (no pass pattern).
if(TARGET midigenesis_ws AND NOT WIN32)
    set(_mg4363_mcp "")
    if(TARGET midigenesis_ws_mcp)  # its client goes away while it is answered
        set(_mg4363_mcp "-DWS_MCP=$<TARGET_FILE:midigenesis_ws_mcp>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4363_closed_pipe")
    endif()
    add_test(NAME cli.mg4363.stdout_closed_pipe
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" ${_mg4363_mcp} -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/output/stdout_closed_pipe.cmake")
    set_tests_properties(cli.mg4363.stdout_closed_pipe PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-1631: compose --time-limit takes whole seconds 1..604800; 0 is a usage error before any folder is opened.
if(TARGET midigenesis_ws)
    add_test(NAME cli.ws_compose_time_limit_usage
        COMMAND midigenesis_ws compose "${CMAKE_CURRENT_BINARY_DIR}/mg1631_no_workspace" --time-limit 0)
    set_tests_properties(cli.ws_compose_time_limit_usage PROPERTIES
        PASS_REGULAR_EXPRESSION "--time-limit takes whole seconds from 1 to 604800; nothing was written" TIMEOUT 120
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-1637: reference --add needs every field and the base token; refused before any folder is opened.
if(TARGET midigenesis_ws)
    add_test(NAME cli.ws_reference_usage
        COMMAND midigenesis_ws reference "${CMAKE_CURRENT_BINARY_DIR}/mg1637_no_workspace" --add --reference R --licence L)
    set_tests_properties(cli.ws_reference_usage PROPERTIES
        PASS_REGULAR_EXPRESSION "--add needs --base, --reference, --licence, --declared-by, --url and --date" TIMEOUT 120
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-878 (followups1206): write commands refuse a folder without a workspace and leave it unchanged; every legacy
# import announces its migration (cmake -P on midigenesis_ws and midigenesis; judged by exit code and an OK line).
if(TARGET midigenesis_ws AND TARGET midigenesis)
    add_test(NAME cli.r6_compose_empty_folder
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_compose_empty_folder"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_paths/compose_empty_folder.cmake")
    # MG-1630 (CAP-0228 AC-1): a failed compose leaves no song database or lock file, and create works afterwards.
    add_test(NAME backlog.cap_0228.ac01_failed_compose_leaves_no_files
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cap0228_ac01_compose"
                "-DNAME=backlog.cap_0228.ac01_failed_compose_leaves_no_files"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_paths/compose_empty_folder.cmake")
    add_test(NAME cli.r6_migration_note
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMG=$<TARGET_FILE:midigenesis>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_migration_note"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_paths/migration_note.cmake")
    set_tests_properties(backlog.cap_0228.ac01_failed_compose_leaves_no_files PROPERTIES
        PASS_REGULAR_EXPRESSION "backlog\\.cap_0228\\.ac01_failed_compose_leaves_no_files: OK refusals=6")
    set_tests_properties(cli.r6_compose_empty_folder cli.r6_migration_note backlog.cap_0228.ac01_failed_compose_leaves_no_files PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# Group 2 of the big gate (MG-1630, MG-1787, MG-1832, MG-4054): one end-to-end run of the song folder commands through
# midigenesis_ws, with a compose stopped after 0.3 s and the song checked after the restart.
if(TARGET midigenesis_ws)
    add_test(NAME cli.group2_song_folder_e2e
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/group2_song_folder_e2e"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_paths/group2_song_folder_e2e.cmake")
    set_tests_properties(cli.group2_song_folder_e2e PROPERTIES PASS_REGULAR_EXPRESSION "group2_song_folder_e2e: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-5403: compose and export through midigenesis_ws; the first chord of section B keeps its length.
if(TARGET midigenesis_ws)
    add_test(NAME cli.compose_early_first_note
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/compose_early_first_note"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/compose_early_first_note.cmake")
    set_tests_properties(cli.compose_early_first_note PROPERTIES PASS_REGULAR_EXPRESSION "compose_early_first_note: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-5404: a patch that writes one bar again keeps the early first note of the next bar; the old rule by name still removes it.
add_test(NAME cli.patch_keeps_next_bar
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DPLAN=${PROJECT_SOURCE_DIR}/tests/fixtures/mgl/transaction/project.mgl"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/patch_keeps_next_bar" -P "${PROJECT_SOURCE_DIR}/tests/cli/patch_keeps_next_bar.cmake")
set_tests_properties(cli.patch_keeps_next_bar PROPERTIES PASS_REGULAR_EXPRESSION "patch_keeps_next_bar: OK" TIMEOUT 300
    ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
# Group 16 part A (MIDI import: MG-1606, MG-4264): the import of made-up MIDI files through midigenesis_ws, the visible
# warnings, and a compose of the imported song killed and the song checked after the restart.
if(TARGET midigenesis_ws)  # mg_core_tests is made later in tests/CMakeLists.txt; its file is read at generate time
    add_test(NAME cli.g16_midi_import_e2e
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWRITER=$<TARGET_FILE:mg_core_tests>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/g16_midi_import_e2e" -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_paths/midi_import_part_e2e.cmake")
    set_tests_properties(cli.g16_midi_import_e2e PROPERTIES PASS_REGULAR_EXPRESSION "midi_import_part_e2e: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    # MG-1607 US1: a zip archive is refused on the import with what to do; nothing is created or changed.
    add_test(NAME backlog.cap_0222.ac01_unsupported_zip_actionable
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWRITER=$<TARGET_FILE:mg_core_tests>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/g16_import_zip" -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_paths/import_zip_refused.cmake")
    set_tests_properties(backlog.cap_0222.ac01_unsupported_zip_actionable PROPERTIES PASS_REGULAR_EXPRESSION "import_zip_refused: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# Group 16 part B (generate and export: MG-2116, ...): generate through midigenesis, the visible answer, the written files
# against the bytes of before, and a generate killed while it writes over an earlier file.
if(TARGET midigenesis)
    add_test(NAME cli.g16_generate_export_e2e
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/g16_generate_export_e2e"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/generate_export_part_e2e.cmake")
    set_tests_properties(cli.g16_generate_export_e2e PROPERTIES PASS_REGULAR_EXPRESSION "generate_export_part_e2e: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3948: request words on the person's way (generate --read-back, compose --brief with a stored and a marked brief); the
# planted runs must fail.
if(TARGET midigenesis_ws AND TARGET midigenesis)
    foreach(_case whole_words brief_mark spoken_tempo)  # MG-4134: spoken_tempo
        foreach(_plant OFF ON)
            set(_name "cli.request_reading_${_case}")
            set(_pass "request_reading: OK")
            if(_plant)
                set(_name "${_name}_planted")
                set(_pass "request_reading: [0-9]+ failure")
            endif()
            add_test(NAME ${_name}
                COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/request_reading_${_plant}" -DCASE=${_case} -DPLANT=${_plant}
                        -P "${PROJECT_SOURCE_DIR}/tests/cli/request_reading.cmake")
            set_tests_properties(${_name} PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "${_pass}"
                ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
        endforeach()
    endforeach()
    # MG-4135: the genre field of a brief on the person's way (a brief file through compose, an unknown style, generate
    # --preset with a brief option); the planted run (today's list of ten) must fail.
    foreach(_plant OFF ON)
        set(_name "cli.brief_genre")
        set(_pass "brief_genre: OK")
        if(_plant)
            set(_name "cli.brief_genre_planted")
            set(_pass "brief_genre: [0-9]+ failure")
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/brief_genre_${_plant}" -DPLANT=${_plant}
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/brief_genre.cmake")
        set_tests_properties(${_name} PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
    # MG-4136: the offline plan follows a length given in the text (studio song create --until plan); the planted run (today's
    # fixed 20 bars) must fail.
    foreach(_plant OFF ON)
        set(_name "cli.plan_length")
        set(_pass "plan_length: OK")
        if(_plant)
            set(_name "cli.plan_length_planted")
            set(_pass "plan_length: [0-9]+ failure")
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/plan_length_${_plant}" -DPLANT=${_plant}
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/plan_length.cmake")
        set_tests_properties(${_name} PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
    # MG-1474: mgl compile --song-theme prints the phrase letters of the lead and writes other notes.
    add_test(NAME cli.mgl_song_theme COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mgl_song_theme"
        -P "${PROJECT_SOURCE_DIR}/tests/cli/mgl_song_theme_mg1474.cmake")
    set_tests_properties(cli.mgl_song_theme PROPERTIES PASS_REGULAR_EXPRESSION "mgl_song_theme: OK" TIMEOUT 120)
    # MG-4183: mgl validate and mgl compile name the part that DENSITY 0 silences; the MIDI bytes stay; the planted run fails.
    foreach(_plant OFF ON)
        set(_name "cli.setting_silences")
        set(_pass "setting_silences: OK")
        if(_plant)
            set(_name "cli.setting_silences_planted")
            set(_pass "setting_silences: [0-9]+ failure")
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/setting_silences_${_plant}" -DPLANT=${_plant}
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/setting_silences.cmake")
        set_tests_properties(${_name} PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
    # MG-4184: validate --value-ranges names the REGISTER moves and ends with the not-tried line; the bytes stay.
    foreach(_plant OFF ON)
        set(_name "cli.value_ranges_register")
        set(_pass "value_ranges_register: OK")
        if(_plant)
            set(_name "cli.value_ranges_register_planted")
            set(_pass "value_ranges_register: [0-9]+ failure")
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/value_ranges_register_${_plant}" -DPLANT=${_plant}
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/value_ranges_register.cmake")
        set_tests_properties(${_name} PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
# MG-2974 (additions to MG-332): the offline chain create..command with --json on the real midigenesis_ws, main
# unchanged until the explicit merge apply, two planted misuses (exit 2, exit 7); judged by exit code.
if(TARGET midigenesis_ws)
    add_test(NAME cli.ws.mg2974_offline_chain
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2974_offline_chain"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/ws_mg2974_offline_chain.cmake")
    set_tests_properties(cli.ws.mg2974_offline_chain PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-3700: compose on a song with a locked bar refuses with ws.service.locked naming the lock and the change, writes
# nothing; a lock-free song composes; a planted old message fails the check (cmake -P; judged by exit code).
if(TARGET midigenesis_ws)
    add_test(NAME cli.compose_locked
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/compose_locked" -P "${PROJECT_SOURCE_DIR}/tests/cli/compose_locked.cmake")
    set_tests_properties(cli.compose_locked PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-3034: an all-accepted compose carries no run timeline (output unchanged).
if(TARGET midigenesis_ws)
    add_test(NAME backlog.mg_3034.ac01_all_accepted_output_unchanged
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/compose_run_timeline" -P "${PROJECT_SOURCE_DIR}/tests/cli/compose_run_timeline.cmake")
    set_tests_properties(backlog.mg_3034.ac01_all_accepted_output_unchanged PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-879 (RP-178 F3-09): planted implausible SMF files give one named warning each through validate and import.
if(TARGET midigenesis_ws AND TARGET midigenesis)
    add_test(NAME cli.r6_smf_plausibility_warnings
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMG=$<TARGET_FILE:midigenesis>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_smf_plausibility"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/smf_plausibility/plausibility_warnings.cmake")
    set_tests_properties(cli.r6_smf_plausibility_warnings PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-2742 (extends MG-879): import warnings on render/analyze, a track without End Of Track and assumed defaults on
# midigenesis_ws import (planted files written by mg2742_import_warnings_check).
if(TARGET midigenesis_ws AND TARGET midigenesis)
    foreach(_mg_case ac01 ac02 ac03)
        add_test(NAME backlog.r8_469.${_mg_case}
            COMMAND ${CMAKE_COMMAND} -DCASE=${_mg_case} "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DMG=$<TARGET_FILE:midigenesis>"
                    "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2742_${_mg_case}"
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/mg2742/import_warnings.cmake")
        set_tests_properties(backlog.r8_469.${_mg_case} PROPERTIES TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
# MG-4163: the four MIDI checks on the user's way (validate and adherence --findings; files planted by midi_checks_seen_check).
if(TARGET midigenesis)
    add_test(NAME cli.midi_checks_seen
        COMMAND ${CMAKE_COMMAND} "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DMG=$<TARGET_FILE:midigenesis>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4163_midi_checks" -P "${PROJECT_SOURCE_DIR}/tests/cli/midi_checks_seen.cmake")
    set_tests_properties(cli.midi_checks_seen PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-4193: `midigenesis export` names every value it limits (four planted values) and keeps the bytes of a valid song.
if(TARGET midigenesis)
    add_test(NAME cli.midi_value_limits
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DSRC=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4193_value_limits" -P "${PROJECT_SOURCE_DIR}/tests/cli/midi_value_limits.cmake")
    set_tests_properties(cli.midi_value_limits PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-4193: every place that writes MIDI is listed with what it tells the person; a new one without the report is red (source text only).
add_test(NAME cli.midi_writers_report COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -P "${PROJECT_SOURCE_DIR}/tests/cli/midi_writers_report.cmake")
# MG-4125: `midigenesis analyze` on the guide's MPE example lists the pressure and MPE counts; a plain song has none.
if(TARGET midigenesis)
    add_test(NAME cli.analyze_expression
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DSRC=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4125_analyze_expression" -P "${PROJECT_SOURCE_DIR}/tests/cli/analyze_expression.cmake")
    set_tests_properties(cli.analyze_expression PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "analyze_expression: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-729: the operator wrapper end to end (runner self-test E93 on the planted root through op plan and op run,
# `studio info` through midigenesis_ws, the session verbs and tampered copies); cmake -P, offline.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND Python3_EXECUTABLE)
    add_test(NAME cli.r6_operator_wrapper_smoke
        COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_operator_wrapper_smoke"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/operator/wrapper/wrapper_smoke.cmake")
    set_tests_properties(cli.r6_operator_wrapper_smoke PROPERTIES PASS_REGULAR_EXPRESSION "r6_operator_wrapper_smoke: OK"
        TIMEOUT 600 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-760: `--engine-mode default|boundary-aware` on `mgl compile` and `studio reproduce` (cmake -P; exit code).
if(TARGET midigenesis AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_engine_mode_flag
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DSONG=${PROJECT_SOURCE_DIR}/tests/r6/boundary_melody/songs/two_sections.mgl"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_engine_mode_flag"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/boundary_melody/engine_mode_flag.cmake")
    set_tests_properties(cli.r6_engine_mode_flag PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-1539: `--follow-chords` on `mgl compile` (cmake -P; exit code). Written and compiled, not run.
if(TARGET midigenesis)
    add_test(NAME cli.mgl_follow_chords_flag
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>"
                "-DSONG=${PROJECT_SOURCE_DIR}/tests/r6/boundary_melody/songs/two_sections.mgl"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mgl_follow_chords_flag"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/follow_chords_flag.cmake")
    set_tests_properties(cli.mgl_follow_chords_flag PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mgl_follow_chords_flag: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-766: the same `--engine-mode boundary-aware` selects the transition step (compile and reproduce; cmake -P).
if(TARGET midigenesis AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_engine_mode_transition
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DSONG=${PROJECT_SOURCE_DIR}/tests/r6/boundary_transitions/songs/pickup_lead.mgl"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_engine_mode_transition"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/boundary_transitions/engine_mode_transition.cmake")
    set_tests_properties(cli.r6_engine_mode_transition PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-897 (E44): `--engine-family declared|primary|alternate|contrast` on `studio validity matrix` and `studio reproduce`
# (midigenesis_ws and midigenesis_studio_core; cmake -P; development song only).
if(TARGET midigenesis AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_engine_family
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DSONG=${PROJECT_SOURCE_DIR}/tests/r6/boundary_melody/songs/theme_lead.mgl" "-DMG=$<TARGET_FILE:midigenesis>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_engine_family"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/engine_family/engine_family_cli.cmake")
    set_tests_properties(cli.r6_engine_family PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "r6_engine_family_cli: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-898..MG-903 (the platform plan G7a, G7b): `studio stats` commands on both studio hosts against committed real captures, with the
# key-presence check of equivalence-checklist condition 9 (cmake -P; development and synthetic data only). Chore C48-2:
# mg_core_tests names the math runtime, so a runtime pin set's captures are used on the runtime they were recorded on.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_r7 IN ITEMS describe paired proportion association adjust bootstrap power multiverse validate)
        add_test(NAME cli.r7_stats_${_r7}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" -DGROUP=${_r7}
                    "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_stats_${_r7}" -P "${PROJECT_SOURCE_DIR}/tests/r6/stats/r7/stats_cli.cmake")
        set_tests_properties(cli.r7_stats_${_r7} PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "r7_stats_cli ${_r7}: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
# MG-1877 (AC-4) cli.compare_states_n: `studio stats association` auc and cliff state n_high and n_low beside the
# estimate on both studio hosts; a planted result without n is caught (cmake -P; synthetic sets only).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.compare_states_n
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/compare_states_n" -P "${PROJECT_SOURCE_DIR}/tests/r6/stats/compare_states_n.cmake")
    set_tests_properties(cli.compare_states_n PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "compare_states_n: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-667: `studio analyze seeds` on both studio hosts (byte-identical golden, negative cases) and the legacy
# `midigenesis analyze --all` output unchanged against goldens captured before the registry report engine (cmake -P).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.r6_studio_analyze_seeds
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DLEGACY=$<TARGET_FILE:midigenesis>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DGOLDEN_DIR=${MG_FIXTURE_DIR}/r6_registry_report"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_analyze_seeds" "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake")
    set_tests_properties(cli.r6_studio_analyze_seeds PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_analyze_seeds: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2309: `studio analyze seeds --compare` through midigenesis_ws (cmake -P, offline): pair counts, means checked by
# seed_plan_distance_check (mode file), the rest of the answer unchanged, refusals before any song is made.
if(TARGET midigenesis_ws)
    add_test(NAME backlog.r8_036.ac01_cli
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_036_ac01_cli"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/analyze_seeds/seed_plan_distance.cmake")
    set_tests_properties(backlog.r8_036.ac01_cli PROPERTIES PASS_REGULAR_EXPRESSION "seed_plan_distance ac01_cli: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2630 (extends MG-667): studio analyze seeds-compare and studio analyze leaps through both hosts (cmake -P, offline).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mg2630 IN ITEMS seeds_compare leaps)
        set(_mg2630_dir analyze_seeds)
        if(_mg2630 STREQUAL "leaps")
            set(_mg2630_dir analyze_leaps)
        endif()
        add_test(NAME cli.r8_357_analyze_${_mg2630}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                    "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_357_analyze_${_mg2630}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/${_mg2630_dir}/r8_357_analyze_${_mg2630}.cmake")
        set_tests_properties(cli.r8_357_analyze_${_mg2630} PROPERTIES PASS_REGULAR_EXPRESSION "r8_357_analyze_${_mg2630}: OK" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-1282: a deep-path archive export works or is refused up front with ws.archive.path_too_long, never midway
# (cmake -P, offline): short, deep export folder with short TEMP, both deep, and a depth sweep across the limit.
if(TARGET midigenesis_ws)
    add_test(NAME cli.archive_deep_path
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/adp" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/archive_deep_path.cmake")
    set_tests_properties(cli.archive_deep_path PROPERTIES PASS_REGULAR_EXPRESSION "archive_deep_path: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-4036: the workspace MCP host serves a song imported from a MIDI file only with --send-rights-confirmed; the
# person's own song starts as before (cmake -P, offline).
if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp)
    add_test(NAME cli.ws_mcp_send_rights
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMCP=$<TARGET_FILE:midigenesis_ws_mcp>"
                "-DMID=${MG_FIXTURE_DIR}/r7/form_score/synthetic-1.mid" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/wmsr"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/ws_mcp_send_rights.cmake")
    set_tests_properties(cli.ws_mcp_send_rights PROPERTIES PASS_REGULAR_EXPRESSION "ws_mcp_send_rights: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4856: the commands and the workspace MCP host never make a song in a folder they were asked to open (cmake -P, offline).
if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp AND TARGET midigenesis_studio_core)
    add_test(NAME cli.mg4856_opening_is_safe
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMCP=$<TARGET_FILE:midigenesis_ws_mcp>"
                "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4856"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mg4856_opening_is_safe.cmake")
    set_tests_properties(cli.mg4856_opening_is_safe PROPERTIES PASS_REGULAR_EXPRESSION "mg4856_opening_is_safe: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4036 (reader gap 2): the MCP host checks the heads before every request; an import committed while it runs refuses
# the next request (the test holds the song open for writing, as the window does).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_workspace_qt AND TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp)
    mg_test_program(mg_qt_tests ws_mcp_send_rights_live "${CMAKE_CURRENT_SOURCE_DIR}/cli/ws_mcp_send_rights_live.cpp")
    target_link_libraries(ws_mcp_send_rights_live PRIVATE mg_workspace_qt mg_core Qt6::Core Qt6::Sql)
    mg_apply_flags(ws_mcp_send_rights_live)
    add_test(NAME cli.ws_mcp_send_rights_live COMMAND mg_qt_tests ws_mcp_send_rights_live "$<TARGET_FILE:midigenesis_ws>"
             "$<TARGET_FILE:midigenesis_ws_mcp>" "${MG_FIXTURE_DIR}/r7/form_score/synthetic-1.mid" "${CMAKE_CURRENT_BINARY_DIR}/wmsrl")
    # MG-3591 SC-003: the 32-lane song through the workspace server (edit, merge, new start) and out again.
    add_test(NAME cli.ws_mcp_lanes COMMAND mg_qt_tests ws_mcp_send_rights_live "$<TARGET_FILE:midigenesis_ws>"
             "$<TARGET_FILE:midigenesis_ws_mcp>" "$<TARGET_FILE:mg_core_tests>" "${CMAKE_CURRENT_BINARY_DIR}/wmlanes" lanes)
    set_tests_properties(cli.ws_mcp_lanes PROPERTIES PASS_REGULAR_EXPRESSION "ws_mcp_lanes: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_tests_properties(cli.ws_mcp_send_rights_live PROPERTIES PASS_REGULAR_EXPRESSION "ws_mcp_send_rights_live: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3851: `midigenesis_ws export --compact` writes DEFLATE entries that an independent reader (CMake's) extracts with
# the manifest's SHA-256; the archive restores; --compact with another format is a usage error.
if(TARGET midigenesis_ws)
    add_test(NAME cli.ws_export_compact
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/wsec"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/ws_export_compact.cmake")
    set_tests_properties(cli.ws_export_compact PROPERTIES PASS_REGULAR_EXPRESSION "ws_export_compact: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-1787: `midigenesis_ws export --format F` refuses a file name that does not end with F's extension (17 cases, exit 2,
# nothing written); matching names write; planted cli-ws-export-output is caught by the verdict.
if(TARGET midigenesis_ws)
    add_test(NAME backlog.cap_0300.ac01_refuse_export_format_not_matching_fi
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/wsextguard"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/ws_export_extension_guard.cmake")
    set_tests_properties(backlog.cap_0300.ac01_refuse_export_format_not_matching_fi PROPERTIES
        PASS_REGULAR_EXPRESSION "ws_export_extension_guard: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-720: `studio lab` research commands through the real executables (cmake -P, offline): arms, replay,
# generate byte equality, critic ablation, critique loop, QD, retry (commands); planting, detection, ranking.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.r6_studio_lab_commands
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DLEGACY=$<TARGET_FILE:midigenesis>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_lab_commands"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/r6_studio_lab_commands.cmake")
    add_test(NAME cli.r6_studio_lab_plant_detect_rank
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_lab_plant_detect_rank"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/r6_studio_lab_plant_detect_rank.cmake")
    set_tests_properties(cli.r6_studio_lab_commands PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_studio_lab_commands: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-889: lab arm --key-report (P001 seed 2026, A0-A2; declared key, notes-only estimate, histogram).
    add_test(NAME cli.r6_lab_arm_key_report
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_lab_arm_key_report"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/r6_lab_arm_key_report.cmake")
    set_tests_properties(cli.r6_lab_arm_key_report PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_lab_arm_key_report: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    # MG-1108 (FB-028): P001 seed 2026, arms A1 and A2 realised through MGL keep D minor (F# below 1%, notes-only D minor).
    add_test(NAME cli.r6_lab_arm_minor_mode
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_lab_arm_minor_mode"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/r6_lab_arm_minor_mode.cmake")
    set_tests_properties(cli.r6_lab_arm_minor_mode PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_lab_arm_minor_mode: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    # MG-2830: the P001 key report names its denominator and pitched instruments; joined fixture and F# bound.
    add_test(NAME cli.mg2830_p001_fsharp_joined
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2830_p001_fsharp_joined"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/mg2830_p001_fsharp_joined.cmake")
    set_tests_properties(cli.mg2830_p001_fsharp_joined PROPERTIES PASS_REGULAR_EXPRESSION "cli.mg2830_p001_fsharp_joined: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    set_tests_properties(cli.r6_studio_lab_plant_detect_rank PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_studio_lab_plant_detect_rank: OK"
        TIMEOUT 900 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # Chore C57: the three E32 (MG-792) routes in its registered argv forms: lab plant copy types, album add-track
    # --song, auto album --guard on|off.
    add_test(NAME cli.r6_studio_c57_e32_routes
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_c57_e32_routes"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/r6_studio_c57_e32_routes.cmake")
    set_tests_properties(cli.r6_studio_c57_e32_routes PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_studio_c57_e32_routes: OK"
        TIMEOUT 900 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    # Chore C28: lab rank pools (plan x seed list, listed files at their own seeds, compile failures excluded, ties to
    # the lowest seed, attribute files never read) on development and planted pools only.
    add_test(NAME cli.r6_studio_lab_rank_pools
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_lab_rank_pools"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/r6_studio_lab_rank_pools.cmake")
    set_tests_properties(cli.r6_studio_lab_rank_pools PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_studio_lab_rank_pools: OK"
        TIMEOUT 900 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    # MG-1551 (CAP-0187): lab rank discloses a genre weight profile and marks reversed pairs; an a1 refine reports the
    # notes it changed and offers to regenerate when none changed.
    foreach(_mg1551 "profile;ac01_weight_profile_named_and_shown" "reversals;ac04_rank_reversals_marked"
                    "refine;ac05_zero_change_refine_reported")
        list(GET _mg1551 0 _mode)
        list(GET _mg1551 1 _name)
        add_test(NAME backlog.cap_0187.${_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}" "-DMODE=${_mode}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg1551_${_mode}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/mg1551_lab_present.cmake")
        set_tests_properties(backlog.cap_0187.${_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg1551_lab_present ${_mode}: OK"
            TIMEOUT 900 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
# MG-747: `studio critique check` through midigenesis_ws (cmake -P, offline): outcomes, golden, JSON input,
# song mode, error exits, byte identity and one `studio run --script` line.
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_critique_check
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_critique_check"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/critique/check/r6_critique_check.cmake")
    set_tests_properties(cli.r6_critique_check PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_critique_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2705: the sources, citations and rates of the critique check through midigenesis_ws; the exit code is the result.
    add_test(NAME cli.studio_critique_sources
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/critique_sources"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/critique/check/critique_sources.cmake")
    set_tests_properties(cli.studio_critique_sources PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-748: `studio critique counterfactual` (cmake -P, offline): scored and incomplete outcomes, frozen
    # mapping hash, byte-identical stdout, usage exits 2, changed mapping exit 5, missing mapping file exit 3.
    add_test(NAME cli.r6_critique_counterfactual
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_critique_counterfactual"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/critique/counterfactual/r6_critique_counterfactual.cmake")
    set_tests_properties(cli.r6_critique_counterfactual PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_critique_counterfactual: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-749: `studio critique consistency` (cmake -P, offline): measured outcome, byte-identical `result`, usage exits 2.
    add_test(NAME cli.r6_critique_consistency
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_critique_consistency"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/critique/consistency/r6_critique_consistency.cmake")
    set_tests_properties(cli.r6_critique_consistency PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_critique_consistency: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-756: the six seam metric ids in `midigenesis analyze --all` (with the per-boundary `seams` object) and in
# `studio analyze seeds`; no new command (cmake -P, offline).
if(TARGET midigenesis_ws AND TARGET midigenesis)
    add_test(NAME cli.r6_seam_metrics_in_analyze
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DLEGACY=$<TARGET_FILE:midigenesis>"
                "-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-03.mgl" "-DBOUNDARIES=5"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_seam_cli"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/seams/seam_cli.cmake")
    set_tests_properties(cli.r6_seam_metrics_in_analyze PROPERTIES PASS_REGULAR_EXPRESSION "r6_seam_metrics_in_analyze: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-891: the seams block of `studio analyze --all` equals legacy `midigenesis analyze --all` on the 24 plan item 004 songs in
# default mode (cmake -P, offline; research condition 4).
if(TARGET midigenesis_ws AND TARGET midigenesis)
    add_test(NAME cli.r6_studio_analyze_seams_block
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DLEGACY=$<TARGET_FILE:midigenesis>"
                "-DSONGS=${MG_FIXTURE_DIR}/r6/main/songs" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_seams_block"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/seams/studio_seams_block.cmake")
    set_tests_properties(cli.r6_studio_analyze_seams_block PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_analyze_seams_block: OK"
        TIMEOUT 900 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-891: --engine-mode, --humanize off and --groove 0 on studio snapshot and analyze, on a hand-built plan only
# (cmake -P, offline; research condition 5).
if(TARGET midigenesis_ws AND TARGET midigenesis)
    add_test(NAME cli.r6_studio_analyze_engine_mode
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DLEGACY=$<TARGET_FILE:midigenesis>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_engine_mode"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/seams/studio_engine_mode.cmake")
    set_tests_properties(cli.r6_studio_analyze_engine_mode PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_analyze_engine_mode: OK"
        TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-757: studio theory check|key|export-notes equal the product library (cmake -P, offline).
if(TARGET midigenesis_ws)
    foreach(_mg757 check key export)
        if(_mg757 STREQUAL "export")
            set(_mg757_name cli.r6_theory_export_notes)
            set(_mg757_pass "r6_theory_export_notes: OK")
        else()
            set(_mg757_name cli.r6_theory_${_mg757})
            set(_mg757_pass "r6_theory_${_mg757}: OK")
        endif()
        add_test(NAME ${_mg757_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DRUNNER=$<TARGET_FILE:mg_core_tests>"
                    "-DSONG_DIR=${MG_FIXTURE_DIR}/r6/main/songs" "-DGOLDENS=${PROJECT_SOURCE_DIR}/tests/r6/theory/cli/goldens"
                    "-DFIXTURES=${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures/dev"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_theory_${_mg757}"
                    -P "${PROJECT_SOURCE_DIR}/tests/r6/theory/cli/theory_${_mg757}_cli.cmake")
        set_tests_properties(${_mg757_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg757_pass}" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2994: `studio theory check --report` (named, versioned, located findings; one line per rule; planted reports).
    foreach(_mg2994 "ac01_report_named_located;report;theory_report: OK report" "ac01_planted;planted;theory_report: OK planted \\(6 rejected\\)")
        list(GET _mg2994 0 _mg2994_name)
        list(GET _mg2994 1 _mg2994_mode)
        list(GET _mg2994 2 _mg2994_pass)
        add_test(NAME backlog.mg_2994.${_mg2994_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl"
                    "-DFIXTURES=${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures/dev" "-DMODE=${_mg2994_mode}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/theory_report_${_mg2994_mode}"
                    -P "${PROJECT_SOURCE_DIR}/tests/r6/theory/cli/theory_report_cli.cmake")
        set_tests_properties(backlog.mg_2994.${_mg2994_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg2994_pass}" TIMEOUT 300 RUN_SERIAL TRUE
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-2710: the cadence options of theory check (--cadence-definitions, --preprocessing, --voice-separation, --audition).
    add_test(NAME backlog.r8_437.ac01
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DRUNNER=$<TARGET_FILE:mg_core_tests>"
                "-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl" "-DPLAYED=${MG_FIXTURE_DIR}/r6/main/songs/main-06.mgl"
                "-DGOLDENS=${PROJECT_SOURCE_DIR}/tests/r6/theory/cli/goldens" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2710" -P "${PROJECT_SOURCE_DIR}/tests/r6/theory/cli/theory_mg2710_cli.cmake")
    set_tests_properties(backlog.r8_437.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "theory_mg2710_cli: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2700: the details view, and one good and one refused call per theory command. MG-2696: the key of bars and sections.
    foreach(_mg2700 details commands key_phrase)
        add_test(NAME cli.studio_theory_${_mg2700}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl"
                    -P "${PROJECT_SOURCE_DIR}/tests/r6/theory/cli/theory_${_mg2700}_cli.cmake")
        set_tests_properties(cli.studio_theory_${_mg2700} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# the platform plan G5a (MG-924..MG-926): studio theory fixtures generate|check|write-manifest|check-definitions.
include("${PROJECT_SOURCE_DIR}/tests/theory/fixtures/cli_tests.cmake")
if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp)
    add_test(NAME cli.r6_ws_starts_without_qt_path
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWS_MCP=$<TARGET_FILE:midigenesis_ws_mcp>"
                "-DDEPLOYED=${MG_WS_QT_DEPLOY}" "-DQT_BIN=${MG_QT_BIN_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_qt_path_project"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/core/qt_path_test.cmake")
    set_tests_properties(cli.r6_ws_starts_without_qt_path PROPERTIES PASS_REGULAR_EXPRESSION "qt_path: OK")
    # MG-4283: the help of both workspace programs against what they do: the network, exit 9 and the song tools offered.
    add_test(NAME cli.mg4283.ws_help
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWS_MCP=$<TARGET_FILE:midigenesis_ws_mcp>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/ws_usage_truth" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/ws_usage_truth.cmake")
    set_tests_properties(cli.mg4283.ws_help PROPERTIES PASS_REGULAR_EXPRESSION "ws_usage_truth: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-668: `studio adherence` on both studio hosts (golden reports for the baseline and planted cases, negative
# cases, no legacy alias).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.r6_studio_adherence
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DLEGACY=$<TARGET_FILE:midigenesis>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DGOLDEN_DIR=${MG_FIXTURE_DIR}/r6_adherence"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_adherence"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/adherence/r6_studio_adherence.cmake")
    set_tests_properties(cli.r6_studio_adherence PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_adherence: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-691: `studio analyze --all|metrics|export|album` through midigenesis_ws on a temporary project directory and
# midigenesis_studio_core on the same MGL file (registry-wide metric list, null unknowns, seeds, all export formats with
# manifests, album check and export; transcript r6_studio_analyze_transcript.txt in the work folder).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_studio_analyze
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_analyze"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/album_export/r6_studio_analyze.cmake")
    set_tests_properties(cli.r6_studio_analyze PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_analyze: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2664: exact metric ids, audio confinement, key flow and energy values, read-only exports (planted faults).
    add_test(NAME cli.album_export_contracts
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_export_contracts"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/album_export/album_export_contracts.cmake")
    set_tests_properties(cli.album_export_contracts PROPERTIES PASS_REGULAR_EXPRESSION "album_export_contracts: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2985: a changed bible key changes the planned controls of exactly the tracks it targets (planted lists rejected).
    add_test(NAME cli.album_bible_track_controls
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_bible_track_controls"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/album_export/album_bible_track_controls.cmake")
    set_tests_properties(cli.album_bible_track_controls PROPERTIES PASS_REGULAR_EXPRESSION "album_bible_track_controls: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-895: `studio analyze --composite [--weights NAME]` equals legacy `midigenesis analyze` composite on both studio hosts
# (generated preset song, compiled reference plan, explicit weights); report unchanged without the option; refusals.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.r6_studio_analyze_composite
        COMMAND ${CMAKE_COMMAND} "-DLEGACY=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_analyze_composite" "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/album_export/r6_studio_analyze_composite.cmake")
    set_tests_properties(cli.r6_studio_analyze_composite PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_analyze_composite: OK"
        TIMEOUT 900 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-893: `studio export --format package --originality-screen` (the studio window's bundle options) through
# midigenesis_studio_core on a fixture song; usage error for other formats; dry run writes nothing.
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_studio_export_originality
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_export_originality"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/export/r6_studio_export_originality.cmake")
    set_tests_properties(cli.r6_studio_export_originality PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_export_originality: OK"
        TIMEOUT 600 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# MG-1225: `studio export --ai-provenance` (opt-in AI provenance mark; never on a song with no model-written version).
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_export_ai_provenance
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_export_ai_provenance"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/export/studio_export_ai_provenance.cmake")
    set_tests_properties(cli.studio_export_ai_provenance PROPERTIES PASS_REGULAR_EXPRESSION "studio_export_ai_provenance: OK"
        TIMEOUT 600 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# MG-2120 backlog.cap_0503.*: the licence mark, the losses and the notices of a MIDI export, read back with the
# independent SMF reader.
if(TARGET midigenesis_studio_core)
    foreach(_mg2120 IN ITEMS "ac01|mark_ai_involvement_exported_file" "ac02|show_losse_midi_export"
                             "ac03|show_midi_carrie_no_timbre" "ac04|show_polymeter_known_limit")
        string(REPLACE "|" ";" _mg2120 "${_mg2120}")
        list(GET _mg2120 0 _part)
        list(GET _mg2120 1 _slug)
        add_test(NAME backlog.cap_0503.${_part}_${_slug}
            COMMAND ${CMAKE_COMMAND} -DPART=${_part} "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                    "-DCLI=$<TARGET_FILE:midigenesis>" "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                    "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_marks_${_part}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/export/export_marks.cmake")
        set_tests_properties(backlog.cap_0503.${_part}_${_slug} PROPERTIES PASS_REGULAR_EXPRESSION "export_marks ${_part}: OK"
            TIMEOUT 900 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()

# MG-1942: one song as MusicXML and as MIDI has one score fingerprint; no claim of editable interchange.
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.fingerprint_xml_midi
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DSONG=${MG_FIXTURE_DIR}/mgl/genres/pop.mgl"
                "-DOTHER=${MG_FIXTURE_DIR}/mgl/genres/rock.mgl" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/fingerprint_xml_midi"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/export/fingerprint_xml_midi.cmake")
    set_tests_properties(cli.fingerprint_xml_midi PROPERTIES TIMEOUT 600
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# MG-2246: `studio export --format production`, the same folder as `midi-export`.
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_export_production
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DCLI=$<TARGET_FILE:midigenesis>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_export_production"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/export/studio_export_production.cmake")
    set_tests_properties(cli.studio_export_production PROPERTIES PASS_REGULAR_EXPRESSION "studio_export_production: OK"
        TIMEOUT 600 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# MG-1517 (carried MG-1786 AC-2): the studio's guided export of the production items equals `midi-export`, files and report.
add_test(NAME backlog.cap_0172.ac01_studio_export_production_midi
    COMMAND ${CMAKE_COMMAND} "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DCLI=$<TARGET_FILE:midigenesis>" "-DORACLE=$<TARGET_FILE:mg_oracle_smf>"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_studio_production"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/export_studio_production.cmake")
set_tests_properties(backlog.cap_0172.ac01_studio_export_production_midi PROPERTIES PASS_REGULAR_EXPRESSION "export_studio_production: OK"
    TIMEOUT 300)

# MG-1786: the headless production export of an older revision equals the studio window's (the shared default), file for
# file; a test-only planted fault that drops the tempo map track must be caught.
if(TARGET midigenesis_ws)
    add_test(NAME backlog.cap_0299.ac02_cli_production_midi_equals_studio
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DORACLE=$<TARGET_FILE:mg_oracle_smf>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_cli_production_revision"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/export_cli_production_revision.cmake")
    set_tests_properties(backlog.cap_0299.ac02_cli_production_midi_equals_studio PROPERTIES PASS_REGULAR_EXPRESSION "export_cli_production_revision: OK"
        TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-2112: the production export keeps locked tracks unchanged or refuses naming the track (ac01), and ends a pitch bend
# lane at centre in the song file and stem, read back by the independent reader and the product import (ac03).
foreach(_mg_case locked:ac01_export_locked_track_unchanged_refuse bend:ac03_export_pitch_bend_centre_exactly)
    string(REPLACE ":" ";" _mg_parts "${_mg_case}")
    list(GET _mg_parts 0 _mg_mode)
    list(GET _mg_parts 1 _mg_name)
    add_test(NAME backlog.cap_0497.${_mg_name}
        COMMAND ${CMAKE_COMMAND} -DMODE=${_mg_mode} "-DCLI=$<TARGET_FILE:midigenesis>" "-DTOOL=$<TARGET_FILE:mg_core_tests>"
                "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_locked_bend_${_mg_mode}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/export_locked_bend.cmake")
    set_tests_properties(backlog.cap_0497.${_mg_name} PROPERTIES PASS_REGULAR_EXPRESSION "export_locked_bend: OK" TIMEOUT 300)
endforeach()

# MG-1524: `export --dir --text-notation` writes score.abc (read back by the product's ABC reader) and score.ly (structure
# checked, engraved when LilyPond is installed); without the option the bundle keeps its bytes; refusals write nothing.
find_program(MG_LILYPOND lilypond)
set(_mg_lilypond_arg "")
if(MG_LILYPOND)
    set(_mg_lilypond_arg "-DLILYPOND=${MG_LILYPOND}")
endif()
add_test(NAME backlog.cap_0173.ac03_export_lilypond_and_abc
    COMMAND ${CMAKE_COMMAND} "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DCLI=$<TARGET_FILE:midigenesis>" ${_mg_lilypond_arg}
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_text_notation"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/export_text_notation.cmake")
set_tests_properties(backlog.cap_0173.ac03_export_lilypond_and_abc PROPERTIES PASS_REGULAR_EXPRESSION "export_text_notation: OK"
    TIMEOUT 300)

# MG-759: `studio album relations --json` on scratch projects (default plan, --plan FILE valid/invalid/missing,
# a stored plan, a one-track album). The script fails with FATAL_ERROR on any failed check (exit code is the verdict).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_album_relations
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DPLANS=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_relations/albums"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_album_relations"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_relations/cli_relations.cmake")
    set_tests_properties(cli.r6_album_relations PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-750: offered fixes on `mgl validate --json`, `--lint --json`, MCP mgl.validate (stdio) and `studio plan lint`
# (one serialiser), and the pre-MG-750 goldens of plans without a fixable diagnostic stay byte-identical. The script fails
# with FATAL_ERROR on any failed check (exit code is the verdict); studio surface skipped when midigenesis_ws is absent.
if(TARGET midigenesis AND TARGET midigenesis_mcp)
    set(_fixit_ws "")
    if(TARGET midigenesis_ws)
        set(_fixit_ws "$<TARGET_FILE:midigenesis_ws>")
    endif()
    add_test(NAME cli.r6_mgl_validate_fix_json
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DMCP=$<TARGET_FILE:midigenesis_mcp>" "-DWS=${_fixit_ws}"
                "-DGOLDEN=${PROJECT_SOURCE_DIR}/tests/r6/mgl/fixits/golden" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_mgl_validate_fix_json"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/mgl/fixits/validate_fix_json.cmake")
    set_tests_properties(cli.r6_mgl_validate_fix_json PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-751: agent-facing `studio mgl grammar|diagnostics|fuzz|roundtrip|validate|repair` and the MCP tool
# mgl.grammar. Each script fails with FATAL_ERROR on any failed check (the exit code is the verdict; no pass regex).
if(TARGET midigenesis_ws AND TARGET midigenesis)
    set(_mgl751 "${PROJECT_SOURCE_DIR}/tests/r6/mgl/cli")
    add_test(NAME cli.r6_mgl_grammar
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_mgl_grammar" -P "${_mgl751}/mgl_grammar.cmake")
    add_test(NAME cli.r6_mgl_diagnostics_explain
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_mgl_diagnostics_explain" -P "${_mgl751}/mgl_diagnostics.cmake")
    add_test(NAME cli.r6_mgl_fuzz_modes
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMG=$<TARGET_FILE:midigenesis>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DFIXITS=${PROJECT_SOURCE_DIR}/tests/r6/mgl/fixits" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_mgl_fuzz_modes"
                -P "${_mgl751}/mgl_fuzz_modes.cmake")
    add_test(NAME cli.r6_mgl_repair_offline
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DFIXITS=${PROJECT_SOURCE_DIR}/tests/r6/mgl/fixits" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_mgl_repair_offline"
                -P "${_mgl751}/mgl_repair.cmake")
    add_test(NAME cli.studio_mgl_repair_counterexamples  # MG-2708
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis_ws>" "-DPLAN=${MG_FIXTURE_DIR}/mgl/cli/fix_preview.mgl"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mgl_repair_counterexamples" -P "${PROJECT_SOURCE_DIR}/tests/mgl/repair_counterexamples_cli.cmake")
    set_tests_properties(cli.r6_mgl_grammar cli.r6_mgl_diagnostics_explain cli.r6_mgl_fuzz_modes cli.r6_mgl_repair_offline
                         cli.studio_mgl_repair_counterexamples
        PROPERTIES TIMEOUT 600 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
if(TARGET midigenesis_mcp)
    add_test(NAME mcp.r6_mgl_grammar_tool
        COMMAND ${CMAKE_COMMAND} "-DMCP=$<TARGET_FILE:midigenesis_mcp>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_mgl_grammar_tool" -P "${PROJECT_SOURCE_DIR}/tests/r6/mgl/cli/mcp_grammar_tool.cmake")
    set_tests_properties(mcp.r6_mgl_grammar_tool PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-669: `studio screen` on both studio hosts (golden report, hit/clear/threshold, negative cases, no legacy
# alias).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.r6_studio_screen
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DLEGACY=$<TARGET_FILE:midigenesis>" "-DFIXTURES=${MG_FIXTURE_DIR}/r6_screen"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_screen"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/screen/r6_studio_screen.cmake")
    set_tests_properties(cli.r6_studio_screen PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_screen: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-2304 AC-1/AC-3: plan diff --melody-metrics and screen --tracks/--features through the real executable.
if(TARGET midigenesis_ws)
    add_test(NAME backlog.r8_031.ac01
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}/mg2304"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2304_plan_diff" -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/mg2304/mg2304_plan_diff.cmake")
    add_test(NAME backlog.r8_031.ac03
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}/mg2304"
                "-DGOLDEN=${MG_FIXTURE_DIR}/mg2304/golden_all_voice.json"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2304_screen" -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/mg2304/mg2304_screen.cmake")
    set_tests_properties(backlog.r8_031.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2304_plan_diff: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_tests_properties(backlog.r8_031.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "mg2304_screen: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1241..MG-1245: screen modes through the real executable, one case per feature.
if(TARGET midigenesis_ws)
    foreach(_case all_voice weighted shared_run passage qd_reference default_report reference_set bundle)
        add_test(NAME cli.screen_${_case}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}/screen_modes"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/screen_${_case}" -DCASE=${_case}
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/screen/screen_modes.cmake")
        set_tests_properties(cli.screen_${_case} PROPERTIES PASS_REGULAR_EXPRESSION "screen_modes ${_case}: OK" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()

# MG-677: `studio audit export` through the Qt-free host midigenesis_studio_core on an audit recorded in
# process from mock calls (planted transcript content, fixed latencies): golden export, byte-identical reruns, no
# content, exit codes 2/3/4/7 and the dry run. Offline, 0 USD.
if(TARGET midigenesis_studio_core)
    mg_test_program(mg_core_tests r6_audit_export_check ${PROJECT_SOURCE_DIR}/tests/ai/audit/r6_audit_export_check.cpp)
    target_link_libraries(r6_audit_export_check PRIVATE mg_core)
    mg_apply_flags(r6_audit_export_check)
    add_dependencies(r6_audit_export_check midigenesis_studio_core)
    add_test(NAME cli.r6_audit_export COMMAND mg_core_tests r6_audit_export_check $<TARGET_FILE:midigenesis_studio_core>
             "${PROJECT_SOURCE_DIR}/tests/ai/audit/export.golden.jsonl" "${CMAKE_CURRENT_BINARY_DIR}/r6_audit_export")
    set_tests_properties(cli.r6_audit_export PROPERTIES PASS_REGULAR_EXPRESSION "r6_audit_export_check: OK" TIMEOUT 300)
    # MG-3080: the shipped host's cost block equals the answer key; bad reservations exit 2 and write nothing.
    add_test(NAME backlog.rr19_0014.ac01_host COMMAND mg_core_tests mg3080_audit_cost_check host $<TARGET_FILE:midigenesis_studio_core>
             "${CMAKE_CURRENT_BINARY_DIR}/rr19_0014_host")
    set_tests_properties(backlog.rr19_0014.ac01_host PROPERTIES PASS_REGULAR_EXPRESSION "mg3080_audit_cost_check host: OK" TIMEOUT 300)
    # MG-1338 (CAP-0052 AC-5, extends MG-677): unknown costs appear as upper bounds in the shipped host's export; MG-3080's check.
    add_test(NAME backlog.cap_0052.ac05_show_cost_accepted_output COMMAND mg_core_tests mg3080_audit_cost_check host $<TARGET_FILE:midigenesis_studio_core>
             "${CMAKE_CURRENT_BINARY_DIR}/cap_0052_ac05_host")
    set_tests_properties(backlog.cap_0052.ac05_show_cost_accepted_output PROPERTIES PASS_REGULAR_EXPRESSION "mg3080_audit_cost_check host: OK" TIMEOUT 300)
    # MG-2357: `studio audit compare` through the shipped host.
    add_test(NAME backlog.r8_084.ac01_host COMMAND mg_core_tests run_setup_compare_check host $<TARGET_FILE:midigenesis_studio_core>
             "${CMAKE_CURRENT_BINARY_DIR}/r8_084_host")
    set_tests_properties(backlog.r8_084.ac01_host PROPERTIES PASS_REGULAR_EXPRESSION "run_setup_compare_check host: OK" TIMEOUT 300)
endif()

# MG-834 (R6-258, RP-178 F5-09): `midigenesis_ws compose --rounds N` runs its rounds on the default song and reports
# the stop, its detail and the rounds run (C++ check program driving the real CLI in fresh workspaces; offline).
if(TARGET midigenesis_ws)
    mg_test_program(mg_core_tests r6_compose_rounds_run_check ${PROJECT_SOURCE_DIR}/tests/r6/drafts_provenance/compose_rounds_run_check.cpp)
    target_link_libraries(r6_compose_rounds_run_check PRIVATE mg_core)
    mg_apply_flags(r6_compose_rounds_run_check)
    add_test(NAME cli.r6_compose_rounds_run COMMAND mg_core_tests r6_compose_rounds_run_check $<TARGET_FILE:midigenesis_ws>
             "${CMAKE_CURRENT_BINARY_DIR}/r6_compose_rounds_run")
    set_tests_properties(cli.r6_compose_rounds_run PROPERTIES PASS_REGULAR_EXPRESSION "r6_compose_rounds_run_check: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-755 (plan item 248, RP-168 N9): the top-level `midigenesis_ws` usage lists every album verb of the album usage, and each
# listed verb answers `album <verb> --help` with exit 0 (C++ check program driving the real CLI; offline, no workspace).
if(TARGET midigenesis_ws)
    mg_test_program(mg_core_tests r6_ws_album_usage_verbs_check ${PROJECT_SOURCE_DIR}/tests/r6/claims_code/ws_album_usage_verbs_check.cpp)
    target_link_libraries(r6_ws_album_usage_verbs_check PRIVATE mg_core)
    mg_apply_flags(r6_ws_album_usage_verbs_check)
    add_test(NAME cli.r6_ws_album_usage_verbs COMMAND mg_core_tests r6_ws_album_usage_verbs_check $<TARGET_FILE:midigenesis_ws>)
    set_tests_properties(cli.r6_ws_album_usage_verbs PROPERTIES PASS_REGULAR_EXPRESSION "r6_ws_album_usage_verbs_check: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-719: `studio bench run` smoke grid, three invocations (the third merges the first two), schema and rules
# per report, refusals 2/3/5. Timings are printed, never asserted; RUN_SERIAL and label `bench` so other tests do not
# disturb (or get disturbed by) the measurements. Kept: it is a benchmark whose printed timings are its output; its
# files are only under its own work folder r6_bench_smoke.
if(TARGET midigenesis_ws)
    mg_test_program(mg_core_tests r6_bench_smoke_check ${PROJECT_SOURCE_DIR}/tests/r6/bench/bench_smoke_check.cpp)
    target_link_libraries(r6_bench_smoke_check PRIVATE mg_core mg_mcp)
    mg_apply_flags(r6_bench_smoke_check)
    add_test(NAME cli.r6_bench_smoke COMMAND mg_core_tests r6_bench_smoke_check $<TARGET_FILE:midigenesis_ws>
             ${PROJECT_SOURCE_DIR}/resources/bench/bench-report.schema.json
             ${CMAKE_CURRENT_BINARY_DIR}/r6_bench_smoke)
    set_tests_properties(cli.r6_bench_smoke PROPERTIES PASS_REGULAR_EXPRESSION "r6_bench_smoke_check: OK" TIMEOUT 900 RUN_SERIAL TRUE
        LABELS "bench" ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-1814 AC-1: `studio bench run` with large_only reports completion, edit latency percentiles and time to first
# playable output as three separate numbers, each against its stated budget (Qt-free host; fields only, no timing
# asserted; RUN_SERIAL and label `bench` like cli.r6_bench_smoke).
add_test(NAME backlog.cap_0315.ac01_edit_latency_three_numbers
    COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_studio_core>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/bench/edit_latency_check.cmake")
set_tests_properties(backlog.cap_0315.ac01_edit_latency_three_numbers PROPERTIES
    PASS_REGULAR_EXPRESSION "edit latency check: OK" TIMEOUT 180 RUN_SERIAL TRUE LABELS "bench")
# MG-3805: render tail and preemption, and edit and export latency of each fixture, as separate numbers. No time is
# judged; reports that hide one number in another are planted and must be refused.
add_test(NAME backlog.cap_0315.ac06_render_tail_and_preemption
    COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_studio_core>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/bench/render_latency_check.cmake")
set_tests_properties(backlog.cap_0315.ac06_render_tail_and_preemption PROPERTIES
    PASS_REGULAR_EXPRESSION "render latency check: OK" TIMEOUT 600 RUN_SERIAL TRUE LABELS "bench")
add_test(NAME backlog.cap_0315.ac07_edit_export_latency_per_fixture
    COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_studio_core>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/bench/fixture_latency_check.cmake")
set_tests_properties(backlog.cap_0315.ac07_edit_export_latency_per_fixture PROPERTIES
    PASS_REGULAR_EXPRESSION "fixture latency check: OK" TIMEOUT 300 RUN_SERIAL TRUE LABELS "bench")
# MG-730: `studio metrics card` for every id of the committed registry export, --all, negative cases and the
# evidence_status of `studio analyze seeds` rows (cmake -P through midigenesis_ws; offline).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_studio_metric_card
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DEXPORT=${PROJECT_SOURCE_DIR}/docs/metrics/metric-registry.json"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_metric_card"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/metric_card/r6_studio_metric_card.cmake")
    set_tests_properties(cli.r6_studio_metric_card PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_metric_card: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2997: `studio metrics details <metric-id> [--track NAME] --input SONG` through the real midigenesis_ws: the four ids
# with raw/value equal to `studio metrics`, the text lines, --track, the exit-2 refusals and a read-only song (cmake -P).
if(TARGET midigenesis_ws)
    add_test(NAME cli.studio_metrics_details
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DSONG=${MG_FIXTURE_DIR}/album/01_ignition.mgl"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_metrics_details"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/metric_details/metrics_details_cli.cmake")
    set_tests_properties(cli.studio_metrics_details PROPERTIES PASS_REGULAR_EXPRESSION "metrics_details_cli: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3703: `studio metrics batch` through the Qt-free studio host: every cell equals `midigenesis analyze --all`, byte-identical
# reruns (also --jobs 4 and another working folder), refusals and exit codes (cmake -P, offline, repository fixtures).
if(TARGET midigenesis AND TARGET midigenesis_studio_core)
    add_test(NAME cli.metrics_batch
        COMMAND ${CMAKE_COMMAND} "-DANALYZE=$<TARGET_FILE:midigenesis>" "-DSTUDIO=$<TARGET_FILE:midigenesis_studio_core>"
                "-DRUNNER=$<TARGET_FILE:mg_core_tests>" "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/metrics_batch"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/metrics_batch/metrics_batch_cli.cmake")
    set_tests_properties(cli.metrics_batch PROPERTIES PASS_REGULAR_EXPRESSION "metrics_batch_cli: OK" TIMEOUT 900)
endif()
# Group 6 (evaluation) end-to-end test on a person's way: analyze (MG-3378), theory check --report (MG-2994), melody
# recurrence recall (MG-3047), metrics batch with a lead map and coverage (MG-3044, MG-2998), stored files kept on rerun.
if(TARGET midigenesis AND TARGET midigenesis_ws)
    add_test(NAME cli.group6_evaluation_e2e
        COMMAND ${CMAKE_COMMAND} "-DANALYZE=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/group6_evaluation_e2e" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/group6_evaluation_e2e.cmake")
    set_tests_properties(cli.group6_evaluation_e2e PROPERTIES PASS_REGULAR_EXPRESSION "group6_evaluation_e2e: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-733: `studio metrics card --results/--markdown` through the real midigenesis_ws from the repository root
# (cited result fields, refusals, byte-identical runs, Markdown pages; cmake -P, offline).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_metric_cards_results
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_metric_cards_results"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/metric_card/r6_metric_cards_results.cmake")
    set_tests_properties(cli.r6_metric_cards_results PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_cards_results: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-722: `studio validity metamorphic|levels|matrix` through the real midigenesis_ws (cmake -P, offline); each
# test writes its transcript to <work>/transcript.log.
if(TARGET midigenesis_ws)
    foreach(_mg_v metamorphic outcomes batch)
        add_test(NAME cli.r6_validity_${_mg_v}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl"
                    "-DSOURCE=${PROJECT_SOURCE_DIR}/src/cli/studio/studio_validity.cpp" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_validity_${_mg_v}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/validity/r6_validity_${_mg_v}.cmake")
        set_tests_properties(cli.r6_validity_${_mg_v} PROPERTIES PASS_REGULAR_EXPRESSION "r6_validity_${_mg_v}: OK" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-3066 (additions to MG-722) backlog.mg3066.ac01_max_seconds_incomplete: `studio validity metamorphic --max-seconds`
# skips pairs not started within the budget (reason time_budget, outcome incomplete). Qt-free, in process.
mg_test_program(mg_core_tests validity_budget_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/validity/validity_budget_check.cpp)
target_link_libraries(validity_budget_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(validity_budget_check)
add_test(NAME backlog.mg3066.ac01_max_seconds_incomplete COMMAND mg_core_tests validity_budget_check)
set_tests_properties(backlog.mg3066.ac01_max_seconds_incomplete PROPERTIES PASS_REGULAR_EXPRESSION "validity_budget_check: OK" TIMEOUT 600)
# MG-2998 backlog.mg_2998.fr004_take_back: `studio metrics batch --coverage` when a save fails after both places were found free: a new
# report is taken back with the table, and an older pair is told apart. Qt-free, in process.
mg_test_program(mg_core_tests coverage_take_back_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/metrics_batch/coverage_take_back_check.cpp)
target_link_libraries(coverage_take_back_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(coverage_take_back_check)
add_test(NAME backlog.mg_2998.fr004_take_back COMMAND mg_core_tests coverage_take_back_check "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/smf/reference.mid"
    "${CMAKE_CURRENT_BINARY_DIR}/mg2998_take_back")
set_tests_properties(backlog.mg_2998.fr004_take_back PROPERTIES PASS_REGULAR_EXPRESSION "coverage_take_back_check: OK" TIMEOUT 300)
add_test(NAME backlog.mg_2998.fr004_one_file COMMAND mg_core_tests coverage_take_back_check "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/smf/reference.mid"
    "${CMAKE_CURRENT_BINARY_DIR}/mg2998_one_file" one_file)
set_tests_properties(backlog.mg_2998.fr004_one_file PROPERTIES PASS_REGULAR_EXPRESSION "coverage_take_back_check: OK one_file" TIMEOUT 300)
# MG-3572 FR-012, MG-3574 FR-010 cli.studio_chart_paths: the sealed-folder refusals (exit 7, before any file is read) and the kept
# --out file of studio chart parity, manifest and corpus. Qt-free, in process; made-up files in a work folder of its own.
mg_test_program(mg_core_tests chart_paths_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/chart/chart_paths_check.cpp)
target_link_libraries(chart_paths_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(chart_paths_check)
add_test(NAME cli.studio_chart_paths COMMAND mg_core_tests chart_paths_check "${CMAKE_CURRENT_BINARY_DIR}/studio_chart_paths")
set_tests_properties(cli.studio_chart_paths PROPERTIES PASS_REGULAR_EXPRESSION "chart_paths_check: OK" TIMEOUT 120)
# MG-730 (R6-199) mcp.r6_metrics_catalog_validity: every metrics.catalog item carries the registry validity card
# (Qt-free program over mg_mcp; runs in every preset).
mg_test_program(mg_core_tests r6_metrics_catalog_validity_check ${PROJECT_SOURCE_DIR}/tests/r6/metric_cards/mcp_catalog_validity_check.cpp)
target_link_libraries(r6_metrics_catalog_validity_check PRIVATE mg_mcp)
mg_apply_flags(r6_metrics_catalog_validity_check)
add_test(NAME mcp.r6_metrics_catalog_validity COMMAND mg_core_tests r6_metrics_catalog_validity_check)
set_tests_properties(mcp.r6_metrics_catalog_validity PROPERTIES PASS_REGULAR_EXPRESSION "r6_metrics_catalog_validity_check: OK" TIMEOUT 300)
# MG-1248..MG-1253 mcp.literature_metrics: metrics.catalog lists the literature family; evaluate.metrics returns it.
mg_test_program(mg_core_tests literature_metrics_mcp_check ${PROJECT_SOURCE_DIR}/tests/core_standalone/literature_metrics_mcp_check.cpp)
target_link_libraries(literature_metrics_mcp_check PRIVATE mg_mcp)
mg_apply_flags(literature_metrics_mcp_check)
add_test(NAME mcp.literature_metrics COMMAND mg_core_tests literature_metrics_mcp_check)
set_tests_properties(mcp.literature_metrics PROPERTIES PASS_REGULAR_EXPRESSION "literature_metrics_mcp_check: OK" TIMEOUT 300)

# MG-653: fractional, malformed and no-effect parameter values on the legacy CLI (warnings, --strict, the
# midigenesis.param_record manifest); writes the transcript r6_param_integrity.log next to the test work folder.
add_test(NAME cli.r6_param_integrity COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_param_integrity" "-DLOG=${CMAKE_CURRENT_BINARY_DIR}/r6_param_integrity.log"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/r6_param_integrity.cmake")
set_tests_properties(cli.r6_param_integrity PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_param_integrity: OK")
# MG-1263: the opt-in density_level moves the contour strategies' note count in the set direction (preview and MGL).
add_test(NAME cli.density_level_direction COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/density_level" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/density_level.cmake")
set_tests_properties(cli.density_level_direction PROPERTIES PASS_REGULAR_EXPRESSION "density_level_direction: OK 6 strategies")

# MG-3128: with the same seed a small control change changes its own track and no other (independent MIDI reader).
add_test(NAME cli.control_change_same_seed COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DORACLE=$<TARGET_FILE:mg_oracle_smf>" "-DPLAN=${CMAKE_CURRENT_SOURCE_DIR}/cli/control_change/plan.mgl"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/control_change" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/control_change/control_change.cmake")
set_tests_properties(cli.control_change_same_seed PROPERTIES TIMEOUT 120)

# MG-4254: typed texts are read with the newest reading, stored briefs by their mark; the report names the reading.
foreach(_mg4254 0 1)
    set(_mg4254_name cli.adherence_reading)
    set(_mg4254_pass "adherence_reading: .*OK")
    if(_mg4254)
        set(_mg4254_name cli.adherence_reading_planted)
        set(_mg4254_pass "adherence_reading planted: .*OK")
    endif()
    add_test(NAME ${_mg4254_name} COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DPLANT=${_mg4254}"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${_mg4254_name}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/adherence_reading.cmake")
    set_tests_properties(${_mg4254_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg4254_pass}" TIMEOUT 300)
endforeach()
# MG-1445: the adherence report lists every brief ask as met, not_met or unmeasured; unmeasured asks are never met.
add_test(NAME cli.adherence.unmeasured_listed COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/adherence_unmeasured" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/adherence_unmeasured.cmake")
set_tests_properties(cli.adherence.unmeasured_listed PROPERTIES PASS_REGULAR_EXPRESSION "adherence_unmeasured: OK" TIMEOUT 300)

# MG-894: `studio export --input PLAN --format mid` velocities rise strictly with section ENERGY on the hand-built grid
# (tests/fixtures/mgl/energy); the exported means equal the core-compiled song (r6_energy_velocity_monotone_check smf).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_energy_velocity_export COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>"
             "-DRUNNER=$<TARGET_FILE:mg_core_tests>" "-DFIXTURES=${MG_FIXTURE_DIR}/mgl"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_energy_velocity_export" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/r6_energy_velocity_export.cmake")
    set_tests_properties(cli.r6_energy_velocity_export PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_energy_velocity_export: OK" TIMEOUT 600)
endif()

# MG-654: CLI and MCP promote and merge.
# mcp.r6_promote_merge: Qt-free check (links mg_mcp, and through it only mg_core) of song.merge / song.promote under the
# person's launch grant; runs in every preset including core-only.
mg_test_program(mg_core_tests r6_mcp_promote_merge_check core_standalone/r6_mcp_promote_merge_check.cpp)
target_link_libraries(r6_mcp_promote_merge_check PRIVATE mg_mcp)
mg_apply_flags(r6_mcp_promote_merge_check)
add_test(NAME mcp.r6_promote_merge COMMAND mg_core_tests r6_mcp_promote_merge_check)
set_tests_properties(mcp.r6_promote_merge PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_promote_merge_check: OK" TIMEOUT 300)
# MG-1634 (CAP-0254 AC-1): the assistant's route refuses a stale promote with nothing written; the song tool's route is
# checked by cli.r6_ws_promote_merge (tests/workspace_qt/test_r6_ws_promote_merge.cpp). Proven on every platform.
add_test(NAME backlog.cap_0254.ac01_promote_refuses_stale_revision COMMAND mg_core_tests r6_mcp_promote_merge_check stale_promote)
set_tests_properties(backlog.cap_0254.ac01_promote_refuses_stale_revision PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_promote_merge_check: OK \\(stale_promote\\)" TIMEOUT 300)

# cli.r6_ws_promote_merge: `midigenesis_ws merge|promote` in-process on real SQLite workspaces against the studio path on
# byte-identical copies, plus the real midigenesis_ws_mcp host with and without --grant-merge (Qt builds only).
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests r6_ws_promote_merge workspace_qt/test_r6_ws_promote_merge.cpp)
    target_link_libraries(r6_ws_promote_merge PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(r6_ws_promote_merge PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>")
    set_target_properties(r6_ws_promote_merge PROPERTIES AUTOMOC ON)
    mg_apply_flags(r6_ws_promote_merge)
    add_dependencies(r6_ws_promote_merge midigenesis_ws_mcp)
    add_test(NAME cli.r6_ws_promote_merge COMMAND mg_qt_tests r6_ws_promote_merge)
    # Not RUN_SERIAL: it works only in its own QTemporaryDir and writes its own transcript file; no port, registry or
    # timing assertion.
    set_tests_properties(cli.r6_ws_promote_merge PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-1618: a score with a rest-only part brought back into a song by the released midigenesis_ws: one version with one track of
# notes, also when the program is ended right after the write (offline, own scratch folders).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_workspace_qt AND TARGET midigenesis_ws)
    mg_test_program(mg_qt_tests reimport_score_check cli/reimport_score_check.cpp)
    target_link_libraries(reimport_score_check PRIVATE mg_workspace_qt mg_core Qt6::Core)
    mg_apply_flags(reimport_score_check)
    add_test(NAME cli.mg1618_reimport_rest_only_part COMMAND mg_qt_tests reimport_score_check "$<TARGET_FILE:midigenesis_ws>"
             "${CMAKE_CURRENT_BINARY_DIR}/mg1618_reimport")
    set_tests_properties(cli.mg1618_reimport_rest_only_part PROPERTIES PASS_REGULAR_EXPRESSION "reimport_score_check: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4772: `midigenesis_ws album set --made-from` (in process, folders in a temporary directory).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests test_mg4772_ws_album workspace_qt/test_mg4772_ws_album.cpp)
    target_link_libraries(test_mg4772_ws_album PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(test_mg4772_ws_album PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_mg4772_ws_album)
    add_test(NAME cli.mg4772.ws_album COMMAND mg_qt_tests test_mg4772_ws_album)
    set_tests_properties(cli.mg4772.ws_album PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4737: `midigenesis_ws promote` names what changed in the song since the draft (in process, folders in a temporary directory).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests test_mg4737_ws_promote workspace_qt/test_mg4737_ws_promote.cpp)
    target_link_libraries(test_mg4737_ws_promote PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(test_mg4737_ws_promote PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_mg4737_ws_promote)
    add_test(NAME cli.mg4737.ws_promote COMMAND mg_qt_tests test_mg4737_ws_promote)
    set_tests_properties(cli.mg4737.ws_promote PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# Group 14 part 1 user path (MG-1634 with MG-4285): the real midigenesis_ws_mcp host refuses a stale song.promote, stores
# the current one, is killed right after that answer and restarted: the promote is kept once and not stored twice.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp)
    mg_test_program(mg_qt_tests g14_promote_user_path workspace_qt/test_g14_promote_user_path.cpp)
    target_link_libraries(g14_promote_user_path PRIVATE mg_core mg_workspace_qt Qt6::Test Qt6::Core)
    target_compile_definitions(g14_promote_user_path PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>")
    set_target_properties(g14_promote_user_path PROPERTIES AUTOMOC ON)
    mg_apply_flags(g14_promote_user_path)
    add_dependencies(g14_promote_user_path midigenesis_ws_mcp)
    add_test(NAME cli.mg1634.promote_kill_restart COMMAND mg_qt_tests g14_promote_user_path)
    set_tests_properties(cli.mg1634.promote_kill_restart PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-690 (R6-068) cli.r6_studio_branch: `midigenesis_ws studio branch|revision|history` on real workspace directories
# against `midigenesis_ws merge|promote` and the studio path on byte-identical copies, plus the real executable
# for the stale-base exit code; writes the evidence transcript r6_studio_branch_transcript.txt (Qt builds only).
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests r6_studio_branch cli/studio/branch/test_r6_studio_branch.cpp)
    target_link_libraries(r6_studio_branch PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(r6_studio_branch PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>")
    set_target_properties(r6_studio_branch PROPERTIES AUTOMOC ON)
    mg_apply_flags(r6_studio_branch)
    add_dependencies(r6_studio_branch midigenesis_ws)
    add_test(NAME cli.r6_studio_branch COMMAND mg_qt_tests r6_studio_branch)
    # Not RUN_SERIAL: it works only in its own QTemporaryDir and writes its own transcript file; no port, registry or
    # timing assertion.
    set_tests_properties(cli.r6_studio_branch PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MG_R6_STUDIO_BRANCH_TRANSCRIPT=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_branch_transcript.txt")
endif()
# MG-697 (R6-070) cli.r6_studio_script, cli.r6_studio_replay and cli.r6_studio_script_kill_census: `midigenesis_ws studio
# run|replay` on real SQLite project folders and plan item 004 fixtures (transcripts validated against
# docs/cli/schema/studio-script.schema.json, replay identity), and the kill census: 24 authored scripts x seeded
# TerminateProcess kills at line boundaries and inside the commit transaction x planted failing lines, all-or-nothing on
# main in every atomic run (helper processes of the same program; report r6_studio_script_kill_census.txt). Qt builds only.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli)
    set(_mg_script_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/script")
    set(_mg_script_env "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    mg_test_program(mg_qt_tests r6_studio_script_cli cli/studio/script/test_r6_studio_script_cli.cpp)
    target_link_libraries(r6_studio_script_cli PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(r6_studio_script_cli)
    foreach(_mg_script_mode script replay)
        add_test(NAME cli.r6_studio_${_mg_script_mode} COMMAND mg_qt_tests r6_studio_script_cli ${_mg_script_mode} "${PROJECT_SOURCE_DIR}"
                 "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_${_mg_script_mode}")
        set_tests_properties(cli.r6_studio_${_mg_script_mode} PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_script_cli: OK" TIMEOUT 600
            WORKING_DIRECTORY "${_mg_script_dir}/census" ENVIRONMENT "${_mg_script_env}")
    endforeach()
    # MG-696 (R6-064) cli.r6_studio_song: song create|status on real SQLite projects (resume equals a straight run,
    # no approval without --approve, main unchanged, dry run, uncertain request refused on resume until abandoned).
    mg_test_program(mg_qt_tests r6_studio_song_cli cli/studio/song/song_cli_check.cpp)
    target_link_libraries(r6_studio_song_cli PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(r6_studio_song_cli)
    # Its own work folder: it removes the whole folder at the start, and the core song-flow tests (tests/core/CMakeLists.txt,
    # core.r6_studio_song_flow and its modes) use r6_studio_song/<mode> below the same build folder.
    add_test(NAME cli.r6_studio_song COMMAND mg_qt_tests r6_studio_song_cli "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_song_cli")
    set_tests_properties(cli.r6_studio_song PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_song_cli: OK" TIMEOUT 600 ENVIRONMENT "${_mg_script_env}")
    # MG-1294 (CAP-0008 AC-1): `studio snapshot` in the workspace host realises an MGL score and a workspace song to SMF with zero
    # provider contacts while a fake key, a grant and a stand-in on 127.0.0.1 exist; two planted sending routes must be caught.
    mg_test_program(mg_qt_tests realise_offline_check cli/studio/export/realise_offline_check.cpp)
    target_link_libraries(realise_offline_check PRIVATE mg_core mg_ws_cli Qt6::Core Qt6::Network)
    mg_apply_flags(realise_offline_check)
    add_test(NAME backlog.cap_0008.ac01_realise_score_offline_without_provid COMMAND mg_qt_tests realise_offline_check "${PROJECT_SOURCE_DIR}"
             "${CMAKE_CURRENT_BINARY_DIR}/realise_offline")
    set_tests_properties(backlog.cap_0008.ac01_realise_score_offline_without_provid PROPERTIES PASS_REGULAR_EXPRESSION "realise_offline_check: OK"
        RUN_SERIAL TRUE TIMEOUT 300 ENVIRONMENT "${_mg_script_env};MG_NO_LIVE_CALLS=1")
    # MG-2470 cli.ws_take_history: `midigenesis_ws take-history` on a real song folder with a request of three takes.
    mg_test_program(mg_qt_tests ws_take_history_check cli/ws_take_history_check.cpp)
    target_link_libraries(ws_take_history_check PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(ws_take_history_check)
    add_test(NAME cli.ws_take_history COMMAND mg_qt_tests ws_take_history_check "${CMAKE_CURRENT_BINARY_DIR}/ws_take_history")
    set_tests_properties(cli.ws_take_history PROPERTIES PASS_REGULAR_EXPRESSION "ws_take_history_check: OK" TIMEOUT 300 ENVIRONMENT "${_mg_script_env}")
    # MG-2870 cli.studio_song_launch: dry-run launch prerequisites, a refused plan re-opened at its located error, retained work.
    mg_test_program(mg_qt_tests studio_song_launch cli/studio/song/song_launch_check.cpp)
    target_link_libraries(studio_song_launch PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(studio_song_launch)
    add_test(NAME cli.studio_song_launch COMMAND mg_qt_tests studio_song_launch "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/studio_song_launch")
    set_tests_properties(cli.studio_song_launch PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_launch: OK" TIMEOUT 600 ENVIRONMENT "${_mg_script_env}")
    # MG-4205 cli.mg4205.cut_privacy: after a cut plan reply, no file in the song folder holds a byte of the reply's text.
    add_test(NAME cli.mg4205.cut_privacy COMMAND mg_qt_tests studio_song_launch "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/mg4205_cut_privacy" cut)
    set_tests_properties(cli.mg4205.cut_privacy PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_launch: OK" TIMEOUT 600 ENVIRONMENT "${_mg_script_env}")
    # MG-1379: a consent or budget refusal of the song flow's launch carries the error's reason code on the refused item.
    mg_test_program(mg_qt_tests studio_song_reason_code cli/studio/song/song_reason_code_check.cpp)
    target_link_libraries(studio_song_reason_code PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(studio_song_reason_code)
    add_test(NAME backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal COMMAND mg_qt_tests studio_song_reason_code "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/studio_song_reason_code")
    set_tests_properties(backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_reason_code: OK" TIMEOUT 600 ENVIRONMENT "${_mg_script_env}")
    # MG-4149 cli.studio_song_name_list: the person's private name list with `studio song create` (refused, unreadable, private).
    mg_test_program(mg_qt_tests studio_song_name_list cli/studio/song/name_list_check.cpp)
    target_link_libraries(studio_song_name_list PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(studio_song_name_list)
    add_test(NAME cli.studio_song_name_list COMMAND mg_qt_tests studio_song_name_list "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/studio_song_name_list")
    set_tests_properties(cli.studio_song_name_list PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_name_list: OK" TIMEOUT 600 ENVIRONMENT "${_mg_script_env}")
    # cli.locked_song_user_path: the user path of MG-3014 and MG-3017 with a program killed after the stored change (its own child).
    mg_test_program(mg_qt_tests locked_song_user_path cli/studio/reports/locked_song_user_path.cpp)
    target_link_libraries(locked_song_user_path PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(locked_song_user_path)
    add_test(NAME cli.locked_song_user_path COMMAND mg_qt_tests locked_song_user_path path $<TARGET_FILE:midigenesis_ws> "${CMAKE_CURRENT_BINARY_DIR}/locked_song_user_path")
    set_tests_properties(cli.locked_song_user_path PROPERTIES PASS_REGULAR_EXPRESSION "locked_song_user_path: OK" TIMEOUT 300 ENVIRONMENT "${_mg_script_env}")
    mg_test_program(mg_qt_tests r6_studio_script_kill_census cli/studio/script/kill_census.cpp)
    target_link_libraries(r6_studio_script_kill_census PRIVATE mg_core mg_ws_cli Qt6::Core)
    mg_apply_flags(r6_studio_script_kill_census)
    # Chore C31 (2026-12-07): not RUN_SERIAL; every project folder, script and report is under the test's own work dir.
    # MG-1200 (FR-009): four shards of six songs, each its own work dir; the old name runs songs 1-6, _2/_3/_4 run 7-12,
    # 13-18, 19-24, three songs side by side (MG-3821, hence PROCESSORS 3) (map: specs/1200-mg-1200-slowest-default-tier-tests-journal-census-catalog/evidence/test-name-map.md).
    foreach(_kc "|1-6" "_2|7-12" "_3|13-18" "_4|19-24")
        string(REPLACE "|" ";" _kc "${_kc}")
        list(GET _kc 0 _kc_sfx)
        list(GET _kc 1 _kc_songs)
        add_test(NAME cli.r6_studio_script_kill_census${_kc_sfx} COMMAND mg_qt_tests r6_studio_script_kill_census
                 "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_script_kill_census${_kc_sfx}" --songs ${_kc_songs})
        set_tests_properties(cli.r6_studio_script_kill_census${_kc_sfx} PROPERTIES
            PASS_REGULAR_EXPRESSION "r6_studio_script_kill_census: OK" TIMEOUT 1800 PROCESSORS 3 ENVIRONMENT "${_mg_script_env}")
        # Ordering only: the new MG-1200 shards have no cost data yet, so ctest would start them last.
        if(NOT _kc_sfx STREQUAL "")
            set_tests_properties(cli.r6_studio_script_kill_census${_kc_sfx} PROPERTIES COST 70)
        endif()
    endforeach()
endif()
# MG-716 (R6-142) cli.r6_brief_robustness: the brief-perturbation robustness harness on the plan path through
# `midigenesis_ws studio song create` (offline arm on main-01 and main-08 with their paraphrases, labelled mock arm on
# main-01), run twice for byte identity, then the report check. Offline; Qt builds only.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND Python3_EXECUTABLE)
    add_test(NAME cli.r6_brief_robustness
        COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_brief_robustness" -P "${PROJECT_SOURCE_DIR}/tests/r6/metamorphic/plan_path/robustness_cli.cmake")
    set_tests_properties(cli.r6_brief_robustness PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_brief_robustness: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-686 (R6-066) cli.r6_studio_plan: `midigenesis_ws studio plan apply` on real project directories equals `midigenesis mgl
# compile --project` plus `midigenesis_ws import` (music hash) for plan item 004 songs; invalid plans exit 4/5 through the real
# executable and leave the project byte-identical; writes the evidence transcript r6_studio_plan_transcript.txt.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli AND TARGET midigenesis)
    mg_test_program(mg_qt_tests r6_studio_plan cli/studio/plan/test_r6_studio_plan.cpp)
    target_link_libraries(r6_studio_plan PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(r6_studio_plan PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_EXE="$<TARGET_FILE:midigenesis>"
        MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
    set_target_properties(r6_studio_plan PROPERTIES AUTOMOC ON)
    mg_apply_flags(r6_studio_plan)
    add_dependencies(r6_studio_plan midigenesis_ws midigenesis)
    add_test(NAME cli.r6_studio_plan COMMAND mg_qt_tests r6_studio_plan)
    # Not RUN_SERIAL: it works only in its own QTemporaryDir and writes its own transcript file; no port, registry or
    # timing assertion.
    set_tests_properties(cli.r6_studio_plan PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MG_R6_STUDIO_PLAN_TRANSCRIPT=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_plan_transcript.txt")
endif()
# MG-689 (R6-067) cli.r6_studio_edit: `midigenesis_ws studio edit apply` equals the studio's document-bridge edit on an
# identical imported plan item 004 song (content and score hash); a track locked with `studio lock add` refuses an op through
# the real executable and leaves the database bytes unchanged; writes the evidence transcript r6_studio_edit_transcript.txt.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests r6_studio_edit cli/studio/edit/test_r6_studio_edit.cpp)
    target_link_libraries(r6_studio_edit PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(r6_studio_edit PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
    set_target_properties(r6_studio_edit PROPERTIES AUTOMOC ON)
    mg_apply_flags(r6_studio_edit)
    add_dependencies(r6_studio_edit midigenesis_ws)
    add_test(NAME cli.r6_studio_edit COMMAND mg_qt_tests r6_studio_edit)
    # Not RUN_SERIAL: it works only in its own QTemporaryDir and writes its own transcript file; no port, registry or
    # timing assertion.
    set_tests_properties(cli.r6_studio_edit PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MG_R6_STUDIO_EDIT_TRANSCRIPT=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_edit_transcript.txt")
    # MG-3928 FR-005: a region lock holds against `studio edit apply` (exit 7, ws.service.locked, the lock named).
    add_test(NAME backlog.mg_3928.ac04_cli COMMAND mg_qt_tests r6_studio_edit regionLockRefusedByStudioEdit)
    set_tests_properties(backlog.mg_3928.ac04_cli PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-747 (R6-159) mcp.r6_critique_check: the read-only MCP tool evaluate.critique_support through the real McpServer
# equals the core guard on the tests/r6/critique/check fixtures; absent from every role tool set. Qt-free (mg_mcp, mg_core).
mg_test_program(mg_core_tests r6_critique_check_mcp_check r6/critique/check/critique_check_mcp_check.cpp)
target_link_libraries(r6_critique_check_mcp_check PRIVATE mg_mcp)
mg_apply_flags(r6_critique_check_mcp_check)
add_test(NAME mcp.r6_critique_check COMMAND mg_core_tests r6_critique_check_mcp_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mcp.r6_critique_check PROPERTIES PASS_REGULAR_EXPRESSION "r6_critique_check_mcp_check: OK" TIMEOUT 300)
# MG-2705: what stands behind a critique check: source facts, cited results, error rates; the exit code is the result.
mg_test_program(mg_core_tests critique_evidence_check r6/critique/check/critique_evidence_check.cpp)
target_link_libraries(critique_evidence_check PRIVATE mg_mcp)
mg_apply_flags(critique_evidence_check)
add_test(NAME core.critique_evidence COMMAND mg_core_tests critique_evidence_check evidence "${PROJECT_SOURCE_DIR}")
add_test(NAME core.critique_rates COMMAND mg_core_tests critique_evidence_check rates "${PROJECT_SOURCE_DIR}")
add_test(NAME mcp.critique_sources COMMAND mg_core_tests critique_evidence_check mcp "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.critique_evidence core.critique_rates mcp.critique_sources PROPERTIES TIMEOUT 300)

# MG-670 (R6-009) mcp.r6_plan_replay: Qt-free check (mg_mcp, mg_core) of the read-only MCP tool plan.replay against the
# core replay for the plan item 004 songs, with compareTracks and buildMatch units; runs in every preset including core-only.
mg_test_program(mg_core_tests r6_plan_replay_check cli/studio/reproduce/plan_replay_mcp_check.cpp)
target_link_libraries(r6_plan_replay_check PRIVATE mg_mcp)
mg_apply_flags(r6_plan_replay_check)
add_test(NAME mcp.r6_plan_replay COMMAND mg_core_tests r6_plan_replay_check "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
set_tests_properties(mcp.r6_plan_replay PROPERTIES PASS_REGULAR_EXPRESSION "r6_plan_replay_check: OK" TIMEOUT 300)

# MG-670 (R6-009) cli.r6_studio_reproduce_mgl: `midigenesis_ws studio reproduce` against SMFs recorded with
# `midigenesis mgl compile --out` (plan item 004 songs, seed 20261203), a planted mismatch, two fresh processes, a stored
# workspace plan and the error cases; writes the evidence report r6_studio_reproduce_report.txt.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli AND TARGET midigenesis)
    mg_test_program(mg_qt_tests r6_studio_reproduce cli/studio/reproduce/test_r6_studio_reproduce.cpp)
    target_link_libraries(r6_studio_reproduce PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(r6_studio_reproduce PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_EXE="$<TARGET_FILE:midigenesis>"
        MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
    set_target_properties(r6_studio_reproduce PROPERTIES AUTOMOC ON)
    mg_apply_flags(r6_studio_reproduce)
    add_dependencies(r6_studio_reproduce midigenesis_ws midigenesis)
    add_test(NAME cli.r6_studio_reproduce_mgl COMMAND mg_qt_tests r6_studio_reproduce)
    # Not RUN_SERIAL: it works only in its own QTemporaryDir and writes its own transcript file; no port, registry or
    # timing assertion.
    set_tests_properties(cli.r6_studio_reproduce_mgl PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;MG_R6_STUDIO_REPRODUCE_REPORT=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_reproduce_report.txt")
endif()
# MG-2635 (extends MG-670) backlog.r8_362.ac01: `studio reproduce` names the decision that saved the replayed plan
# (result.plan_saved_by), in process through mg_ws_cli.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg2635_plan_saved_by cli/studio/reproduce/test_mg2635_plan_saved_by.cpp)
    target_link_libraries(mg2635_plan_saved_by PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(mg2635_plan_saved_by PRIVATE MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
    set_target_properties(mg2635_plan_saved_by PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2635_plan_saved_by)
    add_test(NAME backlog.r8_362.ac01 COMMAND mg_qt_tests mg2635_plan_saved_by)
    set_tests_properties(backlog.r8_362.ac01 PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2215 (RS-014 residual) backlog.cap_0574.ac01_bound_stdin_request_read: `command --request -` and `studio --request -`
# stop at the 1 MiB request limit on a stalled standard input (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg2215_bound_stdin cli/studio/core/test_mg2215_bound_stdin.cpp)
    target_link_libraries(mg2215_bound_stdin PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(mg2215_bound_stdin PRIVATE MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
    set_target_properties(mg2215_bound_stdin PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2215_bound_stdin)
    add_test(NAME backlog.cap_0574.ac01_bound_stdin_request_read COMMAND mg_qt_tests mg2215_bound_stdin)
    set_tests_properties(backlog.cap_0574.ac01_bound_stdin_request_read PROPERTIES TIMEOUT 120
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3117 cli.mg3117.open_pipe: the two built programs with a request on a pipe that stays open (about 32 seconds: the documented
# 30-second limit itself).
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    mg_test_program(mg_qt_tests mg3117_open_pipe cli/studio/core/test_mg3117_open_pipe.cpp)
    target_link_libraries(mg3117_open_pipe PRIVATE mg_core Qt6::Test Qt6::Core)
    target_compile_definitions(mg3117_open_pipe PRIVATE MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs"
        MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_STUDIO_CORE_EXE="$<TARGET_FILE:midigenesis_studio_core>")
    set_target_properties(mg3117_open_pipe PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg3117_open_pipe)
    add_dependencies(mg3117_open_pipe midigenesis_ws midigenesis_studio_core)
    add_test(NAME cli.mg3117.open_pipe COMMAND mg_qt_tests mg3117_open_pipe)
    set_tests_properties(cli.mg3117.open_pipe PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4128 AC-2: `midigenesis_ws info` and `restore` name the song's recorded provider (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4128_song_provider_cli cli/ws_provider/test_mg4128_song_provider_cli.cpp)
    target_link_libraries(mg4128_song_provider_cli PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg4128_song_provider_cli PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4128_song_provider_cli)
    add_test(NAME backlog.mg_4128.ac02_command_line_names_provider COMMAND mg_qt_tests mg4128_song_provider_cli)
    set_tests_properties(backlog.mg_4128.ac02_command_line_names_provider PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4608: restore counts only the transcripts that cannot be opened here (this platform's cipher passed to the report)
    mg_test_program(mg_qt_tests mg4608_restore_cipher cli/ws_provider/test_mg4608_restore_cipher.cpp)
    target_link_libraries(mg4608_restore_cipher PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql)
    set_target_properties(mg4608_restore_cipher PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4608_restore_cipher)
    add_test(NAME backlog.mg_4608.restore_counts_protected COMMAND mg_qt_tests mg4608_restore_cipher)
    set_tests_properties(backlog.mg_4608.restore_counts_protected PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4050: validate, health and the write guard report damage in the history graph (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4050_history_damage cli/ws_provider/test_mg4050_history_damage.cpp)
    target_link_libraries(mg4050_history_damage PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql)
    set_target_properties(mg4050_history_damage PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4050_history_damage)
    target_compile_definitions(mg4050_history_damage PRIVATE MG_FIXTURES_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures")
    foreach(_hd "ac01_validate_and_health_name_history;validateAndHealthNameHistory" "ac02_guard_refuses_history_damage;guardRefusesHistoryDamage"
                "fr003_studio_command;studioWriteRefused" "fr002_health_history_unreadable;healthHistoryUnreadable"
                "fr001_validate_history_unreadable;validateHistoryUnreadable" "fr005_fixtures_stay_healthy;fixturesStayHealthy"
                "t016_event_id_damage_named;eventIdDamageNamed")
        list(GET _hd 0 _hd_name)
        list(GET _hd 1 _hd_slot)
        add_test(NAME backlog.mg_4050.${_hd_name} COMMAND mg_qt_tests mg4050_history_damage ${_hd_slot})
        set_tests_properties(backlog.mg_4050.${_hd_name} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4909: a healthy song of an older format is not called damaged by health and validate (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4909_older_format cli/ws_provider/test_mg4909_older_format.cpp)
    target_link_libraries(mg4909_older_format PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql)
    set_target_properties(mg4909_older_format PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4909_older_format)
    foreach(_of "ac01_older_format_not_damaged;olderFormatIsNotDamaged" "ac02_upgraded_when_opened;upgradedWhenOpened"
                "ac03_damaged_still_exits_five;damagedStillExitsFive" "ac04_newer_format_refused;newerFormatIsRefused"
                "ac05_protected_folder;protectedFolder" "ac06_upgraded_meanwhile;upgradedMeanwhile"
                "ac07_could_not_be_checked;couldNotBeChecked" "ac08_open_elsewhere;openElsewhere"
                "ac09_records_are_checked;recordsAreChecked" "mg_4911.ac01_upgrade_is_named;upgradeIsNamed"
                "mg_4947.ac01_altered_steps_change_nothing;alteredStepsChangeNothing"
                "mg_4946.ac01_library_finds_older_song;libraryFindsOlderSong"
                "mg_5015.ac01_damage_that_stops_a_check;damageThatStopsACheck"
                "mg_4961.ac01_damaged_not_upgraded;damagedIsNotUpgraded" "mg_4961.ac02_export_copy_removed;exportCopyIsRemoved"
                "mg_4961.ac03_journal_stays;damagedKeepsJournal" "mg_4947.ac03_journal_stays;alteredKeepsJournal"
                "mg_4961.ac04_export_around_damage;exportReadsAroundDamage" "mg_4961.ac05_rollback_journal_healed;leftRollbackJournalIsHealed"
                "mg_4961.ac06_write_protected_exported;writeProtectedIsExported" "mg_4947.ac04_unreadable_steps_are_damage;unreadableStepsAreDamage")
        list(GET _of 0 _of_name)
        list(GET _of 1 _of_slot)
        if(NOT _of_name MATCHES "^mg_")
            set(_of_name mg_4909.${_of_name})
        endif()
        add_test(NAME backlog.${_of_name} COMMAND mg_qt_tests mg4909_older_format ${_of_slot})
        set_tests_properties(backlog.${_of_name} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4859: a song file or an export folder that another program holds (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4859_held_song cli/ws_provider/test_mg4859_held_song.cpp)
    target_link_libraries(mg4859_held_song PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg4859_held_song PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4859_held_song)
    foreach(_hs "ac01_commands_wait;heldForAMoment" "ac02_held_is_not_damaged;heldForLonger" "ac03_held_against_writing;heldAgainstWriting"
                "ac04_only_online;onlyOnline" "ac05_album_export_waits;albumExportWaits")
        list(GET _hs 0 _hs_name)
        list(GET _hs 1 _hs_slot)
        add_test(NAME backlog.mg_4859.${_hs_name} COMMAND mg_qt_tests mg4859_held_song ${_hs_slot})
        set_tests_properties(backlog.mg_4859.${_hs_name} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4145: a kept candidate edited as a child on the command line (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4145_candidate_edit_cli cli/ws_provider/test_mg4145_candidate_edit_cli.cpp)
    target_link_libraries(mg4145_candidate_edit_cli PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql)
    set_target_properties(mg4145_candidate_edit_cli PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4145_candidate_edit_cli)
    foreach(_ce "ac01_command_line_child;commandLineChild" "ac02_command_line_locks_scope;commandLineLocksScope"
            "fr006_fr008_lock_surface_branch;commandLineLockSurfaceBranch" "us2_ac3_damaged_id_and_guard;commandLineDamagedAndGuard"
            "fr003_export_then_edit;exportThenEditAndSongFileRefused" "fr003_song_file_every_change;songFileRefusedForEveryChange")
        list(GET _ce 0 _ce_name)
        list(GET _ce 1 _ce_slot)
        add_test(NAME backlog.mg_4145.${_ce_name} COMMAND mg_qt_tests mg4145_candidate_edit_cli ${_ce_slot})
        set_tests_properties(backlog.mg_4145.${_ce_name} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4292: `midigenesis_ws album export` names each muted part (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4292_ws_album_export cli/ws_provider/test_mg4292_ws_album_export.cpp)
    target_link_libraries(mg4292_ws_album_export PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg4292_ws_album_export PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4292_ws_album_export)
    add_test(NAME backlog.mg_4292.ws_album_export COMMAND mg_qt_tests mg4292_ws_album_export)
    set_tests_properties(backlog.mg_4292.ws_album_export PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4114: damage messages name the version, its date, names and part (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4114_damage_cli cli/ws_provider/test_mg4114_damage_cli.cpp)
    target_link_libraries(mg4114_damage_cli PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql)
    set_target_properties(mg4114_damage_cli PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4114_damage_cli)
    if(TARGET midigenesis_ws_mcp)  # ac01_mcp starts the real MCP server on a stored song
        target_compile_definitions(mg4114_damage_cli PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>")
        add_dependencies(mg4114_damage_cli midigenesis_ws_mcp)
    endif()
    foreach(_dm "ac01_command_line;commandLineNamesVersion" "ac03_codes_and_exits;codesAndExitsKept" "ac01_studio_command;studioCommandNamesVersion"
                "ac01_mcp;mcpServerNamesVersion" "ac01_mcp_confirmed;mcpToolNamesVersion" "ac01_mcp_withheld;mcpToolsWithholdDamage" "fr001_command_route;commandRouteNamesVersion")
        list(GET _dm 0 _dm_name)
        list(GET _dm 1 _dm_slot)
        add_test(NAME backlog.mg_4114.${_dm_name} COMMAND mg_qt_tests mg4114_damage_cli ${_dm_slot})
        set_tests_properties(backlog.mg_4114.${_dm_name} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4186: `midigenesis_ws candidates` names a damaged kept candidate and lists the others (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4186_candidates_cli cli/ws_provider/test_mg4186_candidates_cli.cpp)
    target_link_libraries(mg4186_candidates_cli PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg4186_candidates_cli PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4186_candidates_cli)
    add_test(NAME backlog.mg_4186.ac04_command_line_names_damaged COMMAND mg_qt_tests mg4186_candidates_cli)
    set_tests_properties(backlog.mg_4186.ac04_command_line_names_damaged PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3832 (extends MG-670) backlog.r8_362.ac02 to ac08: the separate answers, the trace, the labels, the seed scope, the
# lineage, the seed distribution and a planted other build. ac06 needs real archives, the others run the command core.
mg_test_program(mg_core_tests reproduce_identities_check core_standalone/reproduce_identities_check.cpp)
target_link_libraries(reproduce_identities_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(reproduce_identities_check)
foreach(_mg_case IN ITEMS ac02 ac03 ac04 ac05 ac07 ac08)
    add_test(NAME backlog.r8_362.${_mg_case} COMMAND mg_core_tests reproduce_identities_check ${_mg_case})
    set_tests_properties(backlog.r8_362.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "reproduce_identities_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg3832_lineage cli/studio/reproduce/test_mg3832_lineage.cpp)
    target_link_libraries(mg3832_lineage PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql)
    target_compile_definitions(mg3832_lineage PRIVATE MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
    set_target_properties(mg3832_lineage PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg3832_lineage)
    add_test(NAME backlog.r8_362.ac06 COMMAND mg_qt_tests mg3832_lineage)
    set_tests_properties(backlog.r8_362.ac06 PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4748: the report compares the source commit, names the place of the first difference and says how to upgrade a copy of an
# older song.
mg_test_program(mg_core_tests replay_source_commit_check core_standalone/replay_source_commit_check.cpp)
target_link_libraries(replay_source_commit_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(replay_source_commit_check)
foreach(_mg_case IN ITEMS ac01_commit_rules ac01_report ac02_first_difference)
    add_test(NAME backlog.mg_4748.${_mg_case} COMMAND mg_core_tests replay_source_commit_check ${_mg_case})
    set_tests_properties(backlog.mg_4748.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "replay_source_commit_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4748_older_song cli/studio/reproduce/test_mg4748_older_song.cpp)
    target_link_libraries(mg4748_older_song PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql)
    target_compile_definitions(mg4748_older_song PRIVATE MG_R6_SONGS_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
    set_target_properties(mg4748_older_song PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4748_older_song)
    add_test(NAME backlog.mg_4748.older_song COMMAND mg_qt_tests mg4748_older_song)
    set_tests_properties(backlog.mg_4748.older_song PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2279: the motif answer report and `studio edit apply` name transposed notes that leave the key.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg2279_left_key cli/studio/edit/test_mg2279_left_key.cpp)
    target_link_libraries(mg2279_left_key PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg2279_left_key PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg2279_left_key)
    add_test(NAME backlog.r8_006.ac01 COMMAND mg_qt_tests mg2279_left_key)
    set_tests_properties(backlog.r8_006.ac01 PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4152: a move in time across a key change is named too.
    mg_test_program(mg_qt_tests mg4152_moved_note cli/studio/edit/test_mg4152_moved_note.cpp)
    target_link_libraries(mg4152_moved_note PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg4152_moved_note PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4152_moved_note)
    add_test(NAME mg4152.moved_note COMMAND mg_qt_tests mg4152_moved_note)
    set_tests_properties(mg4152.moved_note PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3487: a stored song made before sound rules 2 replays with its own notes, and the replay says so.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg3487_stored_arp cli/studio/reproduce/test_mg3487_stored_arp.cpp)
    target_link_libraries(mg3487_stored_arp PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg3487_stored_arp PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg3487_stored_arp)
    add_test(NAME backlog.mg_3487.ac01_stored_song_replay COMMAND mg_qt_tests mg3487_stored_arp)
    set_tests_properties(backlog.mg_3487.ac01_stored_song_replay PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# Research bug audit RP-178 F6-01/F6-02: every legacy command has an option table; a value option without a value and
# an unknown or misspelled option exit 2 naming the option (with a near-match hint) and write nothing.
# One program for cli.option_needs_value, cli.unknown_option and workspace.cli_option_{needs_value,unknown}
# (tests/workspace_cli.cmake).
mg_r7_converted_test(
    NAME *option*
    PROGRAM cli_option_check RUNNER mg_core_tests
    SOURCES "${PROJECT_SOURCE_DIR}/tests/scripts/cli_option_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core mg_ws_cli
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/cli_option_check.py)
foreach(_case needs-value unknown)
    string(REPLACE "-" "_" _case_id "${_case}")
    if(_case STREQUAL "needs-value")
        set(_name cli.option_needs_value)
    else()
        set(_name cli.unknown_option)
    endif()
    add_test(NAME ${_name}
        COMMAND mg_core_tests cli_option_check legacy ${_case}
                $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/cli_option_${_case_id}")
    set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "cli_option_check: OK" TIMEOUT 600)
endforeach()
# MG-830 (plan item 254, RP-178 F3-04): every CLI MIDI export path (mgl compile, midi-export, generate, midigenesis_ws export and
# album export) prints the same export report (rewrites, approximated keys) on stderr; clean songs print none and keep
# their SMF export version 3 bytes.
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_export_report_every_path
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DFIX=${MG_FIXTURE_DIR}/r6/midi_fidelity" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_export_report_every_path"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/r6_export_report_every_path.cmake")
    set_tests_properties(cli.r6_export_report_every_path PROPERTIES PASS_REGULAR_EXPRESSION "r6_export_report_every_path: OK" TIMEOUT 900
        ENVIRONMENT "QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-671: --guard on|off on the legacy campaign command (default on; off is the unguarded arm of E10).
add_test(NAME cli.r6_campaign_guard_flag COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DCAMPAIGN=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/r6_campaign_guard.json"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_campaign_guard_flag" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/r6_campaign_guard_flag.cmake")
set_tests_properties(cli.r6_campaign_guard_flag PROPERTIES PASS_REGULAR_EXPRESSION "cli.r6_campaign_guard_flag: OK" TIMEOUT 600)
# MG-4674: the plan limits of the mgl commands; tests/cli/plan_limits.cmake.
add_test(NAME cli.plan_limits COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4674_plan_limits"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/plan_limits.cmake")
set_tests_properties(cli.plan_limits PROPERTIES PASS_REGULAR_EXPRESSION "plan_limits: OK" TIMEOUT 600)
# MG-4180: one rejected job does not end a whole campaign (run, write faults, a job with no candidate, resume);
# tests/cli/mg4180_rejected_job.cmake.
foreach(_mode run fault rejectfault nocandidate allrejected resume)
    add_test(NAME cli.mg4180.${_mode} COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
             "-DCAMPAIGN=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/campaign_rejected_job.json" "-DMODE=${_mode}"
             "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4180_${_mode}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mg4180_rejected_job.cmake")
    set_tests_properties(cli.mg4180.${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "mg4180 ${_mode}: OK" TIMEOUT 600)
endforeach()

# MG-694 (R6-206) studio action audit: governance.r6_studio_action_audit regenerates
# tests/resources/generated/reference/cli/studio-action-audit.json and .md from the IA catalogue, the programs' help output, the MCP tool
# fixture, the frozen experiment entries and tests/cli/studio/audit/coverage-map.json and fails on a stale file, an
# unmapped row or a hidden violation; docs.r6_studio_action_audit checks the committed audit's rows and counts.
if(TARGET midigenesis AND TARGET midigenesis_ws AND TARGET mg_repo_check)
    foreach(mg_audit_mode check rows)
        if(mg_audit_mode STREQUAL "check")
            set(mg_audit_name governance.r6_studio_action_audit)
            set(mg_audit_pass "studio action audit: [0-9]+ rows .*, 0 defects")
        else()
            set(mg_audit_name docs.r6_studio_action_audit)
            set(mg_audit_pass "studio action audit rows: OK")
        endif()
        add_test(NAME ${mg_audit_name}
            COMMAND ${CMAKE_COMMAND} "-DMG_EXE=$<TARGET_FILE:midigenesis>" "-DMG_WS_EXE=$<TARGET_FILE:midigenesis_ws>"
                "-DRC_EXE=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_action_audit_${mg_audit_mode}" -DMODE=${mg_audit_mode}
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/audit/studio_action_audit.cmake")
        set_tests_properties(${mg_audit_name} PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "${mg_audit_pass}")
        if(mg_audit_mode STREQUAL "check")
            set_property(TEST ${mg_audit_name} APPEND PROPERTY LABELS generated-staleness)  # cmake/regen_generated.cmake
        endif()
    endforeach()
    # MG-1860: relabelled planned rows and the planned_passed rule; plants a studio row without a command and a planned
    # row naming a passed feature in a scratch copy of the audit inputs.
    add_test(NAME backlog.cap_0342.ac01_cover_remaining_studio_action_headle
        COMMAND ${CMAKE_COMMAND} "-DMG_EXE=$<TARGET_FILE:midigenesis>" "-DMG_WS_EXE=$<TARGET_FILE:midigenesis_ws>"
            "-DRC_EXE=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cap_0342_ac01" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/audit/cap_0342_ac01.cmake")
    set_tests_properties(backlog.cap_0342.ac01_cover_remaining_studio_action_headle PROPERTIES TIMEOUT 180
        PASS_REGULAR_EXPRESSION "cap_0342 ac01: OK")
endif()

# MG-683: the Paper v2 plan scripted journeys, command line and MCP, offline from brief to promote; step summaries against
# goldens under tests/journeys/r6/goldens (cmake -P; the goldens are rewritten only by a direct run with UPDATE_GOLDENS).
if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp AND TARGET midigenesis)
    # MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
    mg_test_stamp_command(cli.r6_journeys _mg_stamped_cmd ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMCP=$<TARGET_FILE:midigenesis_ws_mcp>"
                "-DLEGACY=$<TARGET_FILE:midigenesis>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_journeys"
                -P "${PROJECT_SOURCE_DIR}/tests/journeys/journeys.cmake")
    add_test(NAME cli.r6_journeys COMMAND ${_mg_stamped_cmd})
    set_tests_properties(cli.r6_journeys PROPERTIES PASS_REGULAR_EXPRESSION "r6_journeys: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-702: `studio album arc` on fixture albums with known best and worst orders (score, percentile, orders
# compared, golden result.arc, byte-identical reruns, no profile chosen, refusals); midigenesis_ws only (album commands
# need a persistent project), so the test is not registered in the Qt-free core build.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_studio_album_arc
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/album_arc"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_studio_album_arc"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/album_arc/r6_studio_album_arc.cmake")
    set_tests_properties(cli.r6_studio_album_arc PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_album_arc: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2673: --suggest-order and a recorded execution with a separate clean rerun.
    add_test(NAME cli.album_arc_recorded_rerun
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/album_arc"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_arc_recorded_rerun"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/album_arc/album_arc_recorded_rerun.cmake")
    set_tests_properties(cli.album_arc_recorded_rerun PROPERTIES PASS_REGULAR_EXPRESSION "album_arc_recorded_rerun: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2667: `studio album timbre` statuses, refusals and rerun identity (values: core.album_timbre_consistency).
    add_test(NAME cli.album_timbre
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/album_arc"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_timbre"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/album_arc/album_timbre.cmake")
    set_tests_properties(cli.album_timbre PROPERTIES PASS_REGULAR_EXPRESSION "album_timbre: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-703: `studio album motif-map` (mapped with coverage, band and verdict; occurrences with place; no_motifs;
# refusals; byte-identical rerun); midigenesis_ws only.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_album_motif_map
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_album_motif_map"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif/r6_album_motif_map.cmake")
    set_tests_properties(cli.r6_album_motif_map PROPERTIES PASS_REGULAR_EXPRESSION "r6_album_motif_map: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-1264, MG-1270, MG-1233: the report blocks of `studio analyze --all` (bar repetition of leads, theme check, groove
# baselines) on a planted eight-bar plan (cmake -P, offline).
if(TARGET midigenesis_ws)
    add_test(NAME cli.studio_analyze_reports
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_analyze_reports"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_analyze_reports.cmake")
    set_tests_properties(cli.studio_analyze_reports PROPERTIES PASS_REGULAR_EXPRESSION "studio_analyze_reports: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2996: `studio analyze --all --trace FILE` on charts exported with their occurrence sidecar (marked repeats, loop-filled leads).
if(TARGET midigenesis AND TARGET midigenesis_ws)
    foreach(_mg2996 "ac01_marked_repeat_not_penalised;marked" "ac03_loop_filled_flagged;loop")
        list(GET _mg2996 0 _mg2996_name)
        list(GET _mg2996 1 _mg2996_mode)
        add_test(NAME backlog.mg_2996.${_mg2996_name}
            COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMODE=${_mg2996_mode}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_analyze_trace_${_mg2996_mode}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_analyze_trace.cmake")
        set_tests_properties(backlog.mg_2996.${_mg2996_name} PROPERTIES PASS_REGULAR_EXPRESSION "studio_analyze_trace: OK ${_mg2996_mode}" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-1724: `studio album create --tracks N / --track-titles` writes the bible and the planned track list in one command.
if(TARGET midigenesis_ws)
    add_test(NAME backlog.cap_0265.ac01_run_album_bible_track_list_request
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DSONG=${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl"
                "-DALBUM=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif/fixtures/album-tune.json"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_album_create_tracks"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_album_create_tracks.cmake")
    set_tests_properties(backlog.cap_0265.ac01_run_album_bible_track_list_request PROPERTIES PASS_REGULAR_EXPRESSION "studio_album_create_tracks: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-1234: `studio album links` on planted albums (above and within chance, held-out bible motif, not_measured, refusals,
# byte-identical rerun); midigenesis_ws only, like the other album commands.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_album_links
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DALBUMS=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif/fixtures" "-DSONGS=${MG_FIXTURE_DIR}/r6/main/songs"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_album_links"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_album_links.cmake")
    set_tests_properties(cli.studio_album_links PROPERTIES PASS_REGULAR_EXPRESSION "studio_album_links: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2204: `studio album cue-sheet` and `studio album transition` (cue rows and gaps, CSV, transition window and files,
# byte-identical reruns, refusals, the album unchanged); midigenesis_ws only, like the other album commands.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DALBUM=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif/fixtures/album-empty-bible.json"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_cues"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/album_cues/album_cues.cmake")
    set_tests_properties(backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview PROPERTIES PASS_REGULAR_EXPRESSION "album_cues: OK"
        TIMEOUT 600 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-746: `studio album duplicates` (flagged copy pair, clear with masked motif uses, too_few_songs, refusals,
# byte-identical rerun, source check of the guard files); midigenesis_ws only.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_album_duplicates
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates"
                "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_album_duplicates"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates/r6_album_duplicates.cmake")
    set_tests_properties(cli.r6_album_duplicates PROPERTIES PASS_REGULAR_EXPRESSION "r6_album_duplicates: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3338: `studio album reprise` and the marks that `studio album duplicates` checks against the notes.
    add_test(NAME cli.album_reprise_marks
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_reprise"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates/album_reprise.cmake")
    set_tests_properties(cli.album_reprise_marks PROPERTIES PASS_REGULAR_EXPRESSION "album_reprise: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2704: `studio album duplicates --controls` (default output unchanged, controls section, read-only, rerun).
    add_test(NAME cli.album_dup_controls
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates"
                "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_dup_controls"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates/album_dup_controls.cmake")
    set_tests_properties(cli.album_dup_controls PROPERTIES PASS_REGULAR_EXPRESSION "album_dup_controls: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-767: the studio auto group (run arms and inspection, exit codes, every ending, 10-run batch under the offline probe,
# no promotion); midigenesis_ws, the Qt-free host for its refusal and mg_repo_check for the probe.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET mg_repo_check)
    foreach(_mg767_mode run exit_codes batch outcomes no_promote)
        add_test(NAME cli.r6_auto_${_mg767_mode}
            COMMAND ${CMAKE_COMMAND} "-DMODE=${_mg767_mode}" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                    "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DRC_EXE=$<TARGET_FILE:mg_repo_check>"
                    "-DFIXTURES=${MG_FIXTURE_DIR}" "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/cli" "-DROOT=${PROJECT_SOURCE_DIR}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_auto_${_mg767_mode}"
                    -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/cli/auto_cli.cmake")
        set_tests_properties(cli.r6_auto_${_mg767_mode} PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_${_mg767_mode}: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-2720 (extends MG-767) backlog.r8_447.ac01: `studio auto revise`, the product entry point of the MG-682 bounded
# revision loop; backlog.r8_447.ac02: the whole studio auto command/exit matrix never moves main or records a promote.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mg2720_mode ac01 ac02)
        add_test(NAME backlog.r8_447.${_mg2720_mode}
            COMMAND ${CMAKE_COMMAND} "-DMODE=${_mg2720_mode}" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                    "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                    "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/cli" "-DROOT=${PROJECT_SOURCE_DIR}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_447_${_mg2720_mode}"
                    -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/cli/auto_revise.cmake")
        set_tests_properties(backlog.r8_447.${_mg2720_mode} PROPERTIES PASS_REGULAR_EXPRESSION "auto_revise_${_mg2720_mode}: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4158 backlog.mg4158.ac01..ac04: `studio auto revise` starts from the song on main (hand edit, seed, locks and
# settings kept; refusals before any work), each with its planted fault (the old seed 1 start).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mg4158_mode ac01 ac02 ac03 ac04)
        add_test(NAME backlog.mg4158.${_mg4158_mode}
            COMMAND ${CMAKE_COMMAND} "-DMODE=${_mg4158_mode}" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                    "-DHERE=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/cli" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4158_${_mg4158_mode}"
                    -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/cli/auto_revise_start.cmake")
        set_tests_properties(backlog.mg4158.${_mg4158_mode} PROPERTIES PASS_REGULAR_EXPRESSION "auto_revise_start_${_mg4158_mode}: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4159 backlog.mg4159.ac01..ac04: a merge brings or names a changed chord, section energy and setting (whole song,
# --bars, --track), both-side changes are conflicts or named, and a merge that takes nothing is refused; planted faults inside.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mg4159_mode ac01 ac02 ac03 ac04)
        add_test(NAME backlog.mg4159.${_mg4159_mode}
            COMMAND ${CMAKE_COMMAND} "-DMODE=${_mg4159_mode}" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4159_${_mg4159_mode}" -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/branch/merge_drops.cmake")
        set_tests_properties(backlog.mg4159.${_mg4159_mode} PROPERTIES PASS_REGULAR_EXPRESSION "merge_drops_${_mg4159_mode}: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4841: the song's own plan again over every kind of lock, and refusals that name the lock.
mg_test_program(mg_core_tests mg4841_same_plan_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/mg4841_same_plan_check.cpp")
target_link_libraries(mg4841_same_plan_check PRIVATE mg_core mg_test_harness)
target_include_directories(mg4841_same_plan_check PRIVATE "${MG_TEST_HARNESS_DIR}")
mg_apply_flags(mg4841_same_plan_check)
add_test(NAME core.mg4841.same_plan_rule COMMAND mg_core_tests mg4841_same_plan_check rule)
set_tests_properties(core.mg4841.same_plan_rule PROPERTIES PASS_REGULAR_EXPRESSION "mg4841_same_plan_check rule: OK" TIMEOUT 300)
if(TARGET midigenesis_ws)
    add_test(NAME cli.mg4841.same_plan_commands COMMAND mg_core_tests mg4841_same_plan_check commands
        $<TARGET_FILE:midigenesis_ws> "${CMAKE_CURRENT_BINARY_DIR}/mg4841_commands")
    set_tests_properties(cli.mg4841.same_plan_commands PROPERTIES PASS_REGULAR_EXPRESSION "mg4841_same_plan_check commands: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4263 backlog.mg4263.ac01, ac02, ac04 to ac07: a merge limited to a track or bars keeps the rest of the draft mergeable and
# names it; a missing track or bars and a merge that takes nothing give the real reason; planted faults inside.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mg4263_mode ac01 ac02 ac04 ac05 ac06 ac07)
        add_test(NAME backlog.mg4263.${_mg4263_mode}
            COMMAND ${CMAKE_COMMAND} "-DMODE=${_mg4263_mode}" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4263_${_mg4263_mode}" -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/branch/merge_rest.cmake")
        set_tests_properties(backlog.mg4263.${_mg4263_mode} PROPERTIES PASS_REGULAR_EXPRESSION "merge_rest_${_mg4263_mode}: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4112: a song with a plan and locked bars takes two drafts; bars locked never, before or after the drafts were made.
if(TARGET midigenesis_ws)
    foreach(_mg4112_song mgl mgproj)
        foreach(_mg4112_lock never before after)
            set(_mg4112_name backlog.mg4112.locked_bars_merge_${_mg4112_song}_${_mg4112_lock})
            add_test(NAME ${_mg4112_name}
                COMMAND ${CMAKE_COMMAND} "-DSONG=${_mg4112_song}" "-DLOCK=${_mg4112_lock}" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4112_${_mg4112_song}_${_mg4112_lock}" -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/branch/merge_locked_bars.cmake")
            set_tests_properties(${_mg4112_name} PROPERTIES PASS_REGULAR_EXPRESSION "merge_locked_bars: OK" TIMEOUT 300
                ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        endforeach()
    endforeach()
    add_test(NAME backlog.mg4112.plan_apply_locked_bars
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4112_plan_apply"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/plan/plan_apply_locked_bars.cmake")
    set_tests_properties(backlog.mg4112.plan_apply_locked_bars PROPERTIES PASS_REGULAR_EXPRESSION "plan_apply_locked_bars: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4351: two licence declarations written by the program are still listed after a changed plan was applied.
    add_test(NAME backlog.mg_4351.ac01_studio_plan_apply
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4351_plan_apply"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/plan/plan_apply_keeps_rights.cmake")
    set_tests_properties(backlog.mg_4351.ac01_studio_plan_apply PROPERTIES PASS_REGULAR_EXPRESSION "plan_apply_keeps_rights: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4479: a track is locked by its name or id:N, and "2nd Guitar" is never track 2.
if(TARGET midigenesis_ws)
    add_test(NAME cli.studio_lock_by_name_mg4479
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4479_lock_by_name"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/edit/lock_by_name.cmake")
    set_tests_properties(cli.studio_lock_by_name_mg4479 PROPERTIES PASS_REGULAR_EXPRESSION "lock_by_name: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-1256 / MG-1257: `studio auto run --novelty-guard on|off` (archive rows with novelty, absent = result unchanged, bad
# value exit 2) and `studio auto curve` points with regressions_refused, on the MG-758 mock scripts.
if(TARGET midigenesis_ws)
    set(_mg_auto_scripts "${MG_AUTONOMY_TEST_DIR}/scripts")  # defined in tests/core/CMakeLists.txt
    foreach(_mg_auto_check auto_novelty_guard auto_regressions_refused auto_loop_counts)  # MG-1958: auto_loop_counts
        add_test(NAME cli.${_mg_auto_check}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DSCRIPTS=${_mg_auto_scripts}"
                    "-DTIE=${MG_FIXTURE_DIR}/mg4124/novelty_tie_repair.json"  # MG-4124: read by auto_novelty_guard only
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/${_mg_auto_check}" -P "${PROJECT_SOURCE_DIR}/tests/cli/${_mg_auto_check}.cmake")
        set_tests_properties(cli.${_mg_auto_check} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg_auto_check}: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-2715 (group 4 end-to-end, brief 3b): `studio auto run --stop {revision_cap, fresh_samples}` through the binary, the
# stored log read back by a new process, a restart and a refused setting.
if(TARGET midigenesis_ws)
    add_test(NAME cli.group4.auto_fresh_end_to_end
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DSCRIPTS=${MG_AUTONOMY_TEST_DIR}/scripts"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/group4_auto_fresh" -P "${PROJECT_SOURCE_DIR}/tests/cli/group4/auto_fresh_end_to_end.cmake")
    set_tests_properties(cli.group4.auto_fresh_end_to_end PROPERTIES PASS_REGULAR_EXPRESSION "auto_fresh_end_to_end: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4274: best of n names the engine that played, for each version and for the winner.
if(TARGET midigenesis_ws)
    add_test(NAME cli.auto_engine_swaps
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/auto_engine_swaps"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/auto_engine_swaps.cmake")
    set_tests_properties(cli.auto_engine_swaps PROPERTIES PASS_REGULAR_EXPRESSION "auto_engine_swaps: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4278: every command that makes notes names the engine that played; without a swap it says 0 or nothing.
if(TARGET midigenesis_ws AND TARGET midigenesis)
    add_test(NAME cli.engine_swaps_commands
        COMMAND ${CMAKE_COMMAND} "-DMID=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/engine_swaps_commands" -P "${PROJECT_SOURCE_DIR}/tests/cli/engine_swaps_commands.cmake")
    set_tests_properties(cli.engine_swaps_commands PROPERTIES PASS_REGULAR_EXPRESSION "engine_swaps_commands: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-768: `studio auto album` (clean album satisfied twice, scripted seam repair, exit codes, main unchanged).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_auto_album
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_auto_album" -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album/auto_album_cli.cmake")
    set_tests_properties(cli.r6_auto_album PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_album: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4262: a song text that gives no song refuses the album run; warnings of the compiler reach the four replies.
    add_test(NAME cli.album_names_real_songs
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_names_real_songs"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/album_names_real_songs.cmake")
    set_tests_properties(cli.album_names_real_songs PROPERTIES PASS_REGULAR_EXPRESSION "album_names_real_songs: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4264: five replies name what is missing (left-out tracks, a silent listed part, unused words, a plan without its fill, a part without music).
    add_test(NAME cli.small_messages
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWRITER=$<TARGET_FILE:mg_core_tests>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/small_messages" "-DROOT=${PROJECT_SOURCE_DIR}" -P "${PROJECT_SOURCE_DIR}/tests/cli/small_messages.cmake")
    set_tests_properties(cli.small_messages PROPERTIES PASS_REGULAR_EXPRESSION "small_messages: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1111: `studio auto album` stores its album (revision 1, then 2 on the same project; album check, duplicates and
    # export read it; track sources are the run's track branch ids; the accepted repair branch for seam-1-2).
    add_test(NAME cli.auto_album_saves_album
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/auto_album_saves_album"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/auto_album_saves_album.cmake")
    set_tests_properties(cli.auto_album_saves_album PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4154 (research reading 2): song values the album cannot hold are left out and named, so `studio auto album`
    # finishes; a song without a plan is read with its own key, never the planned key as measured (planted faults).
    add_test(NAME cli.album_song_values_hold
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_song_values_hold"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/album_song_values_hold.cmake")
    set_tests_properties(cli.album_song_values_hold PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1137: `studio auto log --album-run N` reads album run N (selector refusals, song/album runs both numbered 1, catalog).
    add_test(NAME cli.auto_log_album_run
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/auto_log_album_run"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/auto_log_album_run.cmake")
    set_tests_properties(cli.auto_log_album_run PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2832: a second command reads the first command's exact persisted album (separate processes, a copy of the
    # project folder, a later run leaves --album T1 unchanged).
    add_test(NAME cli.auto_album_persisted_handoff
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/auto_album_persisted_handoff"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/auto_album_persisted_handoff.cmake")
    set_tests_properties(cli.auto_album_persisted_handoff PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2938: two drafts of the same main reviewed by album token (ordered tracks, draft branches, pairs), main unchanged.
    add_test(NAME cli.album_draft_review
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/album_draft_review"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/album_draft_review.cmake")
    set_tests_properties(cli.album_draft_review PROPERTIES PASS_REGULAR_EXPRESSION "album_draft_review: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2833: reload an album run's log by the run id the project stored (album record, branch list), on a copy of the
    # project folder and on the original; records and step kinds equal the first read.
    add_test(NAME cli.auto_log_album_reload
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/auto_log_album_reload"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/auto_log_album_reload.cmake")
    set_tests_properties(cli.auto_log_album_reload PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2824: an album run leaves `auto log --run 1` byte for byte as it was (JSON and text); the album run has its own
    # route (--album-run) and the song route stays a song route; the catalogue keeps both selectors.
    add_test(NAME cli.auto_log_run_compat
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/auto_log_run_compat"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/auto_album/auto_log_run_compat.cmake")
    set_tests_properties(cli.auto_log_run_compat PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-765: `studio album sequence` (stored relation plan, profile, nothing_to_order, refusals, album unchanged,
# byte-identical rerun); midigenesis_ws only.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r6_album_sequence
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DPLANS=${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_relations/albums"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r6_album_sequence"
                -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_sequence/r6_album_sequence.cmake")
    set_tests_properties(cli.r6_album_sequence PROPERTIES PASS_REGULAR_EXPRESSION "r6_album_sequence: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-917 (the platform plan G3): `studio smf dump|diff|write` on both hosts against the Python oracle values (development inputs
# only; real-studio fixtures regenerated and key presence checked, condition 9).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mode smf write)
        if(_mode STREQUAL "smf")
            set(_name cli.r7_smf)
        else()
            set(_name cli.r7_smf_write)
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                    "-DRUNNER=$<TARGET_FILE:mg_core_tests>" "-DREPO=${PROJECT_SOURCE_DIR}" "-DMODE=${_mode}"
                    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_smf_${_mode}"
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/smf/smf_cli.cmake")
        set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "r7_smf_cli: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-3437: `studio smf diff --target TRACK:BARS` counts note changes outside and inside the bars (synthetic songs).
if(TARGET midigenesis_ws)
    add_test(NAME cli.mg_3437.smf_diff_target
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg_3437_smf_diff_target"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/smf/smf_diff_target.cmake")
    set_tests_properties(cli.mg_3437.smf_diff_target PROPERTIES PASS_REGULAR_EXPRESSION "smf_diff_target: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-913 (the platform plan G6): `studio corpus` on both hosts against corpus.py outputs on planted roots and a synthetic seal
# stand-in in a planted git repository (never the sealed holdout). holdout-verify runs read-only git queries (git on
# PATH); the planted repository is made with the same git.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    find_package(Git QUIET)
    set(_mg_r7_git_dir "")
    if(GIT_EXECUTABLE)
        get_filename_component(_mg_r7_git_dir "${GIT_EXECUTABLE}" DIRECTORY)
    endif()
    foreach(_mode corpus holdout)
        if(_mode STREQUAL "corpus")
            set(_name cli.r7_corpus)
        else()
            set(_name cli.r7_corpus_holdout_verify)
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                    "-DREPO=${PROJECT_SOURCE_DIR}" "-DMODE=${_mode}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_corpus_${_mode}"
                    "-DGIT=${GIT_EXECUTABLE}" -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/corpus/corpus_cli.cmake")
        set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "r7_corpus_cli: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}${_mg_r7_git_dir}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
    # MG-1022 (the refactor plan F07-4, refactor group F07-AC04 part): the six research readers work in a root without docs/ from explicit
    # inputs (reference-equal to the old docs locations), refuse a missing input by name and ignore the old docs files.
    add_test(NAME cli.r8_explicit_inputs
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_explicit_inputs"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/r8_explicit_inputs.cmake")
    set_tests_properties(cli.r8_explicit_inputs PROPERTIES PASS_REGULAR_EXPRESSION
        "r8_explicit_inputs: OK \\(6/6 equal, 9/9 refused by name, 1/1 docs default ignored\\)" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    # MG-1020 (the refactor plan F07-5, refactor group F07-AC05 and AC04 product subset): install into a path with spaces and into one with spaces
    # and non-ASCII characters; each installed CLI generates (equal to the build tree) and exports from an unrelated folder
    # with an OS-only search path; no docs read; a planted docs input is caught. Scratch folder only.
    if(TARGET midigenesis)
        add_test(NAME cli.r8_install_tree_offline
            COMMAND ${CMAKE_COMMAND} "-DBUILD=${PROJECT_BINARY_DIR}" "-DCLI=$<TARGET_FILE:midigenesis>" "-DCONFIG=$<CONFIG>"
                    "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_install_tree"
                    -P "${PROJECT_SOURCE_DIR}/tests/r8/install/install_tree.cmake")
        set_tests_properties(cli.r8_install_tree_offline PROPERTIES PASS_REGULAR_EXPRESSION
            "r8_install_tree: OK \\(2/2 scripts unchanged, [0-9]+ files installed into 2/2 prefixes, generate equal 2/2, 4/4 runs docs-free, planted 2/2 caught\\)"
            TIMEOUT 1800
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endif()
    # MG-1019 (the refactor plan F07-2): the taxonomy's default registry is resources/mgl/diagnostics.json and a malformed
    # registry is refused (corpus.registry); planted corpus root copied to WORK, never the holdout.
    add_test(NAME cli.r8_corpus_registry_refusal
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_corpus_registry_refusal" -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/corpus/registry_refusal.cmake")
    set_tests_properties(cli.r8_corpus_registry_refusal PROPERTIES PASS_REGULAR_EXPRESSION "r8_corpus_registry_refusal: OK \\(3/3 malformed registries refused, 1/1 canonical registry accepted\\)" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-918 (the platform plan G3): `studio mgl ablate` and `studio plan set` on both hosts against E02/E03 texts (development,
# synthetic and planted plans; real-output fixture regenerated and key presence checked, condition 9).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    foreach(_mode ablate set)
        if(_mode STREQUAL "ablate")
            set(_name cli.r7_mgl_ablate)
        else()
            set(_name cli.r7_plan_set)
        endif()
        add_test(NAME ${_name}
            COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                    "-DREPO=${PROJECT_SOURCE_DIR}" "-DMODE=${_mode}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_plan_${_mode}"
                    -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/plan/check/plan_cli.cmake")
        set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "r7_plan_cli: OK" TIMEOUT 900
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-919 (the platform plan G3): `studio lab control` and `studio lab perturb` on both hosts against E59/E64/E02 bytes (real-studio
# development songs and synthetic songs; real-output fixture regenerated and key presence checked, condition 9).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r7_lab_control
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DREPO=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_lab_control"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/studio/lab/check/lab_cli.cmake")
    set_tests_properties(cli.r7_lab_control PROPERTIES PASS_REGULAR_EXPRESSION "r7_lab_cli: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-1235: the shared-bible and the independent experiment arm of `studio auto album`.
if(TARGET midigenesis_ws)
    add_test(NAME cli.auto_album_bible_arm
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/auto_album_bible_arm" -P "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album/auto_album_bible_arm.cmake")
    set_tests_properties(cli.auto_album_bible_arm PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-2072 (AC-4): `--drum-feel` on `mgl compile` (cmake -P; exit code). Written and compiled, not run.
if(TARGET midigenesis)
    add_test(NAME cli.mgl_drum_feel_flag
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mgl_drum_feel_flag"
                -P "${PROJECT_SOURCE_DIR}/tests/cli/drum_feel_flag.cmake")
    set_tests_properties(cli.mgl_drum_feel_flag PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mgl_drum_feel_flag: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3592: `studio proof-d record` on a synthetic project (rows, counts, over-cap report, stop rule, refusals; offline).
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.proof_d_record
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DFIX=${PROJECT_SOURCE_DIR}/tests/fixtures/proof_d/record"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/proof_d_record" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/proof_d_record.cmake")
    set_tests_properties(cli.proof_d_record PROPERTIES PASS_REGULAR_EXPRESSION "proof_d_record: OK" TIMEOUT 300)
endif()
# MG-3608: `studio audibility check|plan|receipt` end to end on synthetic inputs (simulated render; no REAPER).
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.audibility
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DTESTS=$<TARGET_FILE:mg_core_tests>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/au" "-DPROBE_LUA=${PROJECT_SOURCE_DIR}/tools/daw/audibility_probe.lua"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/audibility.cmake")
    set_tests_properties(cli.audibility PROPERTIES PASS_REGULAR_EXPRESSION "audibility: OK" TIMEOUT 300)
endif()

# MG-3591: `midigenesis export FILE --out OUT.mid --ports N`: the channel plan on the 32-lane song, one port refused with no file,
# three ports written as OUT-port1..3.mid with the report, usage errors.
add_test(NAME cli.export_ports COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DDUMP=$<TARGET_FILE:mg_core_tests>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_ports" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/export_ports.cmake")
set_tests_properties(cli.export_ports PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "export_ports: OK")
# MG-4754: a port file never replaces the input, an older one is named, and the port files are written together or not at all.
add_test(NAME cli.export_ports_keep COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DDUMP=$<TARGET_FILE:mg_core_tests>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/export_ports_keep" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/export_ports_keep.cmake")
set_tests_properties(cli.export_ports_keep PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "export_ports_keep: OK")
# MG-4755: no command replaces a file it reads, under any spelling of its name.
add_test(NAME cli.output_never_input COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DCORE=$<$<TARGET_EXISTS:midigenesis_studio_core>:$<TARGET_FILE:midigenesis_studio_core>>"
    "-DTABLE=${CMAKE_CURRENT_SOURCE_DIR}/cli/output_never_input.tsv"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/output_never_input" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/output_never_input.cmake")
set_tests_properties(cli.output_never_input PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "output_never_input: OK")
# MG-5327: no command puts MIDI over a project, a plan or a chart.
add_test(NAME cli.midi_over_song COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> "-DFIXTURES=${MG_FIXTURE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/midi_over_song" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/midi_over_song.cmake")
set_tests_properties(cli.midi_over_song PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "midi_over_song: OK")
# MG-5008: a line with --dry-run writes nothing; an option without effect is refused.
add_test(NAME cli.practice_run COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DCORE=$<$<TARGET_EXISTS:midigenesis_studio_core>:$<TARGET_FILE:midigenesis_studio_core>>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/practice_run" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/practice_run.cmake")
set_tests_properties(cli.practice_run PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "practice_run: OK")
# MG-4870: a number typed as an option is read whole or refused; a song's folder is known under every spelling of its name.
add_test(NAME cli.option_numbers_mg COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DPART=mg
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/option_numbers_mg" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/option_numbers.cmake")
set_tests_properties(cli.option_numbers_mg PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "option_numbers mg: OK")
if(TARGET midigenesis_ws)
    add_test(NAME cli.option_numbers_ws COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_ws> -DPART=ws
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/option_numbers_ws" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/option_numbers.cmake")
    add_test(NAME cli.song_folder_spellings COMMAND ${CMAKE_COMMAND} -DWS=$<TARGET_FILE:midigenesis_ws>
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/song_folder_spellings" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/song_folder_spellings.cmake")
    # MG-4868: instruments, banks and MIDI ports of a file through import and export.
    add_test(NAME cli.midi_instruments_kept COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DWS=$<TARGET_FILE:midigenesis_ws>
        -DCORE=$<TARGET_FILE:mg_core_tests> "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/midi_instruments_kept"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/midi_instruments_kept.cmake")
    set_tests_properties(cli.midi_instruments_kept PROPERTIES PASS_REGULAR_EXPRESSION "midi_instruments_kept: OK")
    # MG-4869: small losses named by an import; a folder name that the system changes is refused before anything is made.
    add_test(NAME cli.small_losses_ws COMMAND ${CMAKE_COMMAND} -DCORE=$<TARGET_FILE:mg_core_tests> -DEXE=$<TARGET_FILE:midigenesis>
        -DWS=$<TARGET_FILE:midigenesis_ws> "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/small_losses_ws" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/small_losses.cmake")
    set_tests_properties(cli.small_losses_ws PROPERTIES PASS_REGULAR_EXPRESSION "small_losses: OK")
    set_tests_properties(cli.option_numbers_ws PROPERTIES PASS_REGULAR_EXPRESSION "option_numbers ws: OK")
    set_tests_properties(cli.song_folder_spellings PROPERTIES PASS_REGULAR_EXPRESSION "song_folder_spellings: OK")
    set_tests_properties(cli.option_numbers_ws cli.song_folder_spellings cli.midi_instruments_kept cli.small_losses_ws PROPERTIES TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-4869: small losses named by `midigenesis export` and `chart-import`.
add_test(NAME cli.small_losses COMMAND ${CMAKE_COMMAND} -DCORE=$<TARGET_FILE:mg_core_tests> -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/small_losses" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/small_losses.cmake")
set_tests_properties(cli.small_losses PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "small_losses: OK")
# MG-4759: `mgl patch` and `mgl fill` replace the plan and the project together or not at all.
add_test(NAME cli.mgl_pair_together COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mgl_pair_together" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_pair_together.cmake")
set_tests_properties(cli.mgl_pair_together PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "mgl_pair_together: OK")
# MG-4846: a failed second file puts the first one back, one test for each command that writes several files.
foreach(_mg_route chart-import midi-export recipes preview)
    string(REPLACE "-" "_" _mg_route_name "${_mg_route}")  # test names hold no hyphen (the gate's core-step list)
    add_test(NAME cli.second_file_first_back_${_mg_route_name} COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DROUTE=${_mg_route}
        "-DRECIPE=${MG_FIXTURE_DIR}/recipes/custom_valid.json" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/second_file_first_back_${_mg_route}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/second_file_first_back.cmake")
    set_tests_properties(cli.second_file_first_back_${_mg_route_name} PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "second_file_first_back: OK")
endforeach()
# MG-2205: the role-to-instrument routing dictionary at MIDI export (written when missing, edited, used, refusals).
add_test(NAME backlog.cap_0564.ac01_role_to_instrument_routing_dictionary COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis>
    -DDUMP=$<TARGET_FILE:mg_core_tests> "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/routing_dictionary" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/routing_dictionary.cmake")
set_tests_properties(backlog.cap_0564.ac01_role_to_instrument_routing_dictionary PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "routing_dictionary: OK")
# MG-3609: `midigenesis memory` (title memory and 9A rotation) end to end on synthetic digests.
add_test(NAME cli.memory COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/memory_cli"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/memory_cli.cmake")
set_tests_properties(cli.memory PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "memory_cli: OK")
# MG-3629..3633: `midigenesis lifecycle` (run, status, cancel, inspect, report, credit) on synthetic observations.
add_test(NAME cli.experiment_lifecycle COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/lifecycle_cli"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/lifecycle_cli.cmake")
set_tests_properties(cli.experiment_lifecycle PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "lifecycle_cli: OK")

# MG-3656 cli.factory_cli_route: `midigenesis_ws factory` over the Claude Code CLI route with the fake claude (absolute
# path; every record a mock; no model, no connection) and `midigenesis factory` refusing the cli route (exit 7).
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli AND TARGET midigenesis)
    mg_test_program(mg_qt_tests factory_cli_route cli/factory/test_factory_cli_route.cpp)
    # MG-3719: the in-process cases call the invoker, the CLI provider and the factory transmit check (mg_qtsupport).
    target_link_libraries(factory_cli_route PRIVATE mg_ws_cli mg_qtsupport Qt6::Core)  # MG-4816: the command line's own look for Claude Code
    target_compile_definitions(factory_cli_route PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_CLI_EXE="$<TARGET_FILE:midigenesis>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_FAKE_CLAUDE_PROGRAM="fake_claude_cli" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_cli_route)
    add_dependencies(factory_cli_route midigenesis_ws midigenesis)
    add_test(NAME cli.factory_cli_route COMMAND mg_qt_tests factory_cli_route)
    set_tests_properties(cli.factory_cli_route PROPERTIES PASS_REGULAR_EXPRESSION "factory_cli_route: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3769 cli.factory_auto_usage: `factory run|rerun|interleave --auto-usage` with the fake's planted usage report
    # (AC-1..AC-5: reader-settled sends, the 100% weekly stop (MG-3907) and five-hour pause, failures pause, no flag no read, credentials
    # canaries untouched). Synthetic only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_auto_usage cli/factory/test_factory_auto_usage.cpp)
    target_link_libraries(factory_auto_usage PRIVATE mg_core Qt6::Core)  # MG-4108: the test writes and reads the shared usage file
    target_compile_definitions(factory_auto_usage PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_CLI_EXE="$<TARGET_FILE:midigenesis>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_auto_usage)
    add_dependencies(factory_auto_usage midigenesis_ws midigenesis)
    add_test(NAME cli.factory_auto_usage COMMAND mg_qt_tests factory_auto_usage)
    set_tests_properties(cli.factory_auto_usage PROPERTIES PASS_REGULAR_EXPRESSION "factory_auto_usage: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4562 cli.factory_unsaved_two_jobs: `factory run --auto-usage --jobs 2` with cell 1's stream.jsonl blocked and a 5 s
    # after-send reading (the fake's FAKE_CLAUDE_USAGE_DELAY_MS=MS@N): the stop comes first, no send after it. Synthetic only.
    mg_test_program(mg_qt_tests factory_unsaved_two_jobs cli/factory/test_factory_unsaved_two_jobs.cpp)
    target_link_libraries(factory_unsaved_two_jobs PRIVATE Qt6::Core)
    target_compile_definitions(factory_unsaved_two_jobs PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_unsaved_two_jobs)
    add_dependencies(factory_unsaved_two_jobs midigenesis_ws)
    add_test(NAME cli.factory_unsaved_two_jobs COMMAND mg_qt_tests factory_unsaved_two_jobs)
    set_tests_properties(cli.factory_unsaved_two_jobs PROPERTIES PASS_REGULAR_EXPRESSION "factory_unsaved_two_jobs: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-5223 cli.factory_stop_during_usage: a STOP file written while the first usage reading of `factory run --auto-usage` is under
    # way (the fake's FAKE_CLAUDE_USAGE_WAIT_FILE=PATH@N) keeps every song from starting. Synthetic only.
    mg_test_program(mg_qt_tests factory_stop_during_usage cli/factory/test_factory_stop_during_usage.cpp)
    target_link_libraries(factory_stop_during_usage PRIVATE Qt6::Core)
    target_compile_definitions(factory_stop_during_usage PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_stop_during_usage)
    add_dependencies(factory_stop_during_usage midigenesis_ws)
    add_test(NAME cli.factory_stop_during_usage COMMAND mg_qt_tests factory_stop_during_usage)
    set_tests_properties(cli.factory_stop_during_usage PROPERTIES PASS_REGULAR_EXPRESSION "factory_stop_during_usage: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-5236 cli.factory_usage_lock_leftover: a lock file of the usage readings without an owner, as a runner leaves it that is ended
    # while it takes the lock, stops no later run; a living second program (this test program in another role) keeps its lock. Synthetic only.
    mg_test_program(mg_qt_tests factory_usage_lock_leftover cli/factory/test_factory_usage_lock_leftover.cpp)
    target_link_libraries(factory_usage_lock_leftover PRIVATE Qt6::Core)
    target_compile_definitions(factory_usage_lock_leftover PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_usage_lock_leftover)
    add_dependencies(factory_usage_lock_leftover midigenesis_ws)
    add_test(NAME cli.factory_usage_lock_leftover COMMAND mg_qt_tests factory_usage_lock_leftover)
    set_tests_properties(cli.factory_usage_lock_leftover PROPERTIES PASS_REGULAR_EXPRESSION "factory_usage_lock_leftover: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-5245 cli.factory_held_files: `factory run --auto-usage` while a second program holds the run's files, shortly and for too long, and
    # is ended in between; a late renewal and a takeover in two programs. Synthetic only.
    mg_test_program(mg_qt_tests factory_held_files cli/factory/test_factory_held_files.cpp)
    target_link_libraries(factory_held_files PRIVATE mg_core Qt6::Core)
    target_compile_definitions(factory_held_files PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_held_files)
    add_dependencies(factory_held_files midigenesis_ws)
    add_test(NAME cli.factory_held_files COMMAND mg_qt_tests factory_held_files)
    set_tests_properties(cli.factory_held_files PROPERTIES PASS_REGULAR_EXPRESSION "factory_held_files: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4573 cli.factory_usage_headroom: `factory run --auto-usage` starts no song the five-hour usage left cannot finish (the
    # largest share of one song so far); the pause, weekly 97% sent, the wait for an own song, the wait for the reset, the whole
    # limit, the 85% NOT case and the shared weekly-only reply (ruling 356). Synthetic only.
    mg_test_program(mg_qt_tests factory_usage_headroom cli/factory/test_factory_usage_headroom.cpp)
    target_link_libraries(factory_usage_headroom PRIVATE Qt6::Core)
    target_compile_definitions(factory_usage_headroom PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_usage_headroom)
    add_dependencies(factory_usage_headroom midigenesis_ws)
    add_test(NAME cli.factory_usage_headroom COMMAND mg_qt_tests factory_usage_headroom)
    set_tests_properties(cli.factory_usage_headroom PROPERTIES PASS_REGULAR_EXPRESSION "factory_usage_headroom: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-5323 cli.factory_first_song_alone: with the default number of songs at once the first song is made alone until its use is known; a
    # planned use per song changes that; the program ended and started again. Synthetic only.
    mg_test_program(mg_qt_tests factory_first_song_alone cli/factory/test_factory_first_song_alone.cpp)
    target_link_libraries(factory_first_song_alone PRIVATE Qt6::Core)
    target_compile_definitions(factory_first_song_alone PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_first_song_alone)
    add_dependencies(factory_first_song_alone midigenesis_ws)
    add_test(NAME cli.factory_first_song_alone COMMAND mg_qt_tests factory_first_song_alone)
    set_tests_properties(cli.factory_first_song_alone PROPERTIES PASS_REGULAR_EXPRESSION "factory_first_song_alone: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4810: a run or an interleave that pauses between two songs names the songs sent since its start. Synthetic only.
    mg_test_program(mg_qt_tests factory_songs_sent_before cli/factory/test_factory_songs_sent_before.cpp)
    target_link_libraries(factory_songs_sent_before PRIVATE mg_core Qt6::Core)
    target_compile_definitions(factory_songs_sent_before PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_songs_sent_before)
    add_dependencies(factory_songs_sent_before midigenesis_ws)
    add_test(NAME backlog.mg_4810.pause_names_songs_sent COMMAND mg_qt_tests factory_songs_sent_before)
    set_tests_properties(backlog.mg_4810.pause_names_songs_sent PROPERTIES PASS_REGULAR_EXPRESSION "factory_songs_sent_before: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4462 cli.factory_hold_before_start: each song of a batch asks the login's stored usage hold before it and again right
    # before the program starts (after the program check); extra usage stops, an unreadable state pauses, at both looks. Synthetic only.
    mg_test_program(mg_qt_tests factory_hold_before_start cli/factory/test_factory_hold_before_start.cpp)
    target_link_libraries(factory_hold_before_start PRIVATE mg_core Qt6::Core)  # the test names the login's usage state file
    target_compile_definitions(factory_hold_before_start PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_hold_before_start)
    add_dependencies(factory_hold_before_start midigenesis_ws)
    add_test(NAME cli.factory_hold_before_start COMMAND mg_qt_tests factory_hold_before_start)
    set_tests_properties(cli.factory_hold_before_start PROPERTIES PASS_REGULAR_EXPRESSION "factory_hold_before_start: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3910 cli.factory_reset_wait: `factory run|interleave --auto-usage --wait-for-reset` over the fake Claude program; the
    # planted usage report changes while the run waits. Synthetic only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_reset_wait cli/factory/test_factory_reset_wait.cpp)
    target_link_libraries(factory_reset_wait PRIVATE mg_core Qt6::Core)  # the test writes the shared usage file
    target_compile_definitions(factory_reset_wait PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_reset_wait)
    add_dependencies(factory_reset_wait midigenesis_ws)
    add_test(NAME cli.factory_reset_wait COMMAND mg_qt_tests factory_reset_wait)
    set_tests_properties(cli.factory_reset_wait PROPERTIES PASS_REGULAR_EXPRESSION "factory_reset_wait: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4848 cli.factory_stop_key: Ctrl+C and the end of the console, sent to the real factory commands over the fake Claude
    # program. Each run has a hidden console of its own. Synthetic only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_stop_key cli/factory/test_factory_stop_key.cpp)
    target_link_libraries(factory_stop_key PRIVATE mg_core Qt6::Core)
    target_include_directories(factory_stop_key PRIVATE ${PROJECT_SOURCE_DIR}/src)  # qt/stop_key_child.h
    target_compile_definitions(factory_stop_key PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_stop_key)
    add_dependencies(factory_stop_key midigenesis_ws)
    add_test(NAME cli.factory_stop_key COMMAND mg_qt_tests factory_stop_key)
    set_tests_properties(cli.factory_stop_key PROPERTIES PASS_REGULAR_EXPRESSION "factory_stop_key: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4745 cli.factory_limit_wait: a usage limit in every form through the real factory commands over the fake Claude
    # program: named, waited for, never rerun by itself; older records get a note and stay as they are. Synthetic only.
    mg_test_program(mg_qt_tests factory_limit_wait cli/factory/test_factory_limit_wait.cpp)
    target_link_libraries(factory_limit_wait PRIVATE Qt6::Core)
    target_compile_definitions(factory_limit_wait PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_limit_wait)
    add_dependencies(factory_limit_wait midigenesis_ws)
    add_test(NAME cli.factory_limit_wait COMMAND mg_qt_tests factory_limit_wait)
    set_tests_properties(cli.factory_limit_wait PROPERTIES PASS_REGULAR_EXPRESSION "factory_limit_wait: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4409 cli.factory_rerun_uncertain: `factory rerun` in both programs on a song whose last send has no known end: refused
    # before any program starts, sent once with --pay-again. Synthetic only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_rerun_uncertain cli/factory/test_factory_rerun_uncertain.cpp)
    target_link_libraries(factory_rerun_uncertain PRIVATE Qt6::Core)
    target_compile_definitions(factory_rerun_uncertain PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_CLI_EXE="$<TARGET_FILE:midigenesis>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_rerun_uncertain)
    add_dependencies(factory_rerun_uncertain midigenesis_ws midigenesis)
    add_test(NAME cli.factory_rerun_uncertain COMMAND mg_qt_tests factory_rerun_uncertain)
    set_tests_properties(cli.factory_rerun_uncertain PROPERTIES PASS_REGULAR_EXPRESSION "factory_rerun_uncertain: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3911 cli.factory_config_dir: CLAUDE_CONFIG_DIR through the real factory commands over the fake Claude program, with
    # a planted credentials file that must stay unread. Synthetic only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_config_dir cli/factory/test_factory_config_dir.cpp)
    target_link_libraries(factory_config_dir PRIVATE Qt6::Core)
    target_compile_definitions(factory_config_dir PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_config_dir)
    add_dependencies(factory_config_dir midigenesis_ws)
    add_test(NAME cli.factory_config_dir COMMAND mg_qt_tests factory_config_dir)
    set_tests_properties(cli.factory_config_dir PROPERTIES PASS_REGULAR_EXPRESSION "factory_config_dir: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3909 cli.factory_model_alias: a cli arm naming the alias opus over the fake claude's per-start fixture sequence (the
    # plan line, --model opus, the boundary pause, consent, no resend, the family check) and `factory models` over a
    # planted package. Synthetic only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_model_alias cli/factory/test_factory_model_alias.cpp)
    target_link_libraries(factory_model_alias PRIVATE Qt6::Core)
    target_compile_definitions(factory_model_alias PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>" MG_CLI_EXE="$<TARGET_FILE:midigenesis>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_model_alias)
    add_dependencies(factory_model_alias midigenesis_ws midigenesis)
    add_test(NAME cli.factory_model_alias COMMAND mg_qt_tests factory_model_alias)
    set_tests_properties(cli.factory_model_alias PROPERTIES PASS_REGULAR_EXPRESSION "factory_model_alias: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4674 cli.campaign_stop: a real Ctrl+C for the real program, the resume, and a second Ctrl+C.
    mg_test_program(mg_qt_tests campaign_stop cli/campaign/test_campaign_stop.cpp)
    target_link_libraries(campaign_stop PRIVATE Qt6::Core)
    target_compile_definitions(campaign_stop PRIVATE MG_CLI_EXE="$<TARGET_FILE:midigenesis>" MG_CORE_TESTS="$<TARGET_FILE:mg_core_tests>")
    mg_apply_flags(campaign_stop)
    add_dependencies(campaign_stop midigenesis mg_core_tests)
    add_test(NAME cli.campaign_stop COMMAND mg_qt_tests campaign_stop)
    set_tests_properties(cli.campaign_stop PROPERTIES PASS_REGULAR_EXPRESSION "campaign_stop: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3907 factory.parallel_processes: N = 5 (and 20 when cheap) concurrent `factory run --auto-usage` processes over
    # the fake Claude program, each with its own run folder; every run completes its own cells, nothing is shared or
    # damaged, no network (the fake only, credential variables removed). Synthetic only.
    mg_test_program(mg_qt_tests factory_parallel_processes cli/factory/test_factory_parallel_processes.cpp)
    target_link_libraries(factory_parallel_processes PRIVATE Qt6::Core)
    target_compile_definitions(factory_parallel_processes PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_parallel_processes)
    add_dependencies(factory_parallel_processes midigenesis_ws)
    add_test(NAME factory.parallel_processes COMMAND mg_qt_tests factory_parallel_processes)
    set_tests_properties(factory.parallel_processes PROPERTIES PASS_REGULAR_EXPRESSION "factory_parallel_processes: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3915 cli.factory_cli_effort: the arm's effort reaches Claude Code as `--effort <level>` once its --help lists the
    # flag and level (the fake's help reads as 2.1.355); planted help without either, empty or failing refuses before any
    # send; the exact full argument lists are printed. Synthetic only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_cli_effort cli/factory/test_factory_cli_effort.cpp)
    target_link_libraries(factory_cli_effort PRIVATE mg_qtsupport Qt6::Core)
    target_compile_definitions(factory_cli_effort PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_cli_effort)
    add_dependencies(factory_cli_effort midigenesis_ws)
    add_test(NAME cli.factory_cli_effort COMMAND mg_qt_tests factory_cli_effort)
    set_tests_properties(cli.factory_cli_effort PROPERTIES PASS_REGULAR_EXPRESSION "factory_cli_effort: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4574 cli.factory_plan_argv, cli.factory_argv_mismatch: the plan shows each cell's command-line hash and cell 1's command
    # line; a send whose command line differs from the approved plan starts nothing (the fake route's test-only extra argument).
    mg_test_program(mg_qt_tests factory_plan_argv cli/factory/test_factory_plan_argv.cpp)
    target_link_libraries(factory_plan_argv PRIVATE Qt6::Core mg_core)  # MG-4574: the plan hash rule, read with mg::Json
    target_compile_definitions(factory_plan_argv PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_plan_argv)
    add_dependencies(factory_plan_argv midigenesis_ws)
    foreach(_mg4574 plan mismatch versions)
        if(_mg4574 STREQUAL "plan")
            set(_mg4574_name cli.factory_plan_argv)
        elseif(_mg4574 STREQUAL "versions")
            set(_mg4574_name cli.factory_plan_versions)  # MG-4574 plan version: factory plan and factory interleave
        else()
            set(_mg4574_name cli.factory_argv_mismatch)
        endif()
        add_test(NAME ${_mg4574_name} COMMAND mg_qt_tests factory_plan_argv ${_mg4574})
        set_tests_properties(${_mg4574_name} PROPERTIES PASS_REGULAR_EXPRESSION "factory_plan_argv: OK ${_mg4574}" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-5375: what is said and counted when the planned command line has changed (the fake claude only).
    mg_test_program(mg_qt_tests factory_way_on cli/factory/test_factory_way_on.cpp)
    target_link_libraries(factory_way_on PRIVATE Qt6::Core mg_core mg_ws_cli)
    target_compile_definitions(factory_way_on PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_way_on)
    add_dependencies(factory_way_on midigenesis_ws)
    foreach(_mg5375 IN ITEMS pause:pause advice_followed:advice old_folder:old_folder count:count started_and_failed:failed covers:covers)
        string(REPLACE ":" ";" _mg5375 "${_mg5375}")
        list(GET _mg5375 0 _mg5375_name)
        list(GET _mg5375 1 _mg5375_mode)
        add_test(NAME backlog.mg_5375.${_mg5375_name} COMMAND mg_qt_tests factory_way_on ${_mg5375_mode})
        set_tests_properties(backlog.mg_5375.${_mg5375_name} PROPERTIES PASS_REGULAR_EXPRESSION "factory_way_on: OK ${_mg5375_mode}" TIMEOUT 600
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
    # MG-4698 part 1 cli.factory_job_object_<mode>: a factory call whose job object cannot be made is ended before the
    # request and refused (cli.job_object, not started, the run pauses); a program that ended by itself keeps its result.
    # The job object exists on Windows only. The fake claude only; never the real claude or the network.
    if(WIN32)
        mg_test_program(mg_qt_tests factory_job_object cli/factory/test_factory_job_object.cpp)
        target_link_libraries(factory_job_object PRIVATE Qt6::Core)
        target_compile_definitions(factory_job_object PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
            MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
        mg_apply_flags(factory_job_object)
        add_dependencies(factory_job_object midigenesis_ws)
        foreach(_mg4698 refused ended_itself unchanged)
            add_test(NAME cli.factory_job_object_${_mg4698} COMMAND mg_qt_tests factory_job_object ${_mg4698})
            set_tests_properties(cli.factory_job_object_${_mg4698} PROPERTIES PASS_REGULAR_EXPRESSION "factory_job_object: OK ${_mg4698}"
                TIMEOUT 600
                ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
        endforeach()
    endif()
    # MG-4369 cli.factory_cli_retries: Claude Code's own repeats are counted in the record by error and status, the program
    # gets CLAUDE_CODE_MAX_RETRIES=0 (a value of the person's own is not passed and is named), a network fault is its own
    # class and says what had come back. Made-up streams and the fake claude only; never the real claude or the network.
    mg_test_program(mg_qt_tests factory_cli_retries cli/factory/test_factory_cli_retries.cpp)
    target_link_libraries(factory_cli_retries PRIVATE mg_qtsupport Qt6::Core)
    target_compile_definitions(factory_cli_retries PRIVATE MG_WS_EXE="$<TARGET_FILE:midigenesis_ws>"
        MG_FAKE_CLAUDE="$<TARGET_FILE:mg_core_tests>" MG_CLAUDE_CLI_FIXTURES="${PROJECT_SOURCE_DIR}/tests/fixtures/claude_cli")
    mg_apply_flags(factory_cli_retries)
    add_dependencies(factory_cli_retries midigenesis_ws)
    add_test(NAME cli.factory_cli_retries COMMAND mg_qt_tests factory_cli_retries)
    set_tests_properties(cli.factory_cli_retries PROPERTIES PASS_REGULAR_EXPRESSION "factory_cli_retries: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3684: `studio chart analyze --lead-title` with the pinned industrial lead-lane map (fixture chart, no private data).
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.chart_lead_title
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DCHART=${PROJECT_SOURCE_DIR}/tests/fixtures/chart/industrial-035.mgchart"
                "-DMANIFEST=${PROJECT_SOURCE_DIR}/resources/MANIFEST.json" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/lead_title"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_lead_title.cmake")
    set_tests_properties(cli.chart_lead_title PROPERTIES PASS_REGULAR_EXPRESSION "chart_lead_title: OK" TIMEOUT 300)
endif()
# MG-3706: the range guard on every CLI optimisation path and the `studio range` exit codes (synthetic inputs).
if(TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.range
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DCLI=$<TARGET_FILE:midigenesis>"
                "-DCHART=${PROJECT_SOURCE_DIR}/tests/fixtures/chart/funk-002.mgchart" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/range_cli"
                "-DMIDI=${PROJECT_SOURCE_DIR}/tests/daw/fixtures/fresh_export/song.mid"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/range_cli.cmake")
    set_tests_properties(cli.range PROPERTIES PASS_REGULAR_EXPRESSION "range_cli: OK" TIMEOUT 300)
endif()
# MG-3683: `studio chart calibrate` on a planted list (fixture chart under five titles, no private data).
if(TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.chart_calibrate
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DCLI=$<TARGET_FILE:midigenesis>"
                "-DCHART=${PROJECT_SOURCE_DIR}/tests/fixtures/chart/industrial-035.mgchart" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/chart_calibrate"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_calibrate.cmake")
    set_tests_properties(cli.chart_calibrate PROPERTIES PASS_REGULAR_EXPRESSION "chart_calibrate: OK" TIMEOUT 300)
endif()
# MG-3527: the chart scorer's outputs stay byte-identical to the recording taken before the engine's missing-input
# fallbacks became unknown (fixture and planted charts, no private data). A failure exits non-zero (FATAL_ERROR).
if(TARGET midigenesis_studio_core AND TARGET midigenesis)
    add_test(NAME cli.chart_bytes_mg3527
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DEXE=$<TARGET_FILE:midigenesis>"
                "-DSRC=${PROJECT_SOURCE_DIR}" "-DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/cli/expected/chart_bytes_mg3527"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/chart_bytes_mg3527" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_bytes_mg3527.cmake")
    set_tests_properties(cli.chart_bytes_mg3527 PROPERTIES TIMEOUT 600)
endif()
# Branch fix/cli-chart-faults (MG-4141..4144, MG-4115): the chart exports and written charts of a fixed corpus keep the
# bytes recorded by the base binary (fb5dd0b012); never re-recorded to pass.
if(TARGET midigenesis)
    add_test(NAME cli.cli_faults_bytes
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DSRC=${PROJECT_SOURCE_DIR}"
                "-DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/cli/expected/cli_faults_bytes.tsv"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cli_faults_bytes" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/cli_faults_bytes.cmake")
    set_tests_properties(cli.cli_faults_bytes PROPERTIES PASS_REGULAR_EXPRESSION "cli_faults_bytes: OK" TIMEOUT 600)
endif()
# MG-1647, MG-1648, MG-1649, MG-1129, MG-918, MG-925: commands whose large suites run outside the gate, each once on both hosts.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_small_commands
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_small_commands" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_small_commands.cmake")
    set_tests_properties(cli.studio_small_commands PROPERTIES PASS_REGULAR_EXPRESSION "studio_small_commands: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
# MG-2045: `studio melody motifs --json` lists the figures two parts share (same rhythm, same intervals) under `shared`.
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_melody_motifs_shared
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_melody_motifs_shared"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_melody_motifs_shared.cmake")
    set_tests_properties(cli.studio_melody_motifs_shared PROPERTIES TIMEOUT 300)  # judged by its exit code (FATAL_ERROR on any failure)
endif()
# MG-2416: where a change between two compiled versions lands, through metric_tool localize-change.
if(TARGET midigenesis)  # mg_core_tests is declared later; the generator expression resolves it at build time
    add_test(NAME cli.localize_change_mg2416
        COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DTOOL=$<TARGET_FILE:mg_core_tests>;metric_tool" "-DFIX=${MG_FIXTURE_DIR}/mg2416"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/localize_change_mg2416" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/localize_change_mg2416.cmake")
    set_tests_properties(cli.localize_change_mg2416 PROPERTIES PASS_REGULAR_EXPRESSION "cli.localize_change_mg2416: OK" TIMEOUT 300)
endif()
# MG-3004: the motif report's bar ranges, sections, relatives, static flags, a chosen start and its refusals.
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_melody_motifs_details
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_melody_motifs_details"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_melody_motifs_details.cmake")
    set_tests_properties(cli.studio_melody_motifs_details PROPERTIES PASS_REGULAR_EXPRESSION "cli.studio_melody_motifs_details: OK" TIMEOUT 300)
endif()
# MG-3831: `studio melody recurrence` and `studio edit hook` (themes and the hook read from the notes, the mark, refusals).
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_hook_recurrence
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_hook_recurrence"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_hook_recurrence.cmake")
    set_tests_properties(cli.studio_hook_recurrence PROPERTIES TIMEOUT 300)  # judged by its exit code (FATAL_ERROR on any failure)
endif()
# MG-3743: the 57 presets that existed before industrial_metal and metal generate byte-identical seed-1 MIDI.
add_test(NAME cli.presets_unchanged_mg3743
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DHASHES=${CMAKE_CURRENT_SOURCE_DIR}/cli/expected/presets_unchanged_mg3743/hashes.txt"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/presets_unchanged_mg3743" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/presets_unchanged.cmake")
set_tests_properties(cli.presets_unchanged_mg3743 PROPERTIES PASS_REGULAR_EXPRESSION "presets_unchanged: OK" TIMEOUT 900)
# MG-3762: the kick/bass lock as an edit that never drops a note (midigenesis kick-lock).
add_test(NAME cli.kick_lock_mg3762 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/kick_lock_mg3762"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/kick_lock.cmake")
set_tests_properties(cli.kick_lock_mg3762 PROPERTIES PASS_REGULAR_EXPRESSION "kick_lock: OK" TIMEOUT 300)
# MG-3852: `studio part alternatives --context --context-section N` (the chosen context section, its window, the library's codes).
if(TARGET midigenesis_studio_core)
    # MG-1663: with midigenesis_ws the versions are also stored in a song folder of the test's own.
    set(_mg_ws_arg "")
    if(TARGET midigenesis_ws)
        set(_mg_ws_arg "-DWS=$<TARGET_FILE:midigenesis_ws>")
    endif()
    add_test(NAME cli.studio_part_context_section
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_part_context_section" ${_mg_ws_arg}
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/part/context_section_cli.cmake")
    set_tests_properties(cli.studio_part_context_section PROPERTIES TIMEOUT 600)  # judged by its exit code (FATAL_ERROR on any failure)
    if(TARGET midigenesis_ws)
        set_tests_properties(cli.studio_part_context_section PROPERTIES
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
endif()
# MG-4918: `studio part alternatives --context` with --motif and --register-low/--register-high (MG-1062's options; the codes kept).
if(TARGET midigenesis_studio_core AND TARGET midigenesis_ws)
    add_test(NAME cli.studio_part_motif_register
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_part_motif_register" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/part/motif_register_cli.cmake")
    set_tests_properties(cli.studio_part_motif_register PROPERTIES TIMEOUT 900)  # judged by its exit code (FATAL_ERROR on any failure)
endif()
# MG-2373 (extends MG-209, AC-1) backlog.r8_100.ac01_cli: analyze --drums adds drumReview; the plain output is unchanged.
add_test(NAME backlog.r8_100.ac01_cli
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DWORK=${CMAKE_CURRENT_BINARY_DIR}/analyze_drums
            -P "${PROJECT_SOURCE_DIR}/tests/cli/analyze_drums.cmake")
set_tests_properties(backlog.r8_100.ac01_cli PROPERTIES PASS_REGULAR_EXPRESSION "analyze_drums: OK" TIMEOUT 300)
# MG-4037 (specs/4037-mg-4037-chart-early-note-section-start): a note pushed ahead of its section's first beat by its own
# late belongs to the section's first bar; other notes outside their bars are refused; every fixture exports as before.
mg_test_program(mg_core_tests chart_early_note_check "${PROJECT_SOURCE_DIR}/tests/core_standalone/chart_early_note_check.cpp")
target_link_libraries(chart_early_note_check PRIVATE mg_core)
mg_apply_flags(chart_early_note_check)
add_test(NAME chart.early_note COMMAND mg_core_tests chart_early_note_check all)
set_tests_properties(chart.early_note PROPERTIES PASS_REGULAR_EXPRESSION "chart_early_note_check: OK" TIMEOUT 300)
add_test(NAME chart.early_note_fixtures_identical
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DTABLE=${MG_FIXTURE_DIR}/chart/mg4037/before.tsv" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/chart_early_note_bytes"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/chart_early_note_bytes.cmake")
set_tests_properties(chart.early_note_fixtures_identical PROPERTIES PASS_REGULAR_EXPRESSION "chart_early_note_bytes: OK" TIMEOUT 1200)
# MG-4190: `studio theory check` reports no parallel fifths for crossed parts and no unresolved leading tone for a
# repeated one that resolves; both are counted places (in process through mg_ws_cli).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4190_theory_check_cli cli/ws_provider/test_mg4190_theory_check_cli.cpp)
    target_link_libraries(mg4190_theory_check_cli PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg4190_theory_check_cli PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4190_theory_check_cli)
    foreach(_tc "ac01_theory_check;crossedParts" "ac01_held_note;heldNote" "ac02_theory_check;repeatedLeadingTone"
                "ac03_octave_through_crossing;octaveThroughCrossing" "ac03_unresolved_leading_tone;unresolvedLeadingTone")
        list(GET _tc 0 _tc_name)
        list(GET _tc 1 _tc_slot)
        add_test(NAME backlog.mg_4190.${_tc_name} COMMAND mg_qt_tests mg4190_theory_check_cli ${_tc_slot})
        set_tests_properties(backlog.mg_4190.${_tc_name} PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
# MG-4191: `studio theory check --rules cad.type` names vi7 in the detail of a not-applicable phrase end (in process).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests mg4191_cadence_names_cli cli/ws_provider/test_mg4191_cadence_names_cli.cpp)
    target_link_libraries(mg4191_cadence_names_cli PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    set_target_properties(mg4191_cadence_names_cli PROPERTIES AUTOMOC ON)
    mg_apply_flags(mg4191_cadence_names_cli)
    add_test(NAME backlog.mg_4191.ac01_theory_check COMMAND mg_qt_tests mg4191_cadence_names_cli)
    set_tests_properties(backlog.mg_4191.ac01_theory_check PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# group 7 end-to-end: the song folder and its commands through the real midigenesis_ws (import, draft branch, one changed
# note, branch diff --notes, merge --dry-run writes nothing, merge, history search merged_via, backup, restore as a new
# folder, restore into an existing folder refused); every stored step re-read by new processes. Offline, 0 USD.
if(TARGET midigenesis_ws)
    add_test(NAME cli.group7_song_commands_e2e
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DFIXTURES=${MG_FIXTURE_DIR}"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/group7_song_commands_e2e"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/group7_song_commands_e2e.cmake")
    set_tests_properties(cli.group7_song_commands_e2e PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE
        PASS_REGULAR_EXPRESSION "group7 e2e: all steps: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# MG-4907: `midigenesis replies` on planted run folders: the lines, --json, two folders, and the refusals (exit 2 and 3).
add_test(NAME cli.mg4907_replies COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4907_replies" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/replies.cmake")
set_tests_properties(cli.mg4907_replies PROPERTIES TIMEOUT 120)

# MG-2376: a brief's theme_return through `midigenesis adherence`: met on another instrument, not met, and the refusals (exit 5).
add_test(NAME cli.adherence.theme_return COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/adherence_theme_return" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/adherence_theme_return.cmake")
set_tests_properties(cli.adherence.theme_return PROPERTIES TIMEOUT 120)
# MG-4111: the commit a build names stays out of what it makes (only the export manifest's build object carries it);
# planted faults: the commit appended to a copy of the exported MIDI file, of the MGL text and of the song file.
add_test(NAME cli.commit_free_exports
    COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:midigenesis> "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/commit_free_exports"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/commit_free_exports.cmake")
set_tests_properties(cli.commit_free_exports PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "commit free exports: OK")

# MG-3327: `studio preview outcomes` on plans and MIDI files made by the test: the labels with their reasons, the engine that
# played, too few previews, usage; both studio programs, offline.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_preview_outcomes
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_preview_outcomes" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/preview/preview_outcomes_cli.cmake")
    set_tests_properties(cli.studio_preview_outcomes PROPERTIES PASS_REGULAR_EXPRESSION "preview_outcomes_cli: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-3331: `studio plan response` on a plan made by the test: the change and, apart from it, the override; an unavailable value,
# the usage refusals, and a stored song that keeps its newest version; offline.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_plan_response
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_plan_response" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/plan/plan_response_cli.cmake")
    set_tests_properties(cli.studio_plan_response PROPERTIES PASS_REGULAR_EXPRESSION "studio_plan_response: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-3362: `studio lab sweep` on a small design: the exit code follows the verdict, the same bytes twice, --out never replaces a
# file, usage; both studio programs, offline.
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_lab_sweep
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_lab_sweep" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/lab/control_sweep_cli.cmake")
    set_tests_properties(cli.studio_lab_sweep PROPERTIES PASS_REGULAR_EXPRESSION "studio_lab_sweep: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
