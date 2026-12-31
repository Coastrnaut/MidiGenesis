# MG-895 cli.r6_studio_analyze_composite: `studio analyze --composite [--weights NAME]` reports the MG-086 composite with
# the values legacy `midigenesis analyze` prints for the same song, on both studio hosts; without the option the output is
# unchanged; `--weights` alone or an unknown profile is refused (exit 2, studio.usage.weights).
# Fixtures are made in the work folder from existing inputs (never the plan item 004 songs, E03 output or the sealed holdout):
#   a) `midigenesis generate --preset techno --seed 7` (records its preset: source project)
#   b) tests/fixtures/mgl/compile/reference.mgl compiled with `midigenesis mgl compile --project` (no preset: default)
#   c) song a with `--weights jazz` (source explicit)
#   cmake -DLEGACY=<midigenesis> -DWS=<midigenesis_ws> -DCORE=<midigenesis_studio_core> -DFIXTURES=<tests/fixtures>
#         -DWORK=<dir> [-DPRINT_PINS=ON] -P r6_studio_analyze_composite.cmake
# Chore C48-2: tests/fixtures/r6_registry_report/analyze_composite_all_report.json is the Windows `--all` report itself
# (its LF sha256 must equal the pin below), so a runtime pin set can be compared with it value by value. With
# -DCORE_TESTS=<mg_core_tests> a set's goldens/<that path> (recorded on its runtime: velocity_arc, pc_dispersion,
# centroid_motion, key_distance, density_arc and spectral_centroid_hz go through std::sin/cos/pow and the FFT) replaces
# the hash pin on the runtime it was recorded on; -DRECORD_SET=<set folder> records a differing report there.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/../../../fixtures/runtime-pins/runtime_pins.cmake")
if(NOT DEFINED SONG_MAKER AND DEFINED CORE_TESTS)
    set(SONG_MAKER "${CORE_TESTS}")
