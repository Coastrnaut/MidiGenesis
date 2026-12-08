# MG-974 evidence runner: plants the inputs of one converted harness family into WORK (never into the tree), then runs
# the MG-966 mutation driver on evidence/<STEM>.mutation-cases.txt and writes evidence/<STEM>.mutation-log.txt.
#   cmake -DSTEM=<stem> -DROOT=<repo root> -DBIN=<folder of the built executables> -DPYTHON=<python> -DWORK=<scratch dir>
#         -DCORE_TESTS=<mg_core_tests> -P specs/974-mg-974-convert-corpus-mgl-holdout/evidence/mutation-run.cmake
# BIN holds midigenesis, midigenesis_studio_core, mg_evidence and mg_cli_mutant copied out of the slot build (never run
# binaries from a build another job is writing). The old Python tests run with the .py files still present (before the
# removal commit). Mirrors: an old assertion whose input is a tracked file reaches both sides through a mirrored copy of
# the needed subtree under WORK (both sides take that copy as their repository root, spec Edge Cases); tracked files
# are never edited. Never the sealed holdout: the holdout families use the synthetic stand-in only.
cmake_minimum_required(VERSION 3.25)
foreach(_v STEM ROOT WORK PYTHON BIN CORE_TESTS)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run_or_fail what)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mutation-run: ${what} failed (${_rc}): ${_out} ${_err}")
    endif()
endfunction()

# Copies repository-relative files into a mirror.
function(mirror_files dst)
    foreach(_rel IN LISTS ARGN)
        get_filename_component(_d "${dst}/${_rel}" DIRECTORY)
        file(MAKE_DIRECTORY "${_d}")
        file(COPY_FILE "${ROOT}/${_rel}" "${dst}/${_rel}")
    endforeach()
endfunction()

# The top-level scripts/experiments/*.py (corpus.py imports freeze.py beside it).
function(mirror_experiments dst)
    file(GLOB _py RELATIVE "${ROOT}" "${ROOT}/scripts/experiments/*.py")
    mirror_files("${dst}" ${_py})
endfunction()

