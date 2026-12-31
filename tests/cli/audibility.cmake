# MG-3608 cli.audibility: `studio audibility check|plan|receipt` end to end on synthetic inputs (no REAPER: the probe
# render is simulated by writing the WAV and measurement.json the Lua script would write).
#  - check: a candidate lowering organ key 47 from 40 to 20 has one new low velocity; with no receipt it is refused and
#    the cell list is written;
#  - plan: refused without the permit hash in MG_AUDIBILITY_PERMIT, and for a root inside build/funk-coordination;
#    with it, writes jobs.tsv and the job folder;
#  - receipt: the simulated render (plateau 0.145 s inside a 1.99 s window, -48.7 dBFS) passes; a rerun gives the same
#    receipt file, byte-identical apart from created_utc, and creates nothing;
#  - check: now ok; with a setup naming another template it is refused ("different template"); with the same template
#    but another kit/FX state it is refused ("different kit/FX state"); a render without fx-state.tsv is unavailable.
# Inputs: -DCORE= (midigenesis_studio_core) -DTESTS= (mg_core_tests) -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
# Functions, not macros: a macro would unpack the backslashes of a Windows path in a message once more, and the JSON would break.
function(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
    set(_failures "${_failures}" PARENT_SCOPE)
endfunction()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/kit" "${WORK}/mix/006" "${WORK}/root")

function(run out_var want_rc)
    execute_process(COMMAND ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL want_rc)
        message(STATUS "FAIL: exit ${_rc}, want ${want_rc}: ${ARGN}\n${_out}${_err}")
        set(_failures 1 PARENT_SCOPE)
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()
function(expect json want what)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" ${ARGN})
    if(NOT _v STREQUAL "${want}")
        fail("${what}: got '${_v}', want '${want}' ${_e}")
    endif()
    set(_failures "${_failures}" PARENT_SCOPE)
endfunction()
# sha256 of "<name>\t<sha256>\n" lines of the files that exist, in name order (the kit and mix identity).
function(folder_sha out dir)
    set(_lines "")
    foreach(n ${ARGN})
        if(EXISTS "${dir}/${n}")
            file(SHA256 "${dir}/${n}" _s)
            string(APPEND _lines "${n}\t${_s}\n")
        endif()
    endforeach()
    string(SHA256 _h "${_lines}")
    set(${out} "${_h}" PARENT_SCOPE)
endfunction()

# Synthetic inputs.
run(_ 0 "${TESTS}" audibility_check write-midi "${WORK}/parent.mid" 40)
run(_ 0 "${TESTS}" audibility_check write-midi "${WORK}/candidate.mid" 20)
file(WRITE "${WORK}/template.RPP" "<REAPER_PROJECT 0.1 \"7.22/win64\"\n>\n")
file(WRITE "${WORK}/kit/levels.tsv" "15\t0.0\n")
file(WRITE "${WORK}/mix/006/gain.tsv" "15\t-1.5\n")
file(SHA256 "${WORK}/template.RPP" TPL)
folder_sha(KIT "${WORK}/kit" fx-funk2.tsv kset.tsv levels.tsv)
folder_sha(MIX "${WORK}/mix/006" delay.txt fxset.tsv gain.tsv lowcut.tsv)
set(SETUP "{\"schema\": \"mg.audibility.setup/1\", \"template\": {\"rpp_sha256\": \"${TPL}\", \"fx_state_sha256\": \"${KIT}\", \"reaper_version\": \"7.22/win64\"}, \"title\": \"006\", \"mix_sha256\": \"${MIX}\", \"lanes\": {\"15 Organ\": {\"shift\": 0}}}")
file(WRITE "${WORK}/setup.json" "${SETUP}")
string(REPLACE "${TPL}" "0000000000000000000000000000000000000000000000000000000000000000" OTHER "${SETUP}")
file(WRITE "${WORK}/setup-other.json" "${OTHER}")
string(REPLACE "${KIT}" "1111111111111111111111111111111111111111111111111111111111111111" OTHERFX "${SETUP}")
file(WRITE "${WORK}/setup-otherfx.json" "${OTHERFX}")

# 1. No receipt: refused, cell list written.
run(out 0 "${CORE}" studio audibility check "${WORK}/candidate.mid" --parent "${WORK}/parent.mid" --setup "${WORK}/setup.json"
    --receipts "${WORK}/root/receipts" --cells "${WORK}/cells.json" --json)
expect("${out}" "refused" "check without receipts" result outcome)
expect("${out}" "1" "one new low note" result new_low_notes)
expect("${out}" "no receipt for this cell" "reason" result notes 0 reason)
string(JSON CELL GET "${out}" result notes 0 cell_id)
run(out 2 "${CORE}" studio audibility check "${WORK}/candidate.mid" --json)

# 2. Plan: permit required, root outside build/funk-coordination.
file(SHA256 "${WORK}/cells.json" CELLS_SHA)
file(WRITE "${WORK}/permit.json" "{\"schema\": \"mg.audibility.permit/1\", \"offline\": true, \"expires_utc\": \"2026-12-16T21:00:00Z\", \"cells_sha256\": \"${CELLS_SHA}\", \"cell_count\": 1, \"template_sha256\": \"${TPL}\"}")
file(SHA256 "${WORK}/permit.json" PERMIT)
set(PLAN studio audibility plan "${WORK}/cells.json" --template "${WORK}/template.RPP" --kit "${WORK}/kit" --mix "${WORK}/mix"
    --permit "${WORK}/permit.json" --clock 2026-12-16T20:00:00Z --json)
run(out 7 "${CMAKE_COMMAND}" -E env MG_AUDIBILITY_PERMIT=bad "${CORE}" ${PLAN} --root "${WORK}/root")
expect("${out}" "studio.refused.audibility.permit" "wrong permit hash" error code)
run(out 7 "${CMAKE_COMMAND}" -E env MG_AUDIBILITY_PERMIT=${PERMIT} "${CORE}" ${PLAN} --root "${WORK}/build/funk-coordination/x")
expect("${out}" "studio.refused.audibility.root" "root inside funk-coordination" error code)
run(out 7 "${CMAKE_COMMAND}" -E env MG_AUDIBILITY_PERMIT=${PERMIT} "${CORE}" studio audibility plan "${WORK}/cells.json" --template "${WORK}/template.RPP"
    --kit "${WORK}/kit" --mix "${WORK}/mix" --permit "${WORK}/permit.json" --clock 2026-12-16T18:00:00Z --json --root "${WORK}/root")
expect("${out}" "studio.refused.audibility.permit" "permit more than 2 h ahead" error code)
run(out 0 "${CMAKE_COMMAND}" -E env MG_AUDIBILITY_PERMIT=${PERMIT} "${CORE}" ${PLAN} --root "${WORK}/root")
expect("${out}" "planned" "plan" result outcome)
if(NOT EXISTS "${WORK}/root/jobs/${CELL}/cell.json" OR NOT EXISTS "${WORK}/root/jobs/${CELL}/gain.tsv" OR NOT EXISTS "${WORK}/root/jobs.tsv")
    fail("plan did not write the job folder and jobs.tsv")
endif()

# MG-4917: the same plan again is fine; a file with other content under the name of a job file is refused and stays.
set(PLAN_ROOT "${CMAKE_COMMAND}" -E env MG_AUDIBILITY_PERMIT=${PERMIT} "${CORE}" ${PLAN} --root "${WORK}/root")
run(out 0 ${PLAN_ROOT})
expect("${out}" "planned" "the same plan again" result outcome)
foreach(_file "jobs/${CELL}/cell.json" "jobs/${CELL}/gain.tsv" "plan.json" "jobs.tsv")
    file(COPY_FILE "${WORK}/root/${_file}" "${WORK}/aside")
    file(WRITE "${WORK}/root/${_file}" "my own notes")
    run(out 7 ${PLAN_ROOT})
    expect("${out}" "studio.output.exists" "a person's ${_file}" error code)
    file(READ "${WORK}/root/${_file}" _text)
    if(NOT _text STREQUAL "my own notes")
        fail("plan replaced a person's ${_file}")
    endif()
    file(COPY_FILE "${WORK}/aside" "${WORK}/root/${_file}")
endforeach()
# An earlier plan with a person's edit, still in the form of a plan: replaced, but kept under a name that the command tells.
if(EXISTS "${WORK}/root/plan-earlier-1.json" OR EXISTS "${WORK}/root/jobs-earlier-1.tsv")
    fail("the same plan again kept a copy")
endif()
foreach(_n 1 2)
    foreach(_file "plan;json" "jobs;tsv")
        list(GET _file 0 _stem)
        list(GET _file 1 _ext)
        file(READ "${WORK}/root/${_stem}.${_ext}" _text)
        if(_ext STREQUAL "json")
            string(JSON _text SET "${_text}" my_note "\"take ${_n}\"")
        else()
            string(APPEND _text "my note ${_n}\n")
        endif()
        file(WRITE "${WORK}/root/${_stem}.${_ext}" "${_text}")
        file(SHA256 "${WORK}/root/${_stem}.${_ext}" _${_stem})
    endforeach()
    run(out 0 ${PLAN_ROOT})
    foreach(_file "plan-earlier-${_n}.json" "jobs-earlier-${_n}.tsv")
        if(NOT out MATCHES "was kept as ${_file}")
            fail("plan does not say that it kept ${_file}: ${out}")
        endif()
    endforeach()
    file(SHA256 "${WORK}/root/plan-earlier-${_n}.json" _keptPlan)
    file(SHA256 "${WORK}/root/jobs-earlier-${_n}.tsv" _keptJobs)
    if(NOT _keptPlan STREQUAL _plan OR NOT _keptJobs STREQUAL _jobs)
        fail("the kept plan files are not the edited ones")
    endif()
endforeach()

# Only the permit is new and nobody edited the plan: replaced, and no copy is kept. With an edit as well, it is kept.
file(WRITE "${WORK}/permit2.json" "{\"schema\": \"mg.audibility.permit/1\", \"offline\": true, \"expires_utc\": \"2026-12-16T21:30:00Z\", \"cells_sha256\": \"${CELLS_SHA}\", \"cell_count\": 1, \"template_sha256\": \"${TPL}\"}")
file(SHA256 "${WORK}/permit2.json" PERMIT2)
set(PLAN_NEW_PERMIT "${CMAKE_COMMAND}" -E env MG_AUDIBILITY_PERMIT=${PERMIT2} "${CORE}" studio audibility plan "${WORK}/cells.json" --template "${WORK}/template.RPP"
    --kit "${WORK}/kit" --mix "${WORK}/mix" --permit "${WORK}/permit2.json" --clock 2026-12-16T20:00:00Z --json --root "${WORK}/root")
run(out 0 ${PLAN_NEW_PERMIT})
file(READ "${WORK}/root/plan.json" _text)
if(NOT _text MATCHES "${PERMIT2}" OR out MATCHES "was kept as" OR EXISTS "${WORK}/root/plan-earlier-3.json" OR EXISTS "${WORK}/root/jobs-earlier-3.tsv")
    fail("a new permit alone: the plan is not new, or an unedited plan was kept: ${out}")
endif()
file(APPEND "${WORK}/root/jobs.tsv" "my note\n")
run(out 0 ${PLAN_ROOT})
if(NOT EXISTS "${WORK}/root/jobs-earlier-3.tsv" OR EXISTS "${WORK}/root/plan-earlier-3.json")
    fail("a new permit and an edit of jobs.tsv: exactly jobs.tsv must be kept: ${out}")
endif()

# MG-4760, MG-4917: something else under the name of a mix file (here a folder with a file in it), also of one that this mix does not
# have, stops the plan before anything is written.
foreach(_file gain.tsv lowcut.tsv)
    set(_root "${WORK}/blocked-${_file}")
    file(WRITE "${_root}/jobs/${CELL}/${_file}/in-the-way.txt" "x")
    run(out 7 "${CMAKE_COMMAND}" -E env MG_AUDIBILITY_PERMIT=${PERMIT} "${CORE}" ${PLAN} --root "${_root}")
    expect("${out}" "studio.output.exists" "${_file} is blocked" error code)
    if(NOT out MATCHES "has the name of a job file: [^;]*${_file}; nothing was written" OR NOT EXISTS "${_root}/jobs/${CELL}/${_file}/in-the-way.txt")
        fail("${_file} is blocked: the message does not name it, or it was changed: ${out}")
    endif()
    if(EXISTS "${_root}/jobs.tsv" OR EXISTS "${_root}/jobs/${CELL}/cell.json")
        fail("${_file} is blocked: something was written")
    endif()
endforeach()

# 3. Simulated REAPER render (what tools/daw/audibility_probe.lua writes): attack at 1.0 s, render to 1.0 + 1.9875 + 0.3.
run(_ 0 "${TESTS}" audibility_check write-wav "${WORK}/root/jobs/${CELL}/probe.wav" -48.7 0.1448 1.9875 3.2875)
file(WRITE "${WORK}/root/jobs/${CELL}/fx-state.tsv" "track\t15 Organ\t0\t1\n")
file(WRITE "${WORK}/root/jobs/${CELL}/measurement.json" "{\"schema\": \"mg.audibility.measurement/1\", \"cell_id\": \"${CELL}\", \"wav\": \"probe.wav\", \"repeats\": [],
  \"render\": {\"origin_s\": 0, \"attack_s\": 1.0, \"end_s\": 3.2875, \"sample_rate\": 44100, \"channels\": 2, \"reaper_version\": \"7.22/win64\", \"permit_sha256\": \"${PERMIT}\", \"script_path\": \"${PROBE_LUA}\"},
  \"readback\": {\"emitted_key\": 47, \"emitted_velocity\": 20, \"time_error_s\": 0, \"problems\": []}}")
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/root" --clock 2026-12-16T20:10:00Z --json)
expect("${out}" "1" "pass" result pass)
expect("${out}" "1" "created" result created)
# The tool hashes the probe script the render names and pins it (lead, 2026-12-16).
file(SHA256 "${PROBE_LUA}" LUA_SHA)
string(JSON _rf GET "${out}" result receipts 0 receipt)
file(READ "${WORK}/root/receipts/${_rf}" _rb)
expect("${_rb}" "${LUA_SHA}" "receipt pins the probe script" pins probe_script_sha256)
string(JSON FILE GET "${out}" result receipts 0 receipt)
file(READ "${WORK}/root/receipts/${FILE}" FIRST)
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/root" --clock 2026-12-16T20:20:00Z --json)
expect("${out}" "0" "rerun creates nothing" result created)
expect("${out}" "${FILE}" "rerun names the same receipt" result receipts 0 receipt)
string(SUBSTRING "${CELL}" 0 16 CELL16)
file(GLOB _all "${WORK}/root/receipts/${CELL16}/*.json")
list(LENGTH _all _n)
if(NOT _n EQUAL 1)
    fail("one receipt file expected, found ${_n}")
endif()
# Byte-identical apart from the timestamp: a fresh receipt folder written at another time.
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/root" --receipts "${WORK}/again" --clock 2026-12-17T01:00:00Z --json)
file(READ "${WORK}/again/${FILE}" SECOND)
string(REGEX REPLACE "\"created_utc\": \"[^\"]*\"" "" A "${FIRST}")
string(REGEX REPLACE "\"created_utc\": \"[^\"]*\"" "" B "${SECOND}")
if(NOT A STREQUAL B OR FIRST STREQUAL SECOND)
    fail("rerun receipt differs beyond created_utc")
endif()

# 4. Check: ok on the same template, refused on another one.
run(out 0 "${CORE}" studio audibility check "${WORK}/candidate.mid" --parent "${WORK}/parent.mid" --setup "${WORK}/setup.json"
    --receipts "${WORK}/root/receipts" --json)
expect("${out}" "ok" "check with a passing receipt" result outcome)
run(out 0 "${CORE}" studio audibility check "${WORK}/candidate.mid" --parent "${WORK}/parent.mid" --setup "${WORK}/setup-other.json"
    --receipts "${WORK}/root/receipts" --json)
expect("${out}" "refused" "check on another template" result outcome)
string(JSON _r GET "${out}" result notes 0 reason)
if(NOT _r MATCHES "different template")
    fail("another template: reason '${_r}'")
endif()

# Owner decision 140: key cells (title, track, written key, velocity) with their context (Codex review: mix, shift, gate
# ticks, CC7/CC11 at the attack, keyswitch). The passing receipt clears exactly its key cell (organ key 47 at velocity 20,
# CC11 0 at the attack, gate 1908 ticks); velocity 21, CC11 100, an unstated context and another template are refused.
set(_ctx "\"mix_sha256\": \"${MIX}\", \"shift\": 0, \"cc7\": null, \"keyswitch\": null")
file(WRITE "${WORK}/keys.json" "{\"schema\": \"mg.audibility.keys/1\", \"cells\": [{\"title\": \"006\", \"track\": \"15 Organ\", \"key\": 47, \"velocity\": 20, ${_ctx}, \"cc11\": 0, \"gate_ticks\": 1908}, {\"title\": \"006\", \"track\": \"15 Organ\", \"key\": 47, \"velocity\": 21, ${_ctx}, \"cc11\": 0}, {\"title\": \"006\", \"track\": \"15 Organ\", \"key\": 47, \"velocity\": 20, ${_ctx}, \"cc11\": 100}, {\"title\": \"006\", \"track\": \"15 Organ\", \"key\": 47, \"velocity\": 20}, {\"title\": \"006\", \"track\": \"15 Organ\", \"key\": 47, \"velocity\": 20, ${_ctx}, \"cc11\": 0, \"gate_ticks\": 240}]}")
run(out 0 "${CORE}" studio audibility check --keys "${WORK}/keys.json" --setup "${WORK}/setup.json" --receipts "${WORK}/root/receipts" --json)
expect("${out}" "refused" "key cells: one unproven" result outcome)
expect("${out}" "proven" "key cell with a passing receipt" result keys 0 status)
expect("${out}" "refused" "key cell at another velocity" result keys 1 status)
expect("${out}" "receipt only for a different CC11 at the attack" "key cell with expression at another level" result keys 2 reason)
expect("${out}" "refused" "key cell without its context" result keys 3 status)
# Owner decision 141: the long-gate receipt (1908 ticks) does not clear a 240-tick cell.
expect("${out}" "receipt only for a different gate" "long-gate receipt on a short-gate cell" result keys 4 reason)
run(out 0 "${CORE}" studio audibility check --keys "${WORK}/keys.json" --setup "${WORK}/setup-other.json" --receipts "${WORK}/root/receipts" --json)
expect("${out}" "refused" "key cell on another template" result keys 0 status)
# probe-cells without a tick: the key cell's first note on that track and key.
file(WRITE "${WORK}/probes-key.json" "{\"schema\": \"mg.audibility.probes/1\", \"probes\": [{\"title\": \"006\", \"midi\": \"parent.mid\", \"setup\": \"setup.json\", \"track\": \"15 Organ\", \"key\": 47, \"velocities\": [5]}]}")
run(out 0 "${CORE}" studio audibility probe-cells "${WORK}/probes-key.json" --cells "${WORK}/probe-key-cells.json" --json)
expect("${out}" "1" "one key-cell probe" result cells)
# Owner decision 141: probe the same note at a 240-tick gate.
file(WRITE "${WORK}/probes-gate.json" "{\"schema\": \"mg.audibility.probes/1\", \"probes\": [{\"title\": \"006\", \"midi\": \"parent.mid\", \"setup\": \"setup.json\", \"track\": \"15 Organ\", \"key\": 47, \"gate_ticks\": 240, \"velocities\": [5]}]}")
run(out 0 "${CORE}" studio audibility probe-cells "${WORK}/probes-gate.json" --cells "${WORK}/probe-gate-cells.json" --json)
expect("${out}" "240" "probe at a given gate" result probes 0 gate_ticks)

# probe-cells: velocities 3, 5, 7, 9 and a control 40 of the parent's organ note (tick 0, length 1908).
file(WRITE "${WORK}/probes.json" "{\"schema\": \"mg.audibility.probes/1\", \"probes\": [{\"title\": \"006\", \"midi\": \"parent.mid\", \"setup\": \"setup.json\", \"track\": \"15 Organ\", \"key\": 47, \"tick\": 0, \"length\": 1908, \"velocities\": [3, 5, 7, 9], \"control\": 40}]}")
run(out 0 "${CORE}" studio audibility probe-cells "${WORK}/probes.json" --cells "${WORK}/probe-cells.json" --json)
expect("${out}" "5" "five probe cells" result cells)
expect("${out}" "3" "first velocity" result probes 0 velocity)
expect("${out}" "control" "control row" result probes 4 role)
# Same template name and sha, different kit/FX state: refused.
run(out 0 "${CORE}" studio audibility check "${WORK}/candidate.mid" --parent "${WORK}/parent.mid" --setup "${WORK}/setup-otherfx.json"
    --receipts "${WORK}/root/receipts" --json)
expect("${out}" "refused" "check on another FX state" result outcome)
string(JSON _r GET "${out}" result notes 0 reason)
if(NOT _r MATCHES "different kit/FX state")
    fail("another FX state: reason '${_r}'")
endif()
# Negative controls (lead, 2026-12-16): a render naming no script (and no --script) pins null; a different script pins
# its own hash. Both receipts are unavailable, and the script pin alone refuses them in check and check --keys.
file(READ "${WORK}/root/jobs/${CELL}/measurement.json" _meas)
string(REPLACE ", \"script_path\": \"${PROBE_LUA}\"" "" _noscript "${_meas}")
file(WRITE "${WORK}/root/jobs/${CELL}/measurement.json" "${_noscript}")
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/root" --receipts "${WORK}/noscript" --json)
expect("${out}" "unavailable" "render naming no probe script" result receipts 0 verdict)
string(JSON _rf GET "${out}" result receipts 0 receipt)
file(READ "${WORK}/noscript/${_rf}" _rb)
string(JSON _ps TYPE "${_rb}" pins probe_script_sha256)
if(NOT _ps STREQUAL "NULL")
    fail("no script: probe_script_sha256 is ${_ps}, want null")
endif()
run(out 0 "${CORE}" studio audibility check "${WORK}/candidate.mid" --parent "${WORK}/parent.mid" --setup "${WORK}/setup.json"
    --receipts "${WORK}/noscript" --json)
expect("${out}" "refused" "check with a null-script receipt" result outcome)
expect("${out}" "receipt does not pin the probe script (probe_script_sha256 null)" "null-script reason" result notes 0 reason)
run(out 0 "${CORE}" studio audibility check --keys "${WORK}/keys.json" --setup "${WORK}/setup.json" --receipts "${WORK}/noscript" --json)
expect("${out}" "refused" "key cell with a null-script receipt" result keys 0 status)
expect("${out}" "receipt does not pin the probe script (probe_script_sha256 null)" "key null-script reason" result keys 0 reason)
file(WRITE "${WORK}/other-probe.lua" "-- not the build's probe script\n")
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/root" --receipts "${WORK}/otherscript" --script "${WORK}/other-probe.lua" --json)
expect("${out}" "unavailable" "render by another probe script" result receipts 0 verdict)
run(out 0 "${CORE}" studio audibility check "${WORK}/candidate.mid" --parent "${WORK}/parent.mid" --setup "${WORK}/setup.json"
    --receipts "${WORK}/otherscript" --json)
string(JSON _r GET "${out}" result notes 0 reason)
if(NOT _r MATCHES "^receipt pins another probe script")
    fail("another script: reason '${_r}'")
endif()
# --script naming the build's own probe Lua serves older measurements: the receipt passes again.
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/root" --receipts "${WORK}/byscript" --script "${PROBE_LUA}" --json)
expect("${out}" "pass" "older measurement with --script" result receipts 0 verdict)
file(WRITE "${WORK}/root/jobs/${CELL}/measurement.json" "${_meas}")
# A render without the session FX dump is unavailable.
file(REMOVE "${WORK}/root/jobs/${CELL}/fx-state.tsv")
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/root" --receipts "${WORK}/nofx" --json)
expect("${out}" "unavailable" "no session FX state" result receipts 0 verdict)

# Amendment 002, the legacy adapter: a planted dev export shaped like the calibration events.tsv (one -180 dBFS floor
# row, one 1.99 s gate row, one other row) is judged with --legacy and --rendered 0.6: the selected rows are unavailable
# for the stated reasons, the export is only read, nothing is written next to it, and --legacy needs --rendered.
file(MAKE_DIRECTORY "${WORK}/legacy-export")
string(CONCAT _lx "title\ttrack\ttick\tattack_seconds\tduration\twritten\ttrigger\tvelocity\tcontrollers\troute\tpeak_dbfs\ttrue_peak_dbtp\t"
    "final\tcaution\tat_attack\tnext_ms\tnext_value\tminimum\tmaximum\tgate_seconds\topening_swell\tplateau\tid\twav_sha256\n"
    "dev1\tLane A\t100\t1.0\t462\t73\t73\t95\t{'-1': 8192}\tinstrument\t-180.0\t\tunavailable\t\t\t\t\t\t\t0.55\tFalse\tunmeasured\tr1\t\n"
    "dev3\tLane C\t300\t3.0\t2862\t37\t37\t86\t{}\tinstrument\t-70.9\t\tunavailable\tswell\t\t1.39\t1\t1\t24\t1.9875\tTrue\tunmeasured\tr3\t\n"
    "dev4\tLane D\t400\t4.0\t96\t60\t60\t90\t{}\tinstrument\t-12.0\t-11.9\tmeasured\t\t\t\t\t\t\t0.1\tFalse\twithin measured interval\tr5\t\n")
file(CONFIGURE OUTPUT "${WORK}/legacy-export/events.tsv" CONTENT "${_lx}" @ONLY NEWLINE_STYLE UNIX)
file(SHA256 "${WORK}/legacy-export/events.tsv" _lx_before)
run(out 2 "${CORE}" studio audibility receipt --root "${WORK}/legacy-root" --legacy "${WORK}/legacy-export/events.tsv" --json)
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/legacy-root" --legacy "${WORK}/legacy-export/events.tsv" --rendered 0.6
    --rows "dev1:73:95,dev3:37" --clock 2026-12-17T03:00:00Z --json)