endif()
foreach(_v LEGACY WS CORE SONG_MAKER FIXTURES WORK)
    if(NOT DEFINED ${_v})
        message(FATAL_ERROR "cli.r6_studio_analyze_composite: -D${_v}= is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_transcript "${WORK}/r6_studio_analyze_composite_transcript.txt")
file(WRITE "${_transcript}" "MG-895 cli.r6_studio_analyze_composite transcript (paths relative to the work folder)\n")
set(_failures 0)

function(run exe out_var rc_var)
    execute_process(COMMAND "${exe}" ${ARGN} WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE _out ERROR_VARIABLE _err
                    RESULT_VARIABLE _rc TIMEOUT 300)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    list(JOIN ARGN " " _shown)
    string(REPLACE "${WORK}/" "" _shown "${_shown}")
    get_filename_component(_name "${exe}" NAME_WE)
    file(APPEND "${_transcript}" "$ ${_name} ${_shown}\nexit ${_rc}\n")
    set(${out_var} "${_out}${_err}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()
macro(fail what)
    file(APPEND "${_transcript}" "FAIL ${what}\n")
    message(STATUS "FAIL ${what}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

# The studio output before MG-895 (built from the parent commit): sha256 of the `result.report` JSON of
# `studio analyze [--all] --input song.mgproj --json` on fixture a. The report must not change without the option.
set(_pin_base_v1 "28b3db77356863dbf550da33b6331462106aacde39cd7704974e95a898fe2f53")
# Version 2: MG-1248..MG-1253 grow the registry from 124 to 133 metrics (MG-1253 FR-008), so registry_size reads 133;
# the 39 reported metrics and their values are unchanged (checked: replacing 133 by 124 gives version 1 exactly).
set(_pin_base_v2 "555570e8933e01fb6575f737eefea31850b69b723bb46f6a78013abb88669ca0")
# Version 3: MG-1485, MG-2051, MG-2063 and MG-2074 add 19 catalogue-only metrics (registry 133 -> 152), so registry_size
# reads 152; the 39 reported metrics and their values are unchanged (checked: replacing 152 by 133 gives version 2 exactly).
set(_pin_base_v3 "3747269a162073bc895abbceb742d708e6166069ff2d572173a2a45a56769528")
# Version 4: MG-1687 adds groove.kick_bass_alignment_v2 (registry 152 -> 153), so registry_size reads 153; the 39 reported
# metrics and their values are unchanged (checked: replacing 153 by 152 gives version 3 exactly).
set(_pin_base_v4 "85fec29cd7da1e0fcf907cf29991d20ab3ac4562b1dc2f97181e97fef0f321c2")
# Version 5: MG-3844 changes fixture a (techno seed 7): the theme track leaves out its notes in theme sections below its
# entry energy, so the analysed song and the report values change. The value is the MG-3844 report (152 metrics) with
# registry_size 153, computed from the --all golden below; the same step gives version 4 exactly from the version 7 golden.
set(_pin_base "57b097b25a07c443b3681c8681e5f4b513c69d76d360e192591c4fe40e41dcb5")
# --all version 1 (before MG-895, on the parent commit) is kept; version 2 is the same report after merging main, where
# MG-885 (seam deviation 2) makes the seam metrics use the V2 quantisation guard and record it (src/analysis/metric_seam.cpp).
set(_pin_all_v1 "1081e0af65ab37fe3a2941d5c567dbb59ac3afa815170808654b5bde49e2ea9a")
set(_pin_all_v2 "0aaaffca5c203270f2ab7a577e0639955f0f95874a4892fa3865c7fdef649622")
# Version 3 is the same report after the next merge of main, where MG-877/MG-890 (sep/1) add cadence_voice_separation
# to the seam report (src/analysis/metric_seam.cpp); the values are unchanged.
set(_pin_all_v3 "ac3b8ae3c96e9c396b7ba9108fe9d0d4afe69ad584204fbc72c22f78e520c9d6")
# Version 4: the nine MG-1248..MG-1253 metrics join the --all report (count and registry_size 133); the 124 earlier
# entries, their order and values are unchanged (checked against the version 3 golden).
set(_pin_all_v4 "ab6860d31a23047e056441f4534cf3f4a0de26250598e5892de7a7d83bbbc06d")
# Version 5: the structureness explanation says "fittest segment" instead of "best segment" (MG-192: no quality word in
# evaluation output; MG-1250 FR-008 still names the segment, its repetitions and the bars); the values are unchanged.
set(_pin_all_v5 "e98fffbb29e9584d569bab03fab89d53a46d4d0c86a0071b9ed9286e5f33a053")
# Version 6: the 19 MG-1485/MG-2051/MG-2063/MG-2074 metrics join the --all report after the 133 earlier entries (count and
# registry_size 152); the 133 earlier entries, their order and values are unchanged (checked against the version 5 golden;
# research ruling 253: only new rows). The Linux and macOS runtime pin sets are re-recorded on those runtimes.
set(_pin_all_v6 "e202d697bc61c1bb9ee8feedc3fe2cbd45fb604363e8e281f175ea1a3e501fac")
# Version 7: MG-1687 appends groove.kick_bass_alignment_v2 after the 152 earlier entries (count and registry_size 153);
# the 152 earlier entries, their order and values are unchanged (checked against the version 6 golden with the new row
# and the counts taken out). The Linux and macOS runtime pin sets hold this version.
set(_pin_all "ef8983b51a25ff13915bb94833c6d60a080e3b82805d3eb90a4428fdf94529e4")
# MG-3844 (a new song leaves out the theme track's quiet-section notes) changes fixture a. Version 7 stays the pinned report
# of every runtime set: it is read from song a-earlier, the same song by the earlier theme rule, asked for by name. The
# report of the new song a is pinned on Windows only: the MG-3844 report plus the MG-1687 row, whose kicks and bass onsets
# that rule does not touch. Its glibc and macOS values come from the next CI runs on those systems.
set(_pin_all_new_rule_windows "096a9c0e91b6588e191f69cfea3a47c80b093eff52737658267e0f4b9e645402")
# sha256 of the whole legacy `midigenesis analyze a.mgproj [--weights jazz]` output before MG-895.
set(_pin_legacy_v1 "376f3659aeda87fa02772766a17c8ba190a806aa66f0ce73f7907d2a3f4ff591")
set(_pin_legacy_jazz_v1 "c3c6fe46b7158aacfb77c5410ea7081be1194f8e76efaadffdf8492bc28028c8")
# Version 2: MG-3056 FR-004 adds the "playing" report to `midigenesis analyze`; everything else is unchanged (checked:
# removing that key gives version 1 exactly, with and without --weights jazz).
set(_pin_legacy_v2 "0875593e7561f22de9a37036d4aa2baa547f754d5217e0e70e09ba6df6c9a4f3")
set(_pin_legacy_jazz_v2 "0ad0c59ec3cf1be09b242f793b1cc29fe5a0e62189e88315aa7a769987df579e")
# Version 3: MG-3844 changes fixture a (see the --all note above).
set(_pin_legacy_v3 "883935806df7fef1eff7e8caab465894ffc7114974d0ff8e59bf681bbeed27bb")
set(_pin_legacy_jazz_v3 "dfd536d563392255cd54a052499153ff22f3cda089edcb0d797bf6be762fdea8")
# Version 4: MG-3378 adds arrangement_beats and arrangement_seconds to the playing report, note_beats, note_seconds,
# pedal_sustained_beats and pedal_sustained_seconds to each track, and one sentence to its "about" text; everything else is
# unchanged (checked: removing those six keys and that sentence gives version 3 exactly, with and without --weights jazz).
set(_pin_legacy_v4 "8c661f2c2add3665d5d41776e3636b7e48d8b2d200f8d6dd3375ca1d223c1d8f")
set(_pin_legacy_jazz_v4 "6894a9a7c34880c6293d80f48d0059b9cba3a5bd84c5d1d74f0d00711f1ef679")
# Version 5: group 15 adds six reports to `midigenesis analyze` without --all: context (MG-3000), coverage (MG-3043),
# density (MG-3045), dynamics (MG-3042), motifReference (MG-3003) and phrases (MG-3027); everything else is unchanged
# (checked: removing those six top-level keys gives version 4 exactly, with and without --weights jazz).
set(_pin_legacy_v5 "acc882c3f75473b6429683fc84bd8fbc1f0510e04658aea7ae22ae1d564fa258")
set(_pin_legacy_jazz_v5 "8120b8d672866365d8c8f1db896bd911bcf8f24b52118d202d21797b00978714")
# Version 6: the context report of MG-3000 rounds its shares to four decimals; everything else is unchanged (checked: without
# the "context" key both programs give the same text, with and without --weights jazz).
set(_pin_legacy_v6 "63468d6dcd15161d7b945c06094b1f57f017a22fd47d2e0cc8985d87f00f7c70")
set(_pin_legacy_jazz_v6 "865ec9eb0ce5a5587c394c93bca1bc7d3c6122bfd78d349f7d9083b5c6b9bacf")
# Version 7: MG-3378 counts a pedal beat only while the pedal still holds the last note, and says so in the "about" text of the playing
# report. Fixture a has no pedal, so its pedal values stay 0 and that text is the only difference (checked: putting the version 6 text
# back gives version 6 exactly, with and without --weights jazz).
set(_pin_legacy "aebcf255c07ecd09405cc0881bfd5e11ed54a341800d177611e14d0ce6be10c3")
set(_pin_legacy_jazz "b788e1ece82aa87408ee23f93c3569abf4268d127355fb9276bd80e69f3bc7f2")

# ---- fixtures ----
run("${LEGACY}" o rc generate --preset techno --seed 7 --project "${WORK}/a.mgproj" --out "${WORK}/a.mid")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "cli.r6_studio_analyze_composite: generate fixture a failed (exit ${rc}): ${o}")
endif()
run("${SONG_MAKER}" o rc theme_entry_energy_check earlier techno 7 "${WORK}/a-earlier.mgproj")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "cli.r6_studio_analyze_composite: fixture a-earlier failed (exit ${rc}): ${o}")
endif()
run("${LEGACY}" o rc mgl compile "${FIXTURES}/mgl/compile/reference.mgl" --out "${WORK}/b.mid" --project "${WORK}/b.mgproj")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "cli.r6_studio_analyze_composite: compile fixture b failed (exit ${rc}): ${o}")
endif()