if(STEM STREQUAL "critique_stored")
    # A synthetic MG-642 song source (S1 plan text, S4 facts, S5a critique with one unmatched cited id, S5b critic diff)
    # and a census naming it plus one run_meta source; the manifest is written by the old builder in each mirror.
    set(_crit_files tests/r6/corpus/critique_stored/test_critique_stored_corpus.py
                    tests/r6/corpus/critique_stored/stored_subset.py
                    tests/r6/corpus/critique_stored/stored_builder.cpp
                    tests/r6/corpus/critique_stored/stored_builder.h
                    tests/governance/r7/corpus_single_reader_test.cmake)
    foreach(_m base manifest coverage planted offline)
        set(_r "${WORK}/crit-${_m}")
        mirror_files("${_r}" ${_crit_files})
        mirror_experiments("${_r}")
        file(WRITE "${_r}/scripts/experiments/corpus_sources.json"
             "{\n \"schema\": \"midigenesis.r6.corpus_sources.v1\",\n \"sources\": [\n  {\"id\": \"fx-song\", \"kind\": \"mg642_song\", \"path\": \"ev/MG-642/fx-song\", \"date\": \"2026-12-03\"},\n  {\"id\": \"fx-meta\", \"kind\": \"run_meta\", \"path\": \"ev/MG-286/fx-meta.json\", \"provider\": \"claude\", \"date\": \"2026-12-01\"}\n ],\n \"scan_roots\": [],\n \"default_output_caps\": {}\n}\n")
        set(_s "${_r}/ev/MG-642/fx-song")
        file(WRITE "${_r}/ev/MG-286/fx-meta.json" "{\"cells\": 0}\n")
        file(WRITE "${_s}/preflight.json"
             "{\"stages\": [{\"key\": \"S1\", \"lane\": \"claude\", \"title\": \"Plan\"}, {\"key\": \"S4\", \"lane\": \"offline\", \"title\": \"Guard facts\"}, {\"key\": \"S5a\", \"lane\": \"claude\", \"title\": \"Critique\"}, {\"key\": \"S5b\", \"lane\": \"qwen\", \"title\": \"Critic diff\"}], \"claude_model\": \"claude-fixture-model\", \"qwen_model\": \"local-fixture-model\"}\n")
        file(WRITE "${_s}/summary.json" "{\"campaign_id\": \"fx-campaign\"}\n")
        file(WRITE "${_s}/stages/S1.json" "MGL 1\nTEMPO 90\nSECTION A 2 BARS { TYPE verse }\n")
        file(WRITE "${_s}/stages/S4.json"
             "{\"facts\": [{\"text\": \"bar 3 melody leaves the key\", \"flagged\": true}, {\"text\": \"bass doubles the melody\", \"flagged\": false}, {\"text\": \"tempo 90\", \"flagged\": false}]}\n")
        if(_m STREQUAL "planted")
            # planted-inv: the S4 fact list is empty, so every item carries an empty fact list
            file(WRITE "${_s}/stages/S4.json" "{\"facts\": []}\n")
        endif()
        file(WRITE "${_s}/stages/S5a.json"
             "{\"text\": \"{\\\"findings\\\": [{\\\"claim\\\": \\\"bar 3 is out of key\\\", \\\"facts\\\": [\\\"F1\\\", \\\"F9\\\"]}, {\\\"claim\\\": \\\"the bass doubles\\\", \\\"facts\\\": [\\\"F2\\\"]}, {\\\"claim\\\": \\\"no fact cited\\\"}]}\"}\n")
        file(WRITE "${_s}/stages/S5b.json"
             "{\"changes\": [{\"op\": \"transpose\", \"evidence\": [\"F1\"]}, {\"op\": \"thin\", \"evidence\": [\"F3\", \"F2\"]}]}\n")
        file(WRITE "${_r}/docs/lab/engineering/rounds/round6/results/corpus-census.json"
             "{\n \"schema\": \"midigenesis.r6.corpus_census.v1\",\n \"sources\": {\n  \"fx-meta\": {\"kind\": \"run_meta\"},\n  \"fx-song\": {\"kind\": \"mg642_song\"}\n }\n}\n")
        file(MAKE_DIRECTORY "${_r}/tests/r6/critique/stored")
        run_or_fail("manifest ${_m}" "${PYTHON}" -I "${_r}/tests/r6/corpus/critique_stored/stored_subset.py" write)
    endforeach()
    # manifest-inv: the first item's item_sha256 changed after the write (the manifest no longer matches its source).
    set(_mf "${WORK}/crit-manifest/tests/r6/critique/stored/manifest.json")
    file(READ "${_mf}" _t)
    string(REGEX REPLACE "\"item_sha256\": \"[0-9a-f]+\"" "\"item_sha256\": \"0000000000000000000000000000000000000000000000000000000000000000\"" _t "${_t}")
    file(WRITE "${_mf}" "${_t}")
    # coverage-inv: a new stage record after the write, neither selected nor listed.
    file(WRITE "${WORK}/crit-coverage/ev/MG-642/fx-song/stages/S6.json" "{\"ranked\": []}\n")
    # offline-inv: both builders gain a network client (the old one imports urllib.request, the new one includes winsock).
    set(_ob "${WORK}/crit-offline/tests/r6/corpus/critique_stored")
    file(READ "${_ob}/stored_subset.py" _t)
    file(WRITE "${_ob}/stored_subset.py" "import urllib.request\n${_t}")
    file(READ "${_ob}/stored_builder.cpp" _t)
    file(WRITE "${_ob}/stored_builder.cpp" "#include <winsock2.h>\n${_t}")
endif()

# Replaces one exact text in a mirrored file; fails when the text is not there exactly once.
function(plant_edit file from to)
    file(READ "${file}" _t)
    string(FIND "${_t}" "${from}" _a)
    string(FIND "${_t}" "${from}" _b REVERSE)
    if(_a EQUAL -1 OR NOT _a EQUAL _b)
        message(FATAL_ERROR "mutation-run: '${from}' not found exactly once in ${file}")
    endif()
    string(REPLACE "${from}" "${to}" _t "${_t}")
    file(WRITE "${file}" "${_t}")