expect("${out}" "2" "legacy rows unavailable" result unavailable)
expect("${out}" "0" "legacy rows pass" result pass)
expect("${out}" "2" "legacy receipts created" result created)
string(JSON _r0 GET "${out}" result receipts 0 reasons)
string(JSON _r1 GET "${out}" result receipts 1 reasons)
if(NOT _r0 MATCHES "digital silence" OR NOT _r1 MATCHES "render ends before the window ends")
    fail("legacy reasons: '${_r0}' / '${_r1}'")
endif()
string(JSON _rf GET "${out}" result receipts 0 receipt)
file(READ "${WORK}/legacy-root/receipts/${_rf}" _rb)
expect("${_rb}" "recorded" "legacy receipt measured_from" measured_from)
expect("${_rb}" "legacy-calibration" "legacy receipt template" setup reaper_version)
file(SHA256 "${WORK}/legacy-export/events.tsv" _lx_after)
file(GLOB _lx_files "${WORK}/legacy-export/*")
list(LENGTH _lx_files _lx_n)
if(NOT _lx_before STREQUAL _lx_after OR NOT _lx_n EQUAL 1)
    fail("the legacy export folder changed")
endif()
run(out 0 "${CORE}" studio audibility receipt --root "${WORK}/legacy-root" --legacy "${WORK}/legacy-export/events.tsv" --rendered 0.6 --json)
expect("${out}" "3" "every legacy row is unavailable" result unavailable)
run(out 7 "${CORE}" studio audibility receipt --root "${WORK}/legacy-export/r" --legacy "${WORK}/legacy-export/events.tsv" --rendered 0.6 --json)
expect("${out}" "studio.refused.audibility.root" "legacy root inside the export folder" error code)

if(_failures)
    message(FATAL_ERROR "audibility: ${_failures} failure(s)")
endif()
message(STATUS "audibility: OK")