set(_report_rel tests/fixtures/r6_registry_report/analyze_composite_all_report.json)
file(READ "${MG_RUNTIME_PINS_ROOT}/${_report_rel}" _windows_report)
string(REPLACE "\r\n" "\n" _windows_report "${_windows_report}")
string(SHA256 _wh "${_windows_report}")
if(NOT _wh STREQUAL _pin_all)
    fail("${_report_rel} is not the pinned --all report (sha256 ${_wh})")
endif()
mg_runtime_golden("${CORE_TESTS}" "${_report_rel}" _report_golden)

# ---- byte identity without the option ----
foreach(_mode base all)
    if(_mode STREQUAL "all")
        set(_extra --all)
        set(_song a-earlier)
    else()
        set(_extra)
        set(_song a)
    endif()
    run("${WS}" out rc studio analyze ${_extra} --input "${WORK}/${_song}.mgproj" --json)
    string(JSON _rep ERROR_VARIABLE _e GET "${out}" result report)
    string(SHA256 _h "${_rep}")
    if(PRINT_PINS)
        message(STATUS "pin ${_mode} ${_h}")
    endif()
    if(_mode STREQUAL "all" AND NOT _h STREQUAL _pin_all)
        mg_runtime_record("${RECORD_SET}" "${_report_rel}" "${_rep}")
    endif()
    if(_mode STREQUAL "all" AND NOT _report_golden STREQUAL "${MG_RUNTIME_PINS_ROOT}/${_report_rel}")
        file(READ "${_report_golden}" _g)
        string(REPLACE "\r\n" "\n" _g "${_g}")
        if(NOT _rep STREQUAL _g)
            fail("studio analyze ${_extra} report differs from the runtime pin set's ${_report_rel}: ${_h}")
        endif()
    elseif(NOT _h STREQUAL "${_pin_${_mode}}")
        fail("studio analyze ${_extra} report changed without --composite: ${_h}")
    endif()
    string(JSON _c ERROR_VARIABLE _ce GET "${out}" result composite)
    if(NOT _ce MATCHES "not found")
        fail("studio analyze ${_extra} without --composite has a composite key")
    endif()