endfunction()

if(STEM STREQUAL "holdout")
    # Mirrors ho-<case>: the old tests and standin.py, scripts/experiments/*.py (the retained unseal and the old verify),
    # the committed tests/fixtures/r6/holdout and the ledger. Both sides take the mirror as their repository root; the
    # stand-in sets are synthetic (standin.py, holdout_standin.cpp). A defect planted in the mirror's corpus.py reaches
    # both sides through the retained unseal (the new side verifies with `studio corpus holdout-verify`).
    set(_c "scripts/experiments/corpus.py")
    foreach(_m base clean mismatch excluded exits repository refusal freeze dependants)
        set(_r "${WORK}/ho-${_m}")
        mirror_files("${_r}" tests/r6/holdout/test_holdout_unsealed.py tests/r6/holdout/test_holdout_after_freeze.py
                     tests/r6/holdout/standin.py tests/fixtures/r6/holdout/sealed.sha256 .autonomy/ledger.json)
        mirror_experiments("${_r}")
    endforeach()
    # clean-inv: the unseal copies every file with one byte appended (verify then reports a hash mismatch).
    plant_edit("${WORK}/ho-clean/${_c}" "dst.write_bytes((source / rel).read_bytes())"
               "dst.write_bytes((source / rel).read_bytes() + b\"x\")")
    # mismatch-inv: the unseal no longer refuses a mismatched source file.
    plant_edit("${WORK}/ho-mismatch/${_c}" "    if mismatched:\n        return holdout_summary(\"holdout_hash_mismatch\", entries, set_hash, mismatched)\n    import subprocess"
               "    if False:\n        return holdout_summary(\"holdout_hash_mismatch\", entries, set_hash, mismatched)\n    import subprocess")
    # excluded-inv: an invalid song is no longer listed as excluded.
    plant_edit("${WORK}/ho-excluded/${_c}" "        if r.returncode != 0:\n            m = DIAGNOSTIC" "        if False:\n            m = DIAGNOSTIC")
    # exits-inv: an unreadable source folder exits 2 instead of 3.
    plant_edit("${WORK}/ho-exits/${_c}" "raise HoldoutExit(3, \"sealed folder unreadable" "raise HoldoutExit(2, \"sealed folder unreadable")
    # repository-inv: the mirrored repository's holdout folder holds one unlisted file (neither sealed nor verified).
    file(WRITE "${WORK}/ho-repository/tests/fixtures/r6/holdout/briefs/stray.md" "stray\n")
    # refusal-inv: a target already holding files is no longer refused.
    plant_edit("${WORK}/ho-refusal/${_c}" "    if present:\n        raise HoldoutExit(7" "    if False:\n        raise HoldoutExit(7")
    # freeze-inv: the unseal record names another evidence source commit (verify: unseal_not_after_freeze, not verified).
    plant_edit("${WORK}/ho-freeze/${_c}" "\"evidence_source_commit\": rec[\"source_commit\"]," "\"evidence_source_commit\": \"0\" * 40,")
    # dependants-inv: the mirrored ledger gains a product feature that depends on MG-776.
    file(READ "${WORK}/ho-dependants/.autonomy/ledger.json" _l)
    string(JSON _n LENGTH "${_l}" features)
    string(JSON _l SET "${_l}" features ${_n}
           "{\"id\": \"MG-9903\", \"predecessors\": [\"MG-776\"], \"notes\": [\"R6 id: R6-903\", \"R6 proposal kind: build\"]}")
    file(WRITE "${WORK}/ho-dependants/.autonomy/ledger.json" "${_l}")
endif()

if(STEM STREQUAL "taxonomy")
    # Mirrors tx-<case>: the old tests, fixture.py and the committed taxonomy.json, tmpclean.py, scripts/experiments/*.py
    # (the old subject), the committed report and table, and the studio corpus sources the new redaction check scans.
    # The old side's defect is planted in the mirror's corpus.py; the new side's matching defect comes from mg_cli_mutant
    # standing in for midigenesis_studio_core (cases); a defect in a committed file reaches both sides through the mirror.
    set(_c "scripts/experiments/corpus.py")
    foreach(_m base records turns registry determinism refusal canary freetext committed network)
        set(_r "${WORK}/tx-${_m}")
        mirror_files("${_r}" tests/r6/mgl/taxonomy/test_mine_diagnostics.py tests/r6/mgl/taxonomy/test_mine_diagnostics_redaction.py
                     tests/r6/mgl/taxonomy/fixture.py tests/r6/mgl/taxonomy/taxonomy.json tests/r6/runner/tmpclean.py
                     docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md
                     docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json
                     src/cli/studio_corpus.cpp src/analysis/corpus.cpp src/analysis/corpus_attributes.cpp
                     src/analysis/corpus_holdout.cpp src/analysis/corpus_taxonomy.cpp src/analysis/corpus_util.h
                     include/midigenesis/analysis/corpus.h)
        mirror_experiments("${_r}")
    endforeach()
    plant_edit("${WORK}/tx-records/${_c}" "\"uncoded_error_strings\": uncoded}" "\"uncoded_error_strings\": uncoded + 1}")
    plant_edit("${WORK}/tx-turns/${_c}" "\"kept\" if d[\"code\"] in next_codes else \"removed\"" "\"removed\" if d[\"code\"] in next_codes else \"kept\"")
    plant_edit("${WORK}/tx-registry/${_c}" "production=entry.get(\"rule\")" "production=entry.get(\"stage\")")
    plant_edit("${WORK}/tx-determinism/tests/r6/mgl/taxonomy/taxonomy.json" "\"uncoded_error_strings\": 1," "\"uncoded_error_strings\": 2,")
    plant_edit("${WORK}/tx-refusal/${_c}" "print(f\"taxonomy: refused: {e}\", file=sys.stderr)\n        return 2"
               "print(f\"taxonomy: refused: {e}\", file=sys.stderr)\n        return 0")
    plant_edit("${WORK}/tx-canary/${_c}" "    if isinstance(text, str) and any(c in text for c in CANARIES):" "    if False:")
    plant_edit("${WORK}/tx-freetext/${_c}" "texts = {a.json: dumps(doc), a.md: taxonomy_md(doc)}"
               "texts = {a.json: dumps(doc), a.md: taxonomy_md(doc) + \"unexpected Identifier\n\"}")
    file(APPEND "${WORK}/tx-committed/docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md" "track 'ARP' REGISTER D6..D8\n")
    file(READ "${WORK}/tx-network/${_c}" _t)
    file(WRITE "${WORK}/tx-network/${_c}" "import urllib.request  # planted\n${_t}")
endif()

if(STEM STREQUAL "loader")
    # Mirrors ld-<case>: the old test, tmpclean.py, scripts/experiments/*.py with the sidecars and the source list, the
    # prompt sets and the preregistration, and the single-reader scan. The fixture trees are planted by each test itself.
    set(_c "scripts/experiments/corpus.py")
    foreach(_m base clean planted sidecars reader)
        set(_r "${WORK}/ld-${_m}")
        mirror_files("${_r}" tests/r6/corpus/test_corpus_loader.py tests/r6/runner/tmpclean.py
                     scripts/experiments/prompt_attributes.json scripts/experiments/holdout_attributes.json
                     scripts/experiments/corpus_sources.json docs/lab/engineering/protocol/prompts/tuning.json
                     docs/lab/engineering/protocol/prompts/holdout.json docs/lab/engineering/protocol/preregistration-v1.json
                     tests/governance/r7/corpus_single_reader_test.cmake)
        mirror_experiments("${_r}")
    endforeach()
    plant_edit("${WORK}/ld-clean/${_c}" "rec[\"label\"] = f\"recorded {model} {rec['date']}\"" "rec[\"label\"] = f\"recorded {model}\"")
    plant_edit("${WORK}/ld-planted/${_c}" "            elif not rec[\"plan_sha256_ok\"]:" "            elif False:")
    plant_edit("${WORK}/ld-sidecars/scripts/experiments/prompt_attributes.json" "\"6/8\"" "\"3/4\"")
    file(WRITE "${WORK}/ld-reader/scripts/experiments/e99/mine.py" "p = 'C:/GIT/MidiGenesis/.autonomy/evidence/MG-286/x/cells.jsonl'\n")