endforeach()
if(_report_golden STREQUAL "${MG_RUNTIME_PINS_ROOT}/${_report_rel}")  # Windows: the new song's report
    run("${WS}" out rc studio analyze --all --input "${WORK}/a.mgproj" --json)
    string(JSON _rep ERROR_VARIABLE _e GET "${out}" result report)
    string(SHA256 _h "${_rep}")
    if(PRINT_PINS)
        message(STATUS "pin all_new_rule_windows ${_h}")
    endif()
    if(NOT _h STREQUAL _pin_all_new_rule_windows)
        fail("studio analyze --all report of the new song changed: ${_h}")
    endif()
endif()
# Legacy `midigenesis analyze` output stays byte-identical (it now takes its profile from the shared core rule).
foreach(_mode legacy legacy_jazz)
    if(_mode STREQUAL "legacy_jazz")
        set(_extra --weights jazz)
    else()
        set(_extra)
    endif()
    run("${LEGACY}" out rc analyze "${WORK}/a.mgproj" ${_extra})
    string(SHA256 _h "${out}")
    if(PRINT_PINS)
        message(STATUS "pin ${_mode} ${_h}")
    endif()
    if(NOT _h STREQUAL "${_pin_${_mode}}")
        fail("legacy analyze ${_extra} output changed: ${_h}")
    endif()
endforeach()
if(PRINT_PINS)
    message(STATUS "cli.r6_studio_analyze_composite: pins printed")
    return()
endif()

# ---- equality with legacy ----
function(compare label file source)
    set(_w)
    if(ARGN)
        set(_w --weights ${ARGN})
    endif()
    run("${LEGACY}" leg rc analyze "${file}" ${_w})
    if(NOT rc EQUAL 0)
        set(_f "${_failures}")
        math(EXPR _f "${_f} + 1")
        set(_failures "${_f}" PARENT_SCOPE)
        file(APPEND "${_transcript}" "FAIL ${label}: legacy analyze exit ${rc}\n")
        return()
    endif()
    run("${WS}" ws rc studio analyze --composite ${_w} --input "${file}" --json)
    run("${CORE}" co rc2 studio analyze --composite ${_w} --input "${file}" --json)
    set(_bad 0)
    if(NOT rc EQUAL 0 OR NOT rc2 EQUAL 0)
        file(APPEND "${_transcript}" "FAIL ${label}: studio exit ${rc}/${rc2}\n")
        math(EXPR _bad "${_bad} + 1")
    endif()
    foreach(_k profile score coverage basis source)
        string(JSON _l ERROR_VARIABLE _e1 GET "${leg}" composite ${_k})
        string(JSON _s ERROR_VARIABLE _e2 GET "${ws}" result composite ${_k})
        string(JSON _c ERROR_VARIABLE _e3 GET "${co}" result composite ${_k})
        file(APPEND "${_transcript}" "${label} ${_k}: legacy ${_l} studio ${_s} core ${_c}\n")
        if(_e1 OR _e2 OR _e3 OR NOT _l STREQUAL _s OR NOT _s STREQUAL _c)
            file(APPEND "${_transcript}" "FAIL ${label} ${_k} differs\n")
            math(EXPR _bad "${_bad} + 1")
        endif()
    endforeach()
    string(JSON _src GET "${ws}" result composite source)
    if(NOT _src STREQUAL "${source}")
        file(APPEND "${_transcript}" "FAIL ${label}: source ${_src}, want ${source}\n")
        math(EXPR _bad "${_bad} + 1")
    endif()
    string(JSON _note ERROR_VARIABLE _ne GET "${ws}" result composite note)
    string(JSON _lnote ERROR_VARIABLE _lne GET "${leg}" profileNote)
    if(source STREQUAL "default")
        if(_ne OR _lne OR NOT _note STREQUAL _lnote)
            file(APPEND "${_transcript}" "FAIL ${label}: note '${_note}' differs from legacy profileNote '${_lnote}'\n")
            math(EXPR _bad "${_bad} + 1")
        endif()
    elseif(NOT _ne MATCHES "not found")
        file(APPEND "${_transcript}" "FAIL ${label}: note present for source ${source}\n")
        math(EXPR _bad "${_bad} + 1")
    endif()
    string(JSON _i ERROR_VARIABLE _ie GET "${ws}" result composite interpretation)
    if(NOT _i STREQUAL "explained estimate, not a judgement of quality")
        file(APPEND "${_transcript}" "FAIL ${label}: interpretation '${_i}'\n")
        math(EXPR _bad "${_bad} + 1")
    endif()
    string(JSON _xt ERROR_VARIABLE _xe TYPE "${ws}" result composite excluded)
    if(NOT _xt STREQUAL "ARRAY")
        file(APPEND "${_transcript}" "FAIL ${label}: excluded is not an array\n")
        math(EXPR _bad "${_bad} + 1")
    endif()
    # The rest of the output is the report without the option.
    run("${WS}" plain rc studio analyze --input "${file}" --json)
    string(JSON _r1 GET "${plain}" result report)
    string(JSON _r2 GET "${ws}" result report)
    if(NOT _r1 STREQUAL _r2)
        file(APPEND "${_transcript}" "FAIL ${label}: --composite changed the report\n")
        math(EXPR _bad "${_bad} + 1")
    endif()
    math(EXPR _f "${_failures} + ${_bad}")
    set(_failures "${_f}" PARENT_SCOPE)
endfunction()
compare("a (preset song)" "${WORK}/a.mgproj" project)
compare("b (no preset)" "${WORK}/b.mgproj" default)
compare("c (explicit weights)" "${WORK}/a.mgproj" explicit jazz)

# ---- refusals ----
run("${WS}" o rc studio analyze --weights jazz --input "${WORK}/a.mgproj" --json)
if(NOT rc EQUAL 2 OR NOT o MATCHES "studio\\.usage\\.weights")
    fail("--weights without --composite: exit ${rc}, want 2 with studio.usage.weights")
endif()
run("${WS}" o rc studio analyze --composite --weights no_such_profile --input "${WORK}/a.mgproj" --json)
if(NOT rc EQUAL 2 OR NOT o MATCHES "studio\\.usage\\.weights" OR o MATCHES "\"score\"")
    fail("--composite --weights no_such_profile: exit ${rc}, want 2 with studio.usage.weights and no score")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.r6_studio_analyze_composite: ${_failures} failures (transcript ${_transcript})")
endif()
message(STATUS "cli.r6_studio_analyze_composite: OK (3 songs x 5 fields x 2 hosts equal legacy, 2 refusals, report unchanged)")