endif()

if(STEM STREQUAL "census")
    # The census bodies need the recorded sources, lost on 2026-12-07: on the repository both sides skip with the same
    # line. Mirror cs-regen: every listed source present but synthetic (one MG-642 song), the committed census, the X8
    # table and the tuning prompts copied: the regenerated census differs from the committed one on both sides. The other
    # groups cannot be reached without the recorded data (census-unreachable.md).
    set(_r "${WORK}/cs-regen")
    mirror_files("${_r}" tests/r6/corpus/test_corpus_census.py tests/r6/runner/tmpclean.py
                 docs/lab/engineering/rounds/round6/results/corpus-census.json docs/lab/paper/exp/x8-results.md
                 docs/lab/engineering/protocol/prompts/tuning.json docs/lab/engineering/protocol/prompts/holdout.json
                 docs/lab/engineering/protocol/preregistration-v1.json scripts/experiments/prompt_attributes.json
                 scripts/experiments/holdout_attributes.json)
    mirror_experiments("${_r}")
    file(WRITE "${_r}/scripts/experiments/corpus_sources.json"
         "{\n \"schema\": \"midigenesis.r6.corpus_sources.v1\",\n \"sources\": [\n  {\"id\": \"fx-song\", \"kind\": \"mg642_song\", \"path\": \"ev/MG-642/fx-song\", \"date\": \"2026-12-03\"}\n ],\n \"scan_roots\": [],\n \"default_output_caps\": {}\n}\n")
    file(WRITE "${_r}/ev/MG-642/fx-song/preflight.json" "{\"stages\": [{\"key\": \"S1\", \"lane\": \"claude\"}], \"claude_model\": \"claude-fixture-model\"}\n")
    file(WRITE "${_r}/ev/MG-642/fx-song/summary.json" "{\"campaign_id\": \"fx-campaign\"}\n")
    file(WRITE "${_r}/ev/MG-642/fx-song/stages/S1.json" "MGL 1\nTEMPO 90\n")
endif()

if(STEM STREQUAL "e13")
    # Each case gets a mirror e13-<case> (the old tests, e13_fixture.py and entry_plant.py, every top-level
    # scripts/experiments file with e13/, the experiments file, the claim-table rules, the fixture manifest, the mock
    # audit and the single-reader scan), an oracle export or-<case> (the pre-migration scripts/experiments at the M7 oracle
    # revision, the old side's analysis, MG-947 B2) and a binaries folder bin-<case>. Both sides take the mirror as the
    # repository (the runner, freeze.py and the migrated step list come from it).
    set(_rev 99dda71f1ebf17ad19cbc2432b65c1cd21e594d8)  # MG_R7_ORACLE_M7_REV of tests/evidence/entries/m7/CMakeLists.txt
    run_or_fail("oracle export" "${CMAKE_COMMAND}" "-DEXE=${BIN}/mg_evidence.exe" -DREV=${_rev} "-DOUT=${WORK}/oracle"
                -DPATH=scripts/experiments "-DREPO=${ROOT}" -DNAME=r7_oracle_wave7 -P "${ROOT}/tests/evidence/entries/oracle_export.cmake")
    file(GLOB _top RELATIVE "${ROOT}" LIST_DIRECTORIES false "${ROOT}/scripts/experiments/*")
    file(GLOB _e13 RELATIVE "${ROOT}" LIST_DIRECTORIES false "${ROOT}/scripts/experiments/e13/*.py")
    file(GLOB _dlls "${BIN}/*.dll")
    set(E13_CASES base primary secondary outcomes nobin parity falsifier reads)
    foreach(_m ${E13_CASES})
        set(_r "${WORK}/e13-${_m}")
        mirror_files("${_r}" tests/r6/e13/test_e13.py tests/r6/e13/test_e13_loader_parity.py tests/r6/e13/e13_fixture.py
                     tests/r6/runner/entry_plant.py docs/lab/round6/experiments-r6.md
                     docs/lab/engineering/rounds/round6/claim-table-rules.md tests/fixtures/r6/manifest.json
                     tests/fixtures/r6/e13/mock-session-audit.json tests/governance/r7/corpus_single_reader_test.cmake
                     ${_top} ${_e13})
        file(COPY "${WORK}/oracle/" DESTINATION "${WORK}/or-${_m}")
        file(MAKE_DIRECTORY "${WORK}/bin-${_m}")
        file(COPY ${_dlls} "${BIN}/midigenesis.exe" "${BIN}/midigenesis_studio_core.exe" "${BIN}/mg_evidence.exe"
             DESTINATION "${WORK}/bin-${_m}")
    endforeach()
    # Stand-ins: bin-<case>/<program> becomes mg_cli_mutant (the case sets MG_MUTANT_REAL to bin-base's real program).
    foreach(_p primary:midigenesis_studio_core secondary:midigenesis_studio_core parity:midigenesis_studio_core
               outcomes:mg_evidence falsifier:mg_evidence)
        string(REPLACE ":" ";" _p "${_p}")
        list(GET _p 0 _m)
        list(GET _p 1 _prog)
        file(COPY_FILE "${BIN}/mg_cli_mutant.exe" "${WORK}/bin-${_m}/${_prog}.exe")
    endforeach()
    set(_oa "scripts/experiments/e13/analysis.py")
    # primary-inv: max_tokens is no cap stop in the old loader (oracle and mirror corpus.py); the new side's studio read
    # reports end_turn for max_tokens (case env).
    plant_edit("${WORK}/or-primary/scripts/experiments/corpus.py" "CAP_STOPS = (\"max_tokens\", \"length\")" "CAP_STOPS = (\"length\",)")
    plant_edit("${WORK}/e13-primary/scripts/experiments/corpus.py" "CAP_STOPS = (\"max_tokens\", \"length\")" "CAP_STOPS = (\"length\",)")
    # outcomes-inv: no call result gives support instead of null (oracle analysis; mg_evidence through the stand-in).
    plant_edit("${WORK}/or-outcomes/${_oa}" "outcome, reason = \"null\", \"too few records" "outcome, reason = \"support\", \"too few records")
    # nobin-inv: the shared runner fails on a dry run without binaries (mirror run_experiment.py).
    plant_edit("${WORK}/e13-nobin/scripts/experiments/run_experiment.py"
               "\"dry run (binaries not checked)\" if self.bin_dirs else \"dry run without binaries\""
               "\"dry run (binaries not checked)\" if self.bin_dirs else 1 / 0")
    # parity-inv: the old parity never holds; the new side's studio census loses its per-source record counts.
    plant_edit("${WORK}/or-parity/${_oa}" "return {\"ok\": not diffs," "return {\"ok\": False,")
    # falsifier-inv: a parity failure no longer gives contrary (oracle); mg_evidence's reason no longer names parity.
    plant_edit("${WORK}/or-falsifier/${_oa}" "outcome, reason = \"contrary\", (\"census parity failed" "outcome, reason = \"support\", (\"census parity failed")
    # reads-inv: the E13 code gains a direct file read (oracle analysis for the old scan, the mirror step list for the new).
    foreach(_f "${WORK}/or-reads/${_oa}" "${WORK}/e13-reads/${_oa}")
        file(APPEND "${_f}" "\n\ndef sneaky(p):\n    return open(p).read()\n")
    endforeach()
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/${STEM}.mutation-cases.txt"
                        "-DLOG=${EVIDENCE}/${STEM}.mutation-log.txt" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" -DTIMEOUT=900
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${STEM}: driver failed (${_rc})")
endif()
